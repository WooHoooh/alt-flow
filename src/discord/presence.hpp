#pragma once

// Geode-facing Discord Rich Presence API for AltFlow. The game code only calls these small
// notifications; all protocol, threading and platform work lives in src/discord/*.cpp.

#include <string>
#include <string_view>

namespace aa::discord {

// Starts the presence system from the current "discord-presence" setting. Safe to call twice.
// On platforms without a supported local RPC (Android, iOS) this logs why and does nothing.
void start();

// Game state notifications. All are safe to call from the main thread and cheap when the state
// did not change. They coalesce into one Discord activity.
void setPanelOpen(bool open);
void enterLevel(std::string const& levelName);
void leaveLevel();
void setGameplay(bool assistActive, std::string_view modeKey, bool waveControl);

// Clears the Discord activity and stops the worker thread. Called when the game exits.
void shutdown();

// True when the presence client is currently running (enabled and supported on this platform).
bool active();

} // namespace aa::discord
