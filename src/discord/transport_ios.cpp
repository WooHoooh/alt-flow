// iOS has no local Discord IPC that a Geode mod can use without authentication. Per Discord's
// official documentation (Setting Rich Presence -> "Rich Presence Without Authentication"):
// "Rich Presence via RPC (Remote Procedure Call) is supported on desktop, and on Android (from
// Social SDK 1.10+). It does not support iOS, console, or web clients."
//
// On iOS, presence is only available through the Discord Social SDK after account linking with
// OAuth2 and the deep-link redirect discord-<APP_ID>:/authorize/callback. A Geode mod runs inside
// Geometry Dash and does not own that app's URL scheme or ship the Social SDK binaries, so there
// is no safe way to publish presence here. This file is therefore a clean no-op transport.
//
// It uses no Objective-C, no dynamic code generation, no runtime memory patches and no worker
// thread, so it behaves the same in JIT and JIT-less iOS builds. When this header is built for
// any other platform, the whole file compiles to an empty translation unit; the active factory
// comes from transport_win.cpp or transport_unix.cpp.

#include "transport.hpp"

#if AA_DISCORD_IOS

namespace aa::discord {

std::unique_ptr<Transport> createTransport() {
    return nullptr;
}

bool platformSupportsPresence() {
    return false;
}

char const* platformUnsupportedReason() {
    return "Discord Rich Presence is not available without account linking on iOS, so it is off on this platform";
}

} // namespace aa::discord

#endif
