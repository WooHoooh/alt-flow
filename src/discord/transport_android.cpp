// AltFlow Discord Rich Presence: Android transport.
//
// Official Discord documentation (docs.discord.com/developers/discord-social-sdk/
// development-guides/setting-rich-presence, "Rich Presence Without Authentication"):
//   * Rich Presence via RPC without authentication is supported on desktop, and on Android
//     only from Discord Social SDK 1.10+ (the Discord app must be installed and signed in).
//   * There is no documented local IPC socket or pipe that a third-party Android app can open
//     directly, so the desktop named-pipe / Unix-socket protocol does not apply here.
//   * The Discord Social SDK is a native library distributed through the Discord Developer
//     Portal. This mod does not bundle it, so Android has no working local RPC transport.
//
// Safe fallback: report no support, create no transport and start no thread. AltFlow and
// Geometry Dash keep working normally; the rest of the mod never calls into this file.

#include "transport.hpp"

#if AA_DISCORD_ANDROID

namespace aa::discord {

std::unique_ptr<Transport> createTransport() {
    return nullptr;
}

bool platformSupportsPresence() {
    return false;
}

char const* platformUnsupportedReason() {
    return "Discord Rich Presence on Android needs the Discord Social SDK 1.10 or newer, which this build does not bundle";
}

} // namespace aa::discord

#endif // AA_DISCORD_ANDROID
