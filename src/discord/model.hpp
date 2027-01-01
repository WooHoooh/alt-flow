#pragma once

// Discord Rich Presence model for AltFlow. Pure C++: no Geode, no OS sockets, no threads, so
// tests/discord_test.cpp can check every string and every field on any machine.
//
// Protocol facts used here (Discord RPC over IPC, docs.discord.com/developers/topics/rpc):
//   * SET_ACTIVITY activity: type 0 (Playing), details/state up to 128 characters each,
//     assets.large_image / small_image up to 256 characters (uploaded Art Asset key or URL),
//     large_text / small_text up to 128 characters, at most two buttons with a label of 1-32
//     characters and a URL of 1-512 characters.
//   * timestamps.start is a Unix time in SECONDS for the RPC IPC layer (the gateway uses
//     milliseconds; the RPC example and the Social SDK use time(nullptr)).
//   * Clients may only update game status 5 times per 20 seconds.

#include <cstdint>
#include <string>
#include <string_view>

namespace aa::discord {

inline constexpr char const* kApplicationId = "1588361429059248231";
inline constexpr char const* kApplicationName = "AltFlow";
inline constexpr char const* kWebsiteUrl = "https://altflowgd.netlify.app/";
inline constexpr char const* kDiscordInviteUrl = "https://discord.gg/GBq4D7sWv";

// Art Asset keys uploaded to the AltFlow Discord application (Rich Presence -> Art Assets).
// Discord lowercases asset keys when they are uploaded; these are already lowercase.
inline constexpr char const* kLogoAssetKey = "altflow_logo"; // large image: main AltFlow logo
inline constexpr char const* kIconAssetKey = "altflow_icon"; // small image: secondary AltFlow icon

inline constexpr std::size_t kMaxDetails = 128;
inline constexpr std::size_t kMaxState = 128;
inline constexpr std::size_t kMaxImageText = 128;
inline constexpr std::size_t kMaxButtonLabel = 32;
inline constexpr std::size_t kMaxButtonUrl = 512;

struct GameState {
    bool panelOpen = false;    // the AltFlow control panel is on screen
    bool inLevel = false;      // a level is being played (or paused)
    std::string levelName;     // shown as the state line in a level
    std::string modeKey = "cube"; // cube, ship, ball, ufo, wave, robot, spider, swing
    bool assistActive = false; // the assist is sending clicks right now
    bool waveControl = false;  // Controllable wave is on
};

struct Activity {
    std::string name = kApplicationName;
    std::string details;
    std::string state;
    std::int64_t startUnix = 0; // session start, Unix seconds; 0 omits the timer
    std::string largeImage = kLogoAssetKey;
    std::string largeText;
    std::string largeUrl;
    std::string smallImage = kIconAssetKey;
    std::string smallText;
    std::string button1Label;
    std::string button1Url;
    std::string button2Label;
    std::string button2Url;

    bool operator==(Activity const&) const = default;
};

// Drops control characters and invalid UTF-8, turns runs of whitespace into one space and trims
// the ends. The result is safe to send in JSON and safe to show in one Discord line.
std::string sanitizeText(std::string_view text, std::size_t maxChars);

// The English mode name for a mode key ("ship" -> "Ship"); "Cube" for an unknown key.
std::string modeName(std::string_view modeKey);

// The activity AltFlow shows for the given game state. Always carries details, state, assets,
// both buttons and the elapsed-time start when sessionStartUnix is non-zero.
Activity buildActivity(GameState const& state, std::int64_t sessionStartUnix);

// JSON helpers. Invalid UTF-8 and control characters are escaped or replaced so the output is
// always valid JSON.
std::string jsonEscape(std::string_view text);

// {"v":1,"client_id":"<kApplicationId>"} (handshake payload).
std::string handshakePayload();

// {"cmd":"SET_ACTIVITY","args":{"pid":<pid>,"activity":{...}},"nonce":"<nonce>"}
std::string setActivityCommand(Activity const& activity, std::uint32_t pid, std::string_view nonce);

// {"cmd":"SET_ACTIVITY","args":{"pid":<pid>,"activity":null},"nonce":"<nonce>"}
std::string clearActivityCommand(std::uint32_t pid, std::string_view nonce);

} // namespace aa::discord
