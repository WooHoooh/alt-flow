// Discord Rich Presence model and JSON for AltFlow. Pure C++: tested by tests/discord_test.cpp.

#include "model.hpp"

#include <cstdio>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace aa::discord {
namespace {

unsigned char byteAt(std::string_view s, std::size_t at) {
    return at < s.size() ? static_cast<unsigned char>(s[at]) : 0;
}

bool isContinuation(std::string_view s, std::size_t at) {
    return at < s.size() && (byteAt(s, at) & 0xC0u) == 0x80u;
}

// Decodes one valid UTF-8 sequence starting at `i`. Returns its length (1..4), or 0 when the
// bytes there are not valid UTF-8. Overlong forms, surrogates and values past U+10FFFF are
// rejected, so the result is always valid UTF-8.
std::size_t decodeUtf8(std::string_view s, std::size_t i, std::uint32_t& cp) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80u) {
        cp = c;
        return 1;
    }
    if (c >= 0xC2u && c <= 0xDFu) {
        if (!isContinuation(s, i + 1)) return 0;
        cp = (static_cast<std::uint32_t>(c & 0x1Fu) << 6) | (static_cast<std::uint32_t>(byteAt(s, i + 1)) & 0x3Fu);
        return 2;
    }
    if (c >= 0xE0u && c <= 0xEFu) {
        if (!isContinuation(s, i + 1) || !isContinuation(s, i + 2)) return 0;
        unsigned char b1 = byteAt(s, i + 1);
        if (c == 0xE0u && b1 < 0xA0u) return 0; // overlong
        if (c == 0xEDu && b1 >= 0xA0u) return 0; // UTF-16 surrogate half
        cp = (static_cast<std::uint32_t>(c & 0x0Fu) << 12) |
             (static_cast<std::uint32_t>(b1 & 0x3Fu) << 6) |
             (static_cast<std::uint32_t>(byteAt(s, i + 2)) & 0x3Fu);
        return 3;
    }
    if (c >= 0xF0u && c <= 0xF4u) {
        if (!isContinuation(s, i + 1) || !isContinuation(s, i + 2) || !isContinuation(s, i + 3)) return 0;
        unsigned char b1 = byteAt(s, i + 1);
        if (c == 0xF0u && b1 < 0x90u) return 0; // overlong
        if (c == 0xF4u && b1 > 0x8Fu) return 0; // past U+10FFFF
        cp = (static_cast<std::uint32_t>(c & 0x07u) << 18) |
             (static_cast<std::uint32_t>(b1 & 0x3Fu) << 12) |
             (static_cast<std::uint32_t>(byteAt(s, i + 2) & 0x3Fu) << 6) |
             (static_cast<std::uint32_t>(byteAt(s, i + 3) & 0x3Fu));
        return 4;
    }
    return 0;
}

bool isWhitespace(std::uint32_t cp) {
    return cp == 0x20u || cp == 0x09u || cp == 0x0Au || cp == 0x0Du || cp == 0x0Bu || cp == 0x0Cu ||
           cp == 0x2028u || cp == 0x2029u;
}

bool isControl(std::uint32_t cp) {
    return cp < 0x20u || cp == 0x7Fu || (cp >= 0x80u && cp <= 0x9Fu);
}

} // namespace

std::string sanitizeText(std::string_view text, std::size_t maxChars) {
    if (maxChars == 0) return {};
    std::string out;
    out.reserve(text.size() < 256 ? text.size() : 256);
    std::size_t count = 0; // Unicode code points written
    bool pendingSpace = false;

    for (std::size_t i = 0; i < text.size();) {
        std::uint32_t cp = 0;
        std::size_t len = decodeUtf8(text, i, cp);
        if (len == 0) {
            ++i; // invalid byte: drop it
            continue;
        }
        if (isWhitespace(cp)) {
            if (!out.empty()) pendingSpace = true;
            i += len;
            continue;
        }
        if (isControl(cp)) {
            i += len;
            continue;
        }
        if (count >= maxChars) break;
        if (pendingSpace) {
            if (count + 1 >= maxChars) break; // no room for the space and at least one more character
            out.push_back(' ');
            ++count;
            pendingSpace = false;
        }
        if (count >= maxChars) break;
        out.append(text.substr(i, len));
        ++count;
        i += len;
    }
    return out;
}

std::string modeName(std::string_view modeKey) {
    if (modeKey == "ship") return "Ship";
    if (modeKey == "ball") return "Ball";
    if (modeKey == "ufo") return "UFO";
    if (modeKey == "wave") return "Wave";
    if (modeKey == "robot") return "Robot";
    if (modeKey == "spider") return "Spider";
    if (modeKey == "swing") return "Swing";
    return "Cube";
}

std::string jsonEscape(std::string_view text) {
    static constexpr char hex[] = "0123456789abcdef";
    std::string out;
    out.reserve(text.size() + 8);
    for (std::size_t i = 0; i < text.size();) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x80u) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (c < 0x20u || c == 0x7Fu) {
                        out += "\\u00";
                        out.push_back(hex[(c >> 4) & 0x0Fu]);
                        out.push_back(hex[c & 0x0Fu]);
                    }
                    else {
                        out.push_back(static_cast<char>(c));
                    }
                    break;
            }
            ++i;
            continue;
        }
        std::uint32_t cp = 0;
        std::size_t len = decodeUtf8(text, i, cp);
        if (len == 0) {
            out += "\xEF\xBF\xBD"; // U+FFFD for an invalid byte, so the JSON stays valid UTF-8
            ++i;
            continue;
        }
        out.append(text.substr(i, len));
        i += len;
    }
    return out;
}

Activity buildActivity(GameState const& state, std::int64_t sessionStartUnix) {
    Activity activity;
    activity.name = kApplicationName;
    activity.largeImage = kLogoAssetKey;
    activity.largeText = "AltFlow - spam assist for Geometry Dash";
    activity.largeUrl = kWebsiteUrl;
    activity.smallImage = kIconAssetKey;

    std::string const level = sanitizeText(state.levelName, kMaxState);
    // Discord expects a state value of at least two characters; a one-letter level name falls
    // back to a readable generic line instead of an invalid or awkward activity.
    bool levelUsable = false;
    {
        std::size_t chars = 0;
        for (unsigned char c : level) {
            if ((c & 0xC0u) != 0x80u && ++chars >= 2) {
                levelUsable = true;
                break;
            }
        }
    }
    std::string const levelOrFallback = levelUsable ? level : "In a level";
    if (state.panelOpen) {
        activity.details = "Using AltFlow settings";
        activity.state = state.inLevel ? levelOrFallback : "Main menu";
        activity.smallText = "AltFlow control panel";
    }
    else if (state.inLevel) {
        activity.details = "Playing Geometry Dash with AltFlow";
        activity.state = levelOrFallback;
        if (state.assistActive) {
            // Do not name this variable "small": the Windows SDK headers define that as a macro.
            std::string modeLine = "Assist active: " + modeName(state.modeKey);
            if (state.waveControl && state.modeKey == "wave") modeLine += " (Controllable wave)";
            activity.smallText = std::move(modeLine);
        }
        else {
            activity.smallText = "Assist ready";
        }
    }
    else {
        activity.details = "Playing AltFlow";
        activity.state = "Main menu";
        activity.smallText = "Spam assist for Geometry Dash";
    }

    activity.details = sanitizeText(activity.details, kMaxDetails);
    activity.state = sanitizeText(activity.state, kMaxState);
    activity.largeText = sanitizeText(activity.largeText, kMaxImageText);
    activity.smallText = sanitizeText(activity.smallText, kMaxImageText);
    activity.largeImage = sanitizeText(activity.largeImage, 256);
    activity.smallImage = sanitizeText(activity.smallImage, 256);
    activity.button1Label = sanitizeText("Get AltFlow", kMaxButtonLabel);
    activity.button1Url = sanitizeText(kWebsiteUrl, kMaxButtonUrl);
    activity.button2Label = sanitizeText("Join the Discord", kMaxButtonLabel);
    activity.button2Url = sanitizeText(kDiscordInviteUrl, kMaxButtonUrl);
    activity.startUnix = sessionStartUnix;
    return activity;
}

std::string handshakePayload() {
    return std::string("{\"v\":1,\"client_id\":\"") + jsonEscape(kApplicationId) + "\"}";
}

std::string setActivityCommand(Activity const& activity, std::uint32_t pid, std::string_view nonce) {
    std::string out;
    out.reserve(512 + activity.details.size() + activity.state.size());
    out += "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":";
    out += std::to_string(pid);
    out += ",\"activity\":{";

    out += "\"name\":\"";
    out += jsonEscape(activity.name);
    out += "\",\"type\":0";
    if (!activity.details.empty()) {
        out += ",\"details\":\"";
        out += jsonEscape(activity.details);
        out += "\"";
    }
    if (!activity.state.empty()) {
        out += ",\"state\":\"";
        out += jsonEscape(activity.state);
        out += "\"";
    }
    if (activity.startUnix > 0) {
        out += ",\"timestamps\":{\"start\":";
        out += std::to_string(activity.startUnix);
        out += "}";
    }

    std::string assets;
    auto addAsset = [&assets](char const* key, std::string const& value) {
        if (value.empty()) return;
        if (!assets.empty()) assets += ',';
        assets += '"';
        assets += key;
        assets += "\":\"";
        assets += jsonEscape(value);
        assets += '"';
    };
    addAsset("large_image", activity.largeImage);
    addAsset("large_text", activity.largeText);
    addAsset("large_url", activity.largeUrl);
    addAsset("small_image", activity.smallImage);
    addAsset("small_text", activity.smallText);
    if (!assets.empty()) {
        out += ",\"assets\":{";
        out += assets;
        out += "}";
    }

    std::string buttons;
    auto addButton = [&buttons](std::string const& label, std::string const& url) {
        if (label.empty() || url.empty()) return;
        if (!buttons.empty()) buttons += ',';
        buttons += "{\"label\":\"";
        buttons += jsonEscape(label);
        buttons += "\",\"url\":\"";
        buttons += jsonEscape(url);
        buttons += "\"}";
    };
    addButton(activity.button1Label, activity.button1Url);
    addButton(activity.button2Label, activity.button2Url);
    if (!buttons.empty()) {
        out += ",\"buttons\":[";
        out += buttons;
        out += "]";
    }

    out += "}},\"nonce\":\"";
    out += jsonEscape(nonce);
    out += "\"}";
    return out;
}

std::string clearActivityCommand(std::uint32_t pid, std::string_view nonce) {
    return std::string("{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":") + std::to_string(pid) +
           ",\"activity\":null},\"nonce\":\"" + jsonEscape(nonce) + "\"}";
}

} // namespace aa::discord
