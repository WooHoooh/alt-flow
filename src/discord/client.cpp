// Background Discord RPC client for AltFlow. Pure C++: no Geode. It owns one worker thread,
// connects to the local Discord IPC endpoint, performs the handshake, sends SET_ACTIVITY,
// throttles updates, reconnects with backoff and clears the activity on stop.

#include "client.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#  include <process.h>
#else
#  include <unistd.h>
#endif

namespace aa::discord {
namespace {

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

constexpr std::size_t kMaxFrameSize = 64 * 1024;
constexpr std::size_t kMaxBufferedBytes = 1024 * 1024;
constexpr auto kReadPollInterval = std::chrono::milliseconds(200);

std::uint32_t currentPid() {
#ifdef _WIN32
    return static_cast<std::uint32_t>(_getpid());
#else
    return static_cast<std::uint32_t>(getpid());
#endif
}

std::uint32_t le32(unsigned char const* p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

// 4-byte little-endian opcode, 4-byte little-endian length, then the UTF-8 JSON payload.
std::string packFrame(std::uint32_t opcode, std::string_view payload) {
    std::string out;
    out.resize(8 + payload.size());
    out[0] = static_cast<char>(opcode & 0xFFu);
    out[1] = static_cast<char>((opcode >> 8) & 0xFFu);
    out[2] = static_cast<char>((opcode >> 16) & 0xFFu);
    out[3] = static_cast<char>((opcode >> 24) & 0xFFu);
    std::uint32_t len = static_cast<std::uint32_t>(payload.size());
    out[4] = static_cast<char>(len & 0xFFu);
    out[5] = static_cast<char>((len >> 8) & 0xFFu);
    out[6] = static_cast<char>((len >> 16) & 0xFFu);
    out[7] = static_cast<char>((len >> 24) & 0xFFu);
    if (!payload.empty()) std::memcpy(out.data() + 8, payload.data(), payload.size());
    return out;
}

// The value of a JSON "evt" string field. Discord's replies and dispatches are small and flat
// enough for this; anything unusual simply yields an empty string and is ignored.
std::string eventName(std::string_view json) {
    std::size_t at = 0;
    while ((at = json.find("\"evt\"", at)) != std::string_view::npos) {
        std::size_t i = at + 5;
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\r' || json[i] == '\n')) ++i;
        if (i >= json.size() || json[i] != ':') {
            at += 5;
            continue;
        }
        ++i;
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\r' || json[i] == '\n')) ++i;
        if (i >= json.size() || json[i] != '"') {
            at += 5;
            continue;
        }
        ++i;
        std::size_t start = i;
        while (i < json.size() && json[i] != '"' && json[i] != '\\') ++i;
        if (i < json.size() && json[i] == '"') return std::string(json.substr(start, i - start));
        at += 5;
    }
    return {};
}

} // namespace

struct Client::Impl {
    ClientOptions options;
    std::uint32_t pid = 0;

    std::mutex lifecycle; // serialises start() and stop()
    mutable std::mutex mutex;
    std::condition_variable cv;
    std::thread worker;
    bool stopping = false;
    std::optional<Activity> desired;
    bool wantClear = false;

    std::atomic<bool> isConnected{false};
    std::atomic<bool> isRunning{false};

    explicit Impl(ClientOptions opts) : options(std::move(opts)) {
        if (options.pid == 0) options.pid = currentPid();
        pid = options.pid;
        if (options.minUpdateIntervalMs < 0) options.minUpdateIntervalMs = 0;
        if (options.reconnectMinMs < 1) options.reconnectMinMs = 1;
        if (options.reconnectMaxMs < options.reconnectMinMs) options.reconnectMaxMs = options.reconnectMinMs;
        if (options.handshakeTimeoutMs < 50) options.handshakeTimeoutMs = 50;
    }

    void log(LogLevel level, std::string const& text) const {
        if (options.log) options.log(level, text);
    }

    bool stopRequested() const {
        std::lock_guard lock(mutex);
        return stopping;
    }

    void waitFor(std::chrono::milliseconds dur) {
        std::unique_lock lock(mutex);
        cv.wait_for(lock, dur, [this] { return stopping; });
    }

    void waitUntil(TimePoint when) {
        std::unique_lock lock(mutex);
        cv.wait_until(lock, when, [this] { return stopping; });
    }

    void run();
};

void Client::Impl::run() {
    auto transport = createTransport();
    if (!transport) {
        char const* why = platformUnsupportedReason();
        std::string text = "Discord Rich Presence is not available on this platform";
        if (why && *why) text += std::string(": ") + why;
        log(LogLevel::Warn, text);
        isRunning = false;
        return;
    }

    auto const minInterval = std::chrono::milliseconds(options.minUpdateIntervalMs);
    auto const reconnectMin = std::chrono::milliseconds(options.reconnectMinMs);
    auto const reconnectMax = std::chrono::milliseconds(options.reconnectMaxMs);
    auto const handshakeTimeout = std::chrono::milliseconds(options.handshakeTimeoutMs);
    auto backoff = reconnectMin;

    bool ready = false;
    bool loggedFailure = false;
    bool sentAnything = false;
    TimePoint nextAttempt{};
    TimePoint handshakeDeadline{};
    TimePoint lastSend{};
    Activity lastSent;
    std::string inBuffer;
    std::string const noncePrefix = "altflow-" + std::to_string(pid) + "-";
    std::uint64_t nonceSeq = 0;

    auto nextNonce = [&noncePrefix, &nonceSeq] { return noncePrefix + std::to_string(++nonceSeq); };

    auto disconnect = [&](char const* notice) {
        bool const wasReady = ready;
        transport->close();
        ready = false;
        isConnected = false;
        inBuffer.clear();
        sentAnything = false;
        lastSent = Activity{};
        nextAttempt = Clock::now() + backoff;
        backoff = std::min(backoff * 2, reconnectMax);
        if (wasReady) {
            log(LogLevel::Warn, "Discord RPC connection lost; reconnecting in the background");
            loggedFailure = false;
        }
        else if (!loggedFailure) {
            loggedFailure = true;
            log(LogLevel::Warn, notice ? notice : "Discord RPC connection failed; retrying in the background");
        }
    };

    while (!stopRequested()) {
        // 1. Open the local endpoint and send the handshake when an attempt is due.
        if (!transport->isOpen()) {
            TimePoint const now = Clock::now();
            if (now < nextAttempt) {
                waitUntil(nextAttempt);
                continue;
            }
            if (!transport->open()) {
                nextAttempt = now + backoff;
                backoff = std::min(backoff * 2, reconnectMax);
                if (!loggedFailure) {
                    loggedFailure = true;
                    log(LogLevel::Warn, "Discord is not running; AltFlow will connect when it starts");
                }
                waitUntil(nextAttempt);
                continue;
            }
            ready = false;
            sentAnything = false;
            lastSent = Activity{};
            inBuffer.clear();
            handshakeDeadline = Clock::now() + handshakeTimeout;
            std::string hsPayload = "{\"v\":1,\"client_id\":\"" + jsonEscape(options.applicationId) + "\"}";
            std::string hs = packFrame(0, hsPayload);
            if (!transport->write(hs.data(), hs.size())) {
                disconnect("Discord RPC handshake failed; retrying in the background");
                waitUntil(nextAttempt);
                continue;
            }
        }

        // 2. Drain whatever the local endpoint has ready. read() never blocks.
        bool broken = false;
        char temp[4096];
        for (;;) {
            int n = transport->read(temp, sizeof temp);
            if (n > 0) {
                inBuffer.append(temp, static_cast<std::size_t>(n));
                if (inBuffer.size() > kMaxBufferedBytes) {
                    broken = true;
                    break;
                }
            }
            else if (n < 0) {
                broken = true;
                break;
            }
            else {
                break;
            }
        }

        // 3. Decode complete frames.
        std::vector<std::pair<std::uint32_t, std::string>> incoming;
        while (!broken && inBuffer.size() >= 8) {
            auto const* p = reinterpret_cast<unsigned char const*>(inBuffer.data());
            std::uint32_t const opcode = le32(p);
            std::uint32_t const length = le32(p + 4);
            if (length > kMaxFrameSize) {
                broken = true;
                break;
            }
            if (inBuffer.size() < 8 + static_cast<std::size_t>(length)) break;
            incoming.emplace_back(opcode, inBuffer.substr(8, length));
            inBuffer.erase(0, 8 + static_cast<std::size_t>(length));
        }

        for (auto const& [opcode, payload] : incoming) {
            if (opcode == 2) { // CLOSE
                broken = true;
                break;
            }
            if (opcode == 3) { // PING -> PONG with the same payload
                std::string pong = packFrame(4, payload);
                if (!transport->write(pong.data(), pong.size())) {
                    broken = true;
                    break;
                }
                continue;
            }
            if (opcode != 1) continue; // FRAME only
            std::string const evt = eventName(payload);
            if (evt == "READY") {
                if (!ready) {
                    ready = true;
                    isConnected = true;
                    backoff = reconnectMin;
                    loggedFailure = false;
                    sentAnything = false;
                    lastSend = TimePoint{};
                    log(LogLevel::Info, std::string("Discord Rich Presence connected (") + transport->platformName() + ")");
                }
            }
            else if (evt == "ERROR") {
                log(LogLevel::Warn, "Discord RPC returned an error: " + payload.substr(0, 300));
            }
        }

        if (broken) {
            disconnect(nullptr);
            waitUntil(nextAttempt);
            continue;
        }

        if (!ready && Clock::now() >= handshakeDeadline) {
            disconnect("Discord RPC handshake timed out; retrying in the background");
            waitUntil(nextAttempt);
            continue;
        }

        // 4. Send the desired activity or a clear request when the connection is ready.
        if (ready) {
            bool sendActivity = false;
            bool sendClear = false;
            Activity activity;
            {
                std::unique_lock lock(mutex);
                if (wantClear) sendClear = true;
                else if (desired && (!sentAnything || *desired != lastSent)) {
                    sendActivity = true;
                    activity = *desired;
                }
            }

            TimePoint const now = Clock::now();
            bool const due = !sentAnything || (now - lastSend >= minInterval);
            bool const writeFailed = [&] {
                if (sendClear) {
                    std::string cmd = packFrame(1, clearActivityCommand(pid, nextNonce()));
                    if (!transport->write(cmd.data(), cmd.size())) return true;
                    {
                        std::unique_lock lock(mutex);
                        wantClear = false;
                    }
                    sentAnything = false; // nothing is shown until the next activity is sent
                    lastSend = now;
                    lastSent = Activity{};
                    return false;
                }
                if (sendActivity && due) {
                    std::string cmd = packFrame(1, setActivityCommand(activity, pid, nextNonce()));
                    if (!transport->write(cmd.data(), cmd.size())) return true;
                    sentAnything = true;
                    lastSent = activity;
                    lastSend = now;
                    return false;
                }
                return false;
            }();

            if (writeFailed) {
                disconnect(nullptr);
                waitUntil(nextAttempt);
                continue;
            }
        }

        // 5. Wait for new input, the next send deadline, or a stop request. No busy loop.
        if (!ready) {
            TimePoint const wake = std::min(handshakeDeadline, Clock::now() + std::chrono::milliseconds(50));
            waitUntil(wake);
        }
        else {
            auto wait = kReadPollInterval;
            bool pending = false;
            {
                std::unique_lock lock(mutex);
                pending = wantClear || (desired && (!sentAnything || *desired != lastSent));
            }
            if (pending) {
                if (sentAnything) {
                    TimePoint const dueAt = lastSend + minInterval;
                    auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(dueAt - Clock::now());
                    if (remaining.count() > 0) wait = std::min(wait, remaining);
                    else wait = std::chrono::milliseconds(0);
                }
                else {
                    wait = std::chrono::milliseconds(0);
                }
            }
            if (wait.count() > 0) waitFor(wait);
        }
    }

    // Clear the presence before the connection goes away, then close cleanly.
    if (transport->isOpen() && ready) {
        std::string cmd = packFrame(1, clearActivityCommand(pid, nextNonce()));
        (void)transport->write(cmd.data(), cmd.size());
    }
    if (transport->isOpen()) transport->close();
    isConnected = false;
    isRunning = false;
}

Client::Client(ClientOptions options) : m_impl(std::make_unique<Impl>(std::move(options))) {}

Client::~Client() {
    stop();
}

void Client::start() {
    std::lock_guard life(m_impl->lifecycle);
    std::lock_guard lock(m_impl->mutex);
    if (m_impl->worker.joinable()) return;
    m_impl->stopping = false;
    m_impl->isRunning = true;
    m_impl->worker = std::thread([impl = m_impl.get()] { impl->run(); });
}

void Client::stop() {
    std::lock_guard life(m_impl->lifecycle);
    std::thread toJoin;
    {
        std::lock_guard lock(m_impl->mutex);
        if (!m_impl->worker.joinable()) {
            m_impl->isConnected = false;
            return;
        }
        m_impl->stopping = true;
        m_impl->cv.notify_all();
        toJoin = std::move(m_impl->worker);
    }
    m_impl->cv.notify_all();
    if (toJoin.joinable()) toJoin.join();
    m_impl->isConnected = false;
    m_impl->isRunning = false;
}

void Client::setActivity(Activity const& activity) {
    {
        std::lock_guard lock(m_impl->mutex);
        m_impl->desired = activity;
        m_impl->wantClear = false;
    }
    m_impl->cv.notify_all();
}

void Client::clearActivity() {
    {
        std::lock_guard lock(m_impl->mutex);
        m_impl->desired.reset();
        m_impl->wantClear = true;
    }
    m_impl->cv.notify_all();
}

bool Client::running() const {
    return m_impl->isRunning.load();
}

bool Client::connected() const {
    return m_impl->isConnected.load();
}

} // namespace aa::discord
