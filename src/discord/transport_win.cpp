// Windows Discord RPC transport: connects to the local Discord client over its named pipes.
// Official IPC path (docs.discord.com/developers/topics/rpc): \\?\pipe\discord-ipc-{n}.
// Pure Win32, no third-party library, no Geode headers. Non-Windows builds compile this to nothing.

#include "transport.hpp"

#if AA_DISCORD_DESKTOP_WINDOWS

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace aa::discord {
namespace {

constexpr int kFirstPipe = 0;
constexpr int kLastPipe = 9; // Discord listens on discord-ipc-0 .. discord-ipc-9
constexpr DWORD kWriteTimeoutMs = 2000; // a stalled Discord client must never hang stop()
constexpr DWORD kReadTimeoutMs = 250;

class WindowsPipeTransport final : public Transport {
public:
    ~WindowsPipeTransport() override { close(); }

    bool open() override {
        close();
        for (int n = kFirstPipe; n <= kLastPipe; ++n) {
            std::wstring const path = L"\\\\?\\pipe\\discord-ipc-" + std::to_wstring(n);
            // OPEN_EXISTING returns at once when Discord is not running (no blocking wait).
            HANDLE handle = CreateFileW(
                path.c_str(),
                GENERIC_READ | GENERIC_WRITE,
                0,
                nullptr,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
                nullptr);
            if (handle == INVALID_HANDLE_VALUE) continue;
            // Discord IPC frames are a byte stream. Put a message-mode pipe into byte read mode so
            // one ReadFile can take exactly the bytes that are ready.
            DWORD mode = PIPE_READMODE_BYTE;
            (void)SetNamedPipeHandleState(handle, &mode, nullptr, nullptr);
            m_handle = handle;
            return true;
        }
        return false;
    }

    void close() override {
        if (m_handle != INVALID_HANDLE_VALUE) {
            CloseHandle(m_handle);
            m_handle = INVALID_HANDLE_VALUE;
        }
    }

    bool isOpen() const override { return m_handle != INVALID_HANDLE_VALUE; }

    bool write(void const* data, std::size_t size) override {
        if (m_handle == INVALID_HANDLE_VALUE) return false;
        char const* bytes = static_cast<char const*>(data);
        std::size_t left = size;
        while (left > 0) {
            DWORD const chunk = left > 32768u ? 32768u : static_cast<DWORD>(left);
            DWORD written = 0;
            if (!overlappedWrite(bytes, chunk, kWriteTimeoutMs, written) || written == 0) {
                close();
                return false;
            }
            bytes += written;
            left -= static_cast<std::size_t>(written);
        }
        return true;
    }

    int read(void* buffer, std::size_t size) override {
        if (m_handle == INVALID_HANDLE_VALUE) return -1;
        if (size == 0) return 0;
        DWORD available = 0;
        if (!PeekNamedPipe(m_handle, nullptr, 0, nullptr, &available, nullptr)) {
            close();
            return -1;
        }
        if (available == 0) return 0;
        std::size_t const cap = size < 32768u ? size : 32768u;
        DWORD const want = available < cap ? available : static_cast<DWORD>(cap);
        DWORD got = 0;
        if (!overlappedRead(buffer, want, kReadTimeoutMs, got) || got == 0) {
            close();
            return -1;
        }
        return static_cast<int>(got);
    }

    char const* platformName() const override { return "win-pipe"; }

private:
    HANDLE m_handle = INVALID_HANDLE_VALUE;

    // A pipe opened with FILE_FLAG_OVERLAPPED performs these with a bounded wait. If the other
    // side stalls, the request is cancelled and the connection is treated as broken.
    bool overlappedWrite(char const* bytes, DWORD chunk, DWORD timeoutMs, DWORD& written) {
        HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!event) return false;
        OVERLAPPED ov{};
        ov.hEvent = event;
        BOOL ok = WriteFile(m_handle, bytes, chunk, &written, &ov);
        if (!ok && GetLastError() == ERROR_IO_PENDING) {
            DWORD wait = WaitForSingleObject(event, timeoutMs);
            if (wait == WAIT_OBJECT_0) ok = GetOverlappedResult(m_handle, &ov, &written, FALSE);
            else {
                CancelIoEx(m_handle, &ov);
                DWORD ignored = 0;
                GetOverlappedResult(m_handle, &ov, &ignored, TRUE);
                ok = FALSE;
            }
        }
        CloseHandle(event);
        return ok != FALSE;
    }

    bool overlappedRead(void* buffer, DWORD want, DWORD timeoutMs, DWORD& got) {
        HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!event) return false;
        OVERLAPPED ov{};
        ov.hEvent = event;
        BOOL ok = ReadFile(m_handle, buffer, want, &got, &ov);
        if (!ok && GetLastError() == ERROR_IO_PENDING) {
            DWORD wait = WaitForSingleObject(event, timeoutMs);
            if (wait == WAIT_OBJECT_0) ok = GetOverlappedResult(m_handle, &ov, &got, FALSE);
            else {
                CancelIoEx(m_handle, &ov);
                DWORD ignored = 0;
                GetOverlappedResult(m_handle, &ov, &ignored, TRUE);
                got = 0;
                ok = FALSE;
            }
        }
        CloseHandle(event);
        return ok != FALSE;
    }
};

} // namespace

std::unique_ptr<Transport> createTransport() {
    return std::make_unique<WindowsPipeTransport>();
}

bool platformSupportsPresence() { return true; }

char const* platformUnsupportedReason() { return ""; }

} // namespace aa::discord

#endif // AA_DISCORD_DESKTOP_WINDOWS
