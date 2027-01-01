# Discord Rich Presence: platform and JIT / JIT-less review

Reviewed files: `src/discord/model.hpp`, `model.cpp`, `client.hpp`, `client.cpp`,
`transport.hpp`, `transport_win.cpp`, `transport_unix.cpp`, `transport_android.cpp`,
`transport_ios.cpp`, `presence.hpp`.

`src/discord/presence.cpp` (the Geode wrapper) was reviewed after integration; the results are at
the end of this document.

## Code path per platform

`src/discord/transport.hpp` selects exactly one factory on each target:

| Target | Macros | Active file | Transport | Worker thread |
| --- | --- | --- | --- | --- |
| Windows (x64) | `_WIN32=1` | `transport_win.cpp` | Named pipe `\\?\pipe\discord-ipc-0..9` | Yes (desktop) |
| macOS (x64/arm64) | `__APPLE__`, `TARGET_OS_IPHONE=0` | `transport_unix.cpp` | Unix socket in `$XDG_RUNTIME_DIR`, `$TMPDIR`, `$TMP`, `$TEMP`, `/tmp` | Yes (desktop) |
| Android 32/64 | `__ANDROID__=1` | `transport_android.cpp` | Stub: `createTransport()` = `nullptr`, `platformSupportsPresence()` = `false` | None |
| iOS (JIT or JIT-less) | `__APPLE__`, `TARGET_OS_IPHONE=1` | `transport_ios.cpp` | Stub: `createTransport()` = `nullptr`, `platformSupportsPresence()` = `false` | None |

On iOS, `TargetConditionals.h` sets `TARGET_OS_IPHONE=1` (also on the simulator), so
`AA_DISCORD_IOS=1` and `AA_DISCORD_DESKTOP_UNIX=0`. `transport_unix.cpp` and `transport_win.cpp`
compile to empty translation units there; `transport_ios.cpp` defines the three factory symbols.
On Android, `transport_android.cpp` does the same.

## JIT / JIT-less analysis (iOS)

- No runtime code generation, no `mmap`/`mprotect`/`VM_PROT_EXECUTE`, no `VirtualProtect`, no
  `BytePatch`, no inline assembly, no `dlopen`/`dlsym`, no fork/exec, no jailbreak or
  `sysctl` checks exist anywhere in `src/discord/` (checked by search).
- The module adds no `$modify` hooks itself. It only exposes plain functions in
  `presence.hpp` that existing game code calls, plus the Geode events planned in
  `presence.cpp` (`$on_mod(Loaded)`, `$on_game(Exiting)`), which are part of Geode v5.11.2 and
  v6.x and are resolved at compile time like the rest of the mod.
- `transport_ios.cpp` contains no Objective-C, no Apple-only runtime API and no background
  thread. Its three functions return constants.
- `client.cpp` is standard C++ (threads, condition variables, sockets in the Unix transport) and
  compiles on iOS as part of the normal Geode build. On iOS the active transport is the stub, so
  `Client::Impl::run()` takes its first branch: `createTransport()` returns `nullptr`, it logs one
  warning and returns. It never opens a socket and never sends anything to Discord.
- Therefore the Discord module behaves identically in JIT and JIT-less iOS builds: both get the
  same no-op fallback. No JIT-only assumption or static-hooking conflict was found in the
  reviewed files.

## Android / iOS official limitations

Discord's official documentation ("Setting Rich Presence", section "Rich Presence Without
Authentication") says RPC without authentication is supported on desktop and on Android only from
Discord Social SDK 1.10+ (with the Discord app installed and signed in), and is not supported on
iOS, console or web. On iOS, presence requires the Discord Social SDK with account linking and a
deep link (`discord-<APP_ID>:/authorize/callback`). A Geode mod runs inside Geometry Dash, does not
own that URL scheme and does not bundle the SDK binaries, so both mobile platforms use the safe
no-op fallback. On Android there is no documented local IPC channel a third-party app can open
directly.

## Geode wrapper checks (`src/discord/presence.cpp`)

1. `start()` returns before constructing `Client` when `platformSupportsPresence()` is false, so
   Android and iOS never spawn a worker thread. Verified in `presence.cpp`.
2. `$on_game(Exiting)` calls `shutdown()`, which moves the `Client` out, calls `stop()` (clear the
   activity, close the transport, join the worker) and resets the session start. Verified.
3. The wrapper uses only APIs present in Geode v5.11.2 and v6.x: `$on_mod(Loaded)`,
   `$on_game(Exiting)`, `listenForAllSettingChanges`, `Mod::get()->getSettingValue<bool>` and
   `geode::log::info`/`warn` (the logger mutex makes calls from the worker thread safe). Verified
   against the headers of both versions.
4. The wrapper has no machine-specific or JIT-dependent code. The iOS path is identical in JIT and
   JIT-less builds: `start()` logs the platform reason once and does nothing else.
