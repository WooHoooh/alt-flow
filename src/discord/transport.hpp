#pragma once

// The local connection that carries Discord RPC frames. One implementation is built per target:
//   Windows  -> named pipe \\.\pipe\discord-ipc-0..9            (transport_win.cpp)
//   macOS    -> Unix socket in XDG_RUNTIME_DIR / TMPDIR / tmp    (transport_unix.cpp)
//   Android  -> no raw IPC from a mod; needs the Discord Social SDK (transport_android.cpp)
//   iOS      -> no unauthenticated RPC; needs account linking   (transport_ios.cpp)
// The factories below are defined by exactly one of those files on each target.

#include <cstddef>
#include <memory>

#if defined(__APPLE__)
#  include <TargetConditionals.h>
#endif

#if defined(_WIN32)
#  define AA_DISCORD_DESKTOP_WINDOWS 1
#else
#  define AA_DISCORD_DESKTOP_WINDOWS 0
#endif
#if defined(__APPLE__)
#  if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
#    define AA_DISCORD_IOS 1
#  else
#    define AA_DISCORD_IOS 0
#  endif
#else
#  define AA_DISCORD_IOS 0
#endif
#if defined(__ANDROID__)
#  define AA_DISCORD_ANDROID 1
#else
#  define AA_DISCORD_ANDROID 0
#endif
#if !AA_DISCORD_DESKTOP_WINDOWS && !AA_DISCORD_IOS && !AA_DISCORD_ANDROID
#  define AA_DISCORD_DESKTOP_UNIX 1
#else
#  define AA_DISCORD_DESKTOP_UNIX 0
#endif

namespace aa::discord {

class Transport {
public:
    virtual ~Transport() = default;

    // Tries the Discord IPC endpoints in order. Returns true when connected.
    virtual bool open() = 0;

    // Closes the connection. Safe to call when it is already closed.
    virtual void close() = 0;

    virtual bool isOpen() const = 0;

    // Writes all bytes. Returns false when the connection is broken.
    virtual bool write(void const* data, std::size_t size) = 0;

    // Non-blocking read. Returns > 0 bytes read, 0 when no bytes are ready, < 0 when the
    // connection is closed or failed.
    virtual int read(void* buffer, std::size_t size) = 0;

    // Short name for log lines: "win-pipe", "unix-socket".
    virtual char const* platformName() const = 0;
};

// Creates the transport for this target, or nullptr when this target cannot use local RPC.
std::unique_ptr<Transport> createTransport();

// False on Android and iOS, where a Geode mod cannot use unauthenticated Discord RPC.
bool platformSupportsPresence();

// Empty when supported. Otherwise a short English reason for the log and the settings note.
char const* platformUnsupportedReason();

} // namespace aa::discord
