#pragma once

// Background Discord RPC client for AltFlow. Owns one worker thread and the local transport.
// It performs the handshake, sends SET_ACTIVITY, throttles updates, survives Discord not running
// or restarting, and clears the activity on stop. No Geode dependency: the Geode-facing wrapper
// is src/discord/presence.cpp, and tests/discord_test.cpp drives this class against a fake
// Discord IPC server on Unix.

#include "model.hpp"
#include "transport.hpp"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace aa::discord {

enum class LogLevel { Info, Warn };
using LogFn = std::function<void(LogLevel, std::string const&)>;

struct ClientOptions {
    std::string applicationId = kApplicationId;
    std::uint32_t pid = 0; // 0 means the current process id
    std::int64_t minUpdateIntervalMs = 5000;  // Discord allows 5 updates per 20 seconds
    std::int64_t reconnectMinMs = 5000;       // first wait after a failed connection
    std::int64_t reconnectMaxMs = 30000;      // upper bound for the exponential backoff
    std::int64_t handshakeTimeoutMs = 5000;   // READY must arrive within this time
    LogFn log;
};

// Thread-safe. All methods may be called from any thread.
class Client {
public:
    explicit Client(ClientOptions options = {});
    ~Client();

    Client(Client const&) = delete;
    Client& operator=(Client const&) = delete;

    // Starts the worker thread. Calling it again while running does nothing.
    void start();

    // Clears the activity when connected, closes the transport and joins the worker thread.
    // Returns when the worker has stopped. Safe to call when not running.
    void stop();

    // Replaces the desired activity. The worker sends it after the handshake; later changes are
    // coalesced and sent no more often than minUpdateIntervalMs. Equal activities are not resent.
    void setActivity(Activity const& activity);

    // Removes the activity without stopping the client (for example when the player turns
    // Rich Presence off while the game is running).
    void clearActivity();

    bool running() const;
    bool connected() const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace aa::discord
