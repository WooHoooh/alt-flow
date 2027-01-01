// Discord RPC transport for desktop Unix targets (macOS and Linux): a Unix domain socket in the
// Discord IPC locations documented at https://docs.discord.com/developers/topics/rpc
//
//   macOS/Linux: ${XDG_RUNTIME_DIR}/discord-ipc-{n}, ${TMPDIR}/discord-ipc-{n},
//                ${TMP}/discord-ipc-{n}, ${TEMP}/discord-ipc-{n}, /tmp/discord-ipc-{n}
//
// This file is also what the local protocol test uses on Linux. It uses only POSIX sockets and
// poll, so it is safe in JIT-less environments and needs no third-party library.

#include "transport.hpp"

#if AA_DISCORD_DESKTOP_UNIX

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace aa::discord {
namespace {

constexpr int kMaxSlots = 10;
constexpr int kConnectTimeoutMs = 250;
constexpr int kWriteTimeoutMs = 2000;

// Try one connect() with a bounded wait. Returns a connected non-blocking fd, or -1.
int connectNonBlocking(sockaddr_un const& address, socklen_t length) {
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;

#ifdef SO_NOSIGPIPE
    // macOS: never raise SIGPIPE when Discord closes its end first.
    int one = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif

    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags >= 0) ::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    int fdFlags = ::fcntl(fd, F_GETFD, 0);
    if (fdFlags >= 0) ::fcntl(fd, F_SETFD, fdFlags | FD_CLOEXEC);

    int result = ::connect(fd, reinterpret_cast<sockaddr const*>(&address), length);
    if (result == 0) return fd;
    if (errno != EINPROGRESS && errno != EINTR) {
        ::close(fd);
        return -1;
    }

    // Wait until the socket is writable, which means the connect finished (or failed).
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(kConnectTimeoutMs);
    while (true) {
        auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - std::chrono::steady_clock::now()).count();
        if (remaining <= 0) {
            ::close(fd);
            return -1;
        }
        pollfd item{};
        item.fd = fd;
        item.events = POLLOUT;
        int ready = ::poll(&item, 1, static_cast<int>(remaining));
        if (ready < 0) {
            if (errno == EINTR) continue;
            ::close(fd);
            return -1;
        }
        if (ready == 0) {
            ::close(fd);
            return -1;
        }
        int error = 0;
        socklen_t errorSize = sizeof(error);
        if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &errorSize) != 0 || error != 0) {
            ::close(fd);
            return -1;
        }
        return fd;
    }
}

std::vector<std::string> ipcPrefixes() {
    std::vector<std::string> prefixes;
    auto add = [&prefixes](char const* value) {
        if (!value || !*value) return;
        std::string prefix(value);
        while (prefix.size() > 1 && prefix.back() == '/') prefix.pop_back();
        if (std::find(prefixes.begin(), prefixes.end(), prefix) == prefixes.end()) prefixes.push_back(std::move(prefix));
    };
    add(std::getenv("XDG_RUNTIME_DIR"));
    add(std::getenv("TMPDIR"));
    add(std::getenv("TMP"));
    add(std::getenv("TEMP"));
    add("/tmp");
    return prefixes;
}

class UnixTransport final : public Transport {
public:
    ~UnixTransport() override { close(); }

    bool open() override {
        close();
        auto prefixes = ipcPrefixes();
        for (int slot = 0; slot < kMaxSlots; ++slot) {
            for (auto const& prefix : prefixes) {
                std::string path = prefix;
                if (path.back() != '/') path += '/';
                path += "discord-ipc-";
                path += std::to_string(slot);
                sockaddr_un address{};
                if (path.size() >= sizeof(address.sun_path)) continue; // does not fit sun_path
                address.sun_family = AF_UNIX;
                std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
                socklen_t length = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + path.size() + 1);
                int fd = connectNonBlocking(address, length);
                if (fd >= 0) {
                    m_fd = fd;
                    return true;
                }
            }
        }
        return false;
    }

    void close() override {
        if (m_fd >= 0) {
            ::close(m_fd);
            m_fd = -1;
        }
    }

    bool isOpen() const override { return m_fd >= 0; }

    bool write(void const* data, std::size_t size) override {
        if (m_fd < 0) return false;
        if (size == 0) return true;
        if (!data) return false;
        auto const* bytes = static_cast<char const*>(data);
        std::size_t sent = 0;
        auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(kWriteTimeoutMs);
        while (sent < size) {
            int flags = 0;
#ifdef MSG_NOSIGNAL
            flags |= MSG_NOSIGNAL;
#endif
            ssize_t wrote = ::send(m_fd, bytes + sent, size - sent, flags);
            if (wrote > 0) {
                sent += static_cast<std::size_t>(wrote);
                continue;
            }
            if (wrote < 0 && errno == EINTR) continue;
            if (wrote < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
                    deadline - std::chrono::steady_clock::now()).count();
                if (remaining <= 0) return false;
                pollfd item{};
                item.fd = m_fd;
                item.events = POLLOUT;
                int ready = ::poll(&item, 1, static_cast<int>(remaining));
                if (ready < 0 && errno == EINTR) continue;
                if (ready <= 0) return false;
                if (item.revents & (POLLERR | POLLHUP | POLLNVAL)) return false;
                continue;
            }
            return false; // broken pipe, reset or other socket error
        }
        return true;
    }

    int read(void* buffer, std::size_t size) override {
        if (m_fd < 0) return -1;
        if (size == 0) return 0;
        if (!buffer) return -1;
        std::size_t want = std::min<std::size_t>(size, 1u << 20);
        while (true) {
            ssize_t got = ::recv(m_fd, buffer, want, 0);
            if (got > 0) return static_cast<int>(got);
            if (got == 0) return -1; // peer closed the connection
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) return 0;
            return -1;
        }
    }

    char const* platformName() const override { return "unix-socket"; }

private:
    int m_fd = -1;
};

} // namespace

std::unique_ptr<Transport> createTransport() {
    return std::make_unique<UnixTransport>();
}

bool platformSupportsPresence() { return true; }

char const* platformUnsupportedReason() { return ""; }

} // namespace aa::discord

#endif // AA_DISCORD_DESKTOP_UNIX
