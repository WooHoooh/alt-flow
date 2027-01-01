// Geode-facing Discord Rich Presence wrapper for AltFlow. The game calls the small notifications
// in presence.hpp; this file owns the single Client, reads the "discord-presence" setting, and
// clears the activity when the game exits. Protocol, sockets and the worker thread live in
// client.cpp / transport_*.cpp. On Android and iOS start() never creates a thread.

#include "presence.hpp"

#include "client.hpp"
#include "model.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <atomic>
#include <ctime>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

using namespace geode::prelude;

namespace aa::discord {
namespace {

std::mutex g_mutex;
GameState g_state;
std::unique_ptr<Client> g_client;
std::int64_t g_sessionStart = 0;

// The last activity handed to the client, so an unchanged state does not wake the worker.
Activity g_lastActivity;
bool g_hasLastActivity = false;

LogFn geodeLog() {
    return [](LogLevel level, std::string const& text) {
        if (level == LogLevel::Warn) geode::log::warn("Alt Flow Discord: {}", text);
        else geode::log::info("Alt Flow Discord: {}", text);
    };
}

// Caller holds g_mutex. Builds the activity for the current state and sends it only if it
// differs from the last one. The client thread does its own throttling and deduplication too.
void pushStateLocked() {
    if (!g_client) return;
    Activity activity = buildActivity(g_state, g_sessionStart);
    if (g_hasLastActivity && activity == g_lastActivity) return;
    g_lastActivity = std::move(activity);
    g_hasLastActivity = true;
    g_client->setActivity(g_lastActivity);
}

} // namespace

void start() {
    if (!platformSupportsPresence()) {
        static std::atomic<bool> logged{false};
        if (!logged.exchange(true)) {
            char const* why = platformUnsupportedReason();
            std::string text = "Rich Presence unavailable on this platform";
            if (why && *why) text += std::string(": ") + why;
            geode::log::info("Alt Flow Discord: {}", text);
        }
        return;
    }

    bool enabled = Mod::get()->getSettingValue<bool>("discord-presence");
    if (!enabled) {
        geode::log::info("Alt Flow Discord: Rich Presence is off in settings");
        return;
    }

    {
        std::lock_guard lock(g_mutex);
        if (g_client) return;
        if (g_sessionStart == 0) g_sessionStart = static_cast<std::int64_t>(std::time(nullptr));
        ClientOptions options;
        options.log = geodeLog();
        auto client = std::make_unique<Client>(std::move(options));
        g_client = std::move(client);
        g_client->start();
        g_lastActivity = buildActivity(g_state, g_sessionStart);
        g_hasLastActivity = true;
        g_client->setActivity(g_lastActivity);
    }
    geode::log::info("Alt Flow Discord: Rich Presence enabled");
}

void setPanelOpen(bool open) {
    std::lock_guard lock(g_mutex);
    if (g_state.panelOpen == open) return;
    g_state.panelOpen = open;
    pushStateLocked();
}

void enterLevel(std::string const& levelName) {
    std::lock_guard lock(g_mutex);
    if (g_state.inLevel && g_state.levelName == levelName) return;
    g_state.inLevel = true;
    g_state.levelName = levelName;
    pushStateLocked();
}

void leaveLevel() {
    std::lock_guard lock(g_mutex);
    bool const changed = g_state.inLevel || !g_state.levelName.empty() || g_state.assistActive || g_state.modeKey != "cube";
    g_state.inLevel = false;
    g_state.levelName.clear();
    g_state.assistActive = false;
    g_state.modeKey = "cube";
    if (changed) pushStateLocked();
}

void setGameplay(bool assistActive, std::string_view modeKey, bool waveControl) {
    std::lock_guard lock(g_mutex);
    bool sameMode = modeKey.size() == g_state.modeKey.size() &&
                    std::equal(modeKey.begin(), modeKey.end(), g_state.modeKey.begin());
    if (g_state.assistActive == assistActive && g_state.waveControl == waveControl && sameMode) return;
    g_state.assistActive = assistActive;
    g_state.waveControl = waveControl;
    if (!sameMode) g_state.modeKey.assign(modeKey);
    pushStateLocked();
}

void shutdown() {
    std::unique_ptr<Client> client;
    {
        std::lock_guard lock(g_mutex);
        client = std::move(g_client);
        g_sessionStart = 0;
        g_hasLastActivity = false;
        g_lastActivity = Activity{};
    }
    if (client) client->stop();
}

bool active() {
    std::lock_guard lock(g_mutex);
    return g_client != nullptr && g_client->running();
}

} // namespace aa::discord

$on_mod(Loaded) {
    listenForAllSettingChanges([](std::string_view key, std::shared_ptr<SettingV3>) {
        if (key != "discord-presence") return;
        if (Mod::get()->getSettingValue<bool>("discord-presence")) aa::discord::start();
        else aa::discord::shutdown();
    });
    aa::discord::start();
}

$on_game(Exiting) {
    aa::discord::shutdown();
}
