#pragma once

// Per-level Alt Flow profiles. This half has no Geode in it: it stores the values, checks them and
// turns them into one line-based text blob for Mod::setSavedValue. main.cpp copies the values to
// and from the real settings, and tests/profiles_test.cpp checks the switching and fallbacks.

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace aa {

constexpr int kProfileModeCount = 8;

// The order matches Mode in main.cpp and kModeKeys in the panel:
// cube, ship, ball, ufo, wave, robot, spider, swing.
inline constexpr char const* kProfileModeKeys[kProfileModeCount] = {
    "mode-cube", "mode-ship", "mode-ball", "mode-ufo", "mode-wave", "mode-robot", "mode-spider", "mode-swing",
};

struct ProfileValues {
    bool enabled = true;
    int trigger = 8;
    bool quickStart = false;
    std::string handBack = "quick";
    bool goStraight = true;
    std::string rhythm = "fixed";
    int hold = 50;
    int cpsShip = 20;
    int cpsWave = 15;
    int cpsUfo = 12;
    int cpsSwing = 12;
    int targetCps = 10;
    bool waveControl = false;
    std::string wavePath = "straight";
    int waveAngle = 20;
    std::array<bool, kProfileModeCount> modes{false, true, false, true, true, false, false, true};

    bool operator==(ProfileValues const&) const = default;
};

// Keep a profile serialisable even if a caller hands over a value outside the ranges in
// mod.json. Without this, an out-of-range value would be written to saved data and then ignored
// (falling back to a built-in default) the next time the profile file is read.
inline ProfileValues sanitizeValues(ProfileValues v) {
    v.trigger = std::clamp(v.trigger, 3, 30);
    v.hold = std::clamp(v.hold, 10, 90);
    v.cpsShip = std::clamp(v.cpsShip, 2, 60);
    v.cpsWave = std::clamp(v.cpsWave, 2, 60);
    v.cpsUfo = std::clamp(v.cpsUfo, 2, 60);
    v.cpsSwing = std::clamp(v.cpsSwing, 2, 60);
    v.targetCps = std::clamp(v.targetCps, 2, 60);
    v.waveAngle = std::clamp(v.waveAngle, 5, 35);
    if (v.handBack != "quick" && v.handBack != "original") v.handBack = "quick";
    if (v.rhythm != "fixed" && v.rhythm != "match your speed") v.rhythm = "fixed";
    if (v.wavePath != "straight" && v.wavePath != "up" && v.wavePath != "down") v.wavePath = "straight";
    return v;
}

struct LevelProfile {
    std::string key; // stable identity: level ID / type, or a hash of the level data; never only a name
    std::string name;
    ProfileValues values;
};

namespace detail {

inline bool parseBool(bool& out, std::string_view text) {
    if (text == "1" || text == "true") {
        out = true;
        return true;
    }
    if (text == "0" || text == "false") {
        out = false;
        return true;
    }
    return false;
}

inline bool parseInt(int& out, std::string_view text, int low, int high) {
    if (text.empty()) return false;
    int value = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
    if (value < low || value > high) return false;
    out = value;
    return true;
}

inline bool parseOneOf(std::string& out, std::string_view text, std::initializer_list<std::string_view> options) {
    for (auto option : options) {
        if (text == option) {
            out = std::string(option);
            return true;
        }
    }
    return false;
}

inline bool isKnownField(std::string_view field) {
    for (int i = 0; i < kProfileModeCount; ++i) {
        if (field == kProfileModeKeys[i]) return true;
    }
    return field == "enabled" || field == "trigger-cps" || field == "quick-start" ||
           field == "hand-back" || field == "go-straight" || field == "rhythm" ||
           field == "hold-percent" || field == "cps-ship" || field == "cps-wave" ||
           field == "cps-ufo" || field == "cps-swing" || field == "target-cps" ||
           field == "wave-control" || field == "wave-path" || field == "wave-angle";
}

inline bool applyField(ProfileValues& values, std::string_view field, std::string_view text) {
    if (field == "enabled") return parseBool(values.enabled, text);
    if (field == "trigger-cps") return parseInt(values.trigger, text, 3, 30);
    if (field == "quick-start") return parseBool(values.quickStart, text);
    if (field == "hand-back") return parseOneOf(values.handBack, text, {"quick", "original"});
    if (field == "go-straight") return parseBool(values.goStraight, text);
    if (field == "rhythm") return parseOneOf(values.rhythm, text, {"fixed", "match your speed"});
    if (field == "hold-percent") return parseInt(values.hold, text, 10, 90);
    if (field == "cps-ship") return parseInt(values.cpsShip, text, 2, 60);
    if (field == "cps-wave") return parseInt(values.cpsWave, text, 2, 60);
    if (field == "cps-ufo") return parseInt(values.cpsUfo, text, 2, 60);
    if (field == "cps-swing") return parseInt(values.cpsSwing, text, 2, 60);
    if (field == "target-cps") return parseInt(values.targetCps, text, 2, 60);
    if (field == "wave-control") return parseBool(values.waveControl, text);
    if (field == "wave-path") return parseOneOf(values.wavePath, text, {"straight", "up", "down"});
    if (field == "wave-angle") return parseInt(values.waveAngle, text, 5, 35);
    for (int i = 0; i < kProfileModeCount; ++i) {
        if (field == kProfileModeKeys[i]) return parseBool(values.modes[i], text);
    }
    return false;
}

inline int hexDigit(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline std::string escapeKey(std::string_view text) {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_') {
            out += static_cast<char>(c);
        }
        else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

inline std::string escapeText(std::string_view text) {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        if (c >= 0x20 && c <= 0x7E && c != '%') {
            out += static_cast<char>(c);
        }
        else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

inline std::string unescape(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '%' && i + 2 < text.size()) {
            int high = hexDigit(static_cast<unsigned char>(text[i + 1]));
            int low = hexDigit(static_cast<unsigned char>(text[i + 2]));
            if (high >= 0 && low >= 0) {
                out += static_cast<char>(high * 16 + low);
                i += 2;
                continue;
            }
        }
        out += text[i];
    }
    return out;
}

} // namespace detail

// A name can come from the game and may contain anything. Keep it to one printable line of
// valid UTF-8, so the saved text stays simple and a broken upload cannot fill the profile file
// with junk. Invalid or overlong UTF-8 sequences are dropped, and the 80-byte limit is applied
// only at a complete character boundary.
inline std::string cleanProfileName(std::string_view text) {
    constexpr std::size_t kMaxBytes = 80;
    std::string out;
    out.reserve(std::min(text.size(), kMaxBytes));

    auto trimSpaces = [&out] {
        while (!out.empty() && out.back() == ' ') out.pop_back();
    };

    std::size_t i = 0;
    while (i < text.size() && out.size() < kMaxBytes) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            ++i;
            if (c == '\n' || c == '\r' || c == '\t') out += ' ';
            else if (c >= 0x20 && c != 0x7F) out += static_cast<char>(c);
            continue;
        }

        auto byteAt = [&text](std::size_t at) -> unsigned char {
            return at < text.size() ? static_cast<unsigned char>(text[at]) : 0;
        };
        unsigned char c1 = byteAt(i + 1);
        unsigned char c2 = byteAt(i + 2);
        unsigned char c3 = byteAt(i + 3);
        std::size_t length = 0;

        if (c >= 0xC2 && c <= 0xDF) {
            if ((c1 & 0xC0) == 0x80) length = 2;
        }
        else if (c == 0xE0) {
            if (c1 >= 0xA0 && c1 <= 0xBF && (c2 & 0xC0) == 0x80) length = 3;
        }
        else if ((c >= 0xE1 && c <= 0xEC) || (c >= 0xEE && c <= 0xEF)) {
            if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80) length = 3;
        }
        else if (c == 0xED) {
            if (c1 >= 0x80 && c1 <= 0x9F && (c2 & 0xC0) == 0x80) length = 3;
        }
        else if (c == 0xF0) {
            if (c1 >= 0x90 && c1 <= 0xBF && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) length = 4;
        }
        else if (c >= 0xF1 && c <= 0xF3) {
            if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) length = 4;
        }
        else if (c == 0xF4) {
            if (c1 >= 0x80 && c1 <= 0x8F && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) length = 4;
        }

        if (length == 0) { // invalid, overlong, surrogate or truncated sequence: skip it
            ++i;
            continue;
        }
        if (out.size() + length > kMaxBytes) break; // do not cut a character in half
        out.append(text.data() + i, length);
        i += length;
    }

    trimSpaces();
    return out;
}

class ProfileStore {
public:
    static constexpr std::size_t kMaxProfiles = 128;
    static constexpr std::size_t kMaxLines = 20000;
    static constexpr std::size_t kMaxText = 1024 * 1024;

    ProfileStore() = default;

    ProfileValues& defaults() { return m_defaults; }
    ProfileValues const& defaults() const { return m_defaults; }
    bool hasDefaults() const { return m_hasDefaults; }
    void setDefaults(ProfileValues values) {
        m_defaults = sanitizeValues(std::move(values));
        m_hasDefaults = true;
    }

    LevelProfile const* find(std::string const& key) const {
        auto it = m_levels.find(key);
        return it == m_levels.end() ? nullptr : &it->second;
    }

    bool put(LevelProfile profile) {
        if (profile.key.empty() || profile.key.size() > 96) return false;
        if (!m_levels.contains(profile.key) && m_levels.size() >= kMaxProfiles) return false;
        profile.name = cleanProfileName(profile.name);
        profile.values = sanitizeValues(std::move(profile.values));
        std::string key = profile.key;
        m_levels.insert_or_assign(std::move(key), std::move(profile));
        return true;
    }

    bool remove(std::string const& key) { return m_levels.erase(key) > 0; }

    std::size_t clearLevels() {
        std::size_t count = m_levels.size();
        m_levels.clear();
        return count;
    }

    std::map<std::string, LevelProfile> const& levels() const { return m_levels; }

    std::size_t size() const { return m_levels.size(); }

    std::string serialize() const {
        std::string out;
        out.reserve(256 + m_levels.size() * 640);
        out += "version=1\n";
        appendVersion(out, "default", sanitizeValues(m_defaults));
        for (auto const& [key, profile] : m_levels) {
            std::string prefix = "level." + detail::escapeKey(key);
            out += prefix;
            out += ".name=";
            out += detail::escapeText(profile.name);
            out += '\n';
            appendVersion(out, prefix, sanitizeValues(profile.values));
        }
        return out;
    }

    static ProfileStore parse(std::string_view text, bool& ok) {
        ProfileStore store;
        ok = false;
        auto reject = [&ok] {
            ok = false;
            return ProfileStore{};
        };

        // The byte cap applies to the stored file, including any byte-order mark.
        if (text.empty() || text.size() > kMaxText) return reject();
        // Accept a UTF-8 byte-order mark at the start (some editors add one) without treating it
        // as part of the first key.
        if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
            text.remove_prefix(3);
        }
        if (text.empty()) return reject();
        if (text.back() != '\n') return reject(); // a saved file always ends with a newline

        struct Pending {
            LevelProfile profile;
            bool settings = false;
        };
        std::map<std::string, Pending> pending;
        bool sawVersion = false;
        bool sawDefaults = false;
        std::size_t at = 0;
        std::size_t lines = 0;

        while (at <= text.size()) {
            auto end = text.find('\n', at);
            if (end == std::string_view::npos) end = text.size();
            auto line = text.substr(at, end - at);
            if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
            at = end + 1;
            if (line.empty()) continue;
            if (++lines > kMaxLines) return reject();

            auto equal = line.find('=');
            if (equal == std::string_view::npos) return reject(); // not a key=value line
            auto key = line.substr(0, equal);
            auto value = line.substr(equal + 1);

            if (key == "version") {
                if (sawVersion || value != "1") return reject();
                sawVersion = true;
                continue;
            }
            if (key.starts_with("default.")) {
                if (detail::applyField(store.m_defaults, key.substr(8), value)) sawDefaults = true;
                continue;
            }
            if (!key.starts_with("level.")) continue; // unknown future section: ignore it

            auto rest = key.substr(6);
            auto dot = rest.rfind('.');
            if (dot == std::string_view::npos || dot == 0 || dot + 1 >= rest.size()) return reject();
            auto rawKey = detail::unescape(rest.substr(0, dot));
            auto field = rest.substr(dot + 1);
            if (rawKey.empty() || rawKey.size() > 96) return reject();

            // An unknown future field for a level that has no real profile yet must not count
            // against the 128-profile limit: otherwise a newer file with extra metadata could
            // make this version reject every profile. Known fields still go through the limit.
            if (!pending.contains(rawKey) && field != "name" && !detail::isKnownField(field)) continue;
            if (!pending.contains(rawKey) && pending.size() >= kMaxProfiles) return reject();

            auto& p = pending[rawKey];
            if (p.profile.key.empty()) p.profile.key = rawKey;
            if (field == "name") {
                p.profile.name = cleanProfileName(detail::unescape(value));
                continue;
            }
            if (detail::applyField(p.profile.values, field, value)) p.settings = true;
        }

        if (!sawVersion) return reject();

        store.m_hasDefaults = sawDefaults;
        for (auto& [key, p] : pending) {
            if (!p.settings) continue; // a name with no settings is not a profile
            if (p.profile.name.empty()) p.profile.name = key;
            store.m_levels.emplace(key, std::move(p.profile));
        }
        ok = true;
        return store;
    }

private:
    static void appendVersion(std::string& out, std::string_view prefix, ProfileValues const& values) {
        auto add = [&](char const* field, std::string_view value) {
            out += prefix;
            out += '.';
            out += field;
            out += '=';
            out += value;
            out += '\n';
        };
        add("enabled", values.enabled ? "1" : "0");
        add("trigger-cps", std::to_string(values.trigger));
        add("quick-start", values.quickStart ? "1" : "0");
        add("hand-back", values.handBack);
        add("go-straight", values.goStraight ? "1" : "0");
        add("rhythm", values.rhythm);
        add("hold-percent", std::to_string(values.hold));
        add("cps-ship", std::to_string(values.cpsShip));
        add("cps-wave", std::to_string(values.cpsWave));
        add("cps-ufo", std::to_string(values.cpsUfo));
        add("cps-swing", std::to_string(values.cpsSwing));
        add("target-cps", std::to_string(values.targetCps));
        add("wave-control", values.waveControl ? "1" : "0");
        add("wave-path", values.wavePath);
        add("wave-angle", std::to_string(values.waveAngle));
        for (int i = 0; i < kProfileModeCount; ++i) add(kProfileModeKeys[i], values.modes[i] ? "1" : "0");
    }

    ProfileValues m_defaults;
    bool m_hasDefaults = false;
    std::map<std::string, LevelProfile> m_levels;
};

} // namespace aa
