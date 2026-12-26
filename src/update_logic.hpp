#pragma once

// The parts of the updater that need no game: reading versions and GitHub's answer, and the words on the progress screen.
// Kept apart so tests/update_test.cpp can check them.

#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <string_view>

namespace aa::update {

// "v2.0.1", "2.0.1", "v2.0", "v1" or "2.0.1-beta.1" -> 2, 0, 1. Missing parts are zero.
// False if it doesn't look like a version.
inline bool parseVersion(std::string_view s, int (&out)[3]) {
    out[0] = out[1] = out[2] = 0;
    while (!s.empty() && (s[0] == ' ' || s[0] == '\t')) s.remove_prefix(1);
    if (!s.empty() && (s[0] == 'v' || s[0] == 'V')) s.remove_prefix(1);
    if (s.empty() || s[0] < '0' || s[0] > '9') return false;
    size_t at = 0;
    for (int part = 0; part < 3; ++part) {
        long long n = 0;
        while (at < s.size() && s[at] >= '0' && s[at] <= '9') {
            n = n * 10 + (s[at] - '0');
            if (n > 1000000) return false;
            ++at;
        }
        out[part] = static_cast<int>(n);
        if (part == 2 || at >= s.size()) return true; // a shorter version like v1 or v2.0 is fine
        if (s[at] != '.') return true;                // a suffix after the number, like v2.0-beta
        ++at;
        if (at >= s.size()) return true;              // a trailing dot adds nothing
    }
    return true;
}

// Is `latest` a newer release than `current`? False if either can't be read, so a surprise never nags you.
inline bool newer(std::string_view latest, std::string_view current) {
    int a[3], b[3];
    if (!parseVersion(latest, a) || !parseVersion(current, b)) return false;
    for (int i = 0; i < 3; ++i) {
        if (a[i] != b[i]) return a[i] > b[i];
    }
    return false;
}

// "2.0.1" from "v2.0.1" for showing to people
inline std::string plain(std::string_view version) {
    if (!version.empty() && (version[0] == 'v' || version[0] == 'V')) version.remove_prefix(1);
    return std::string(version);
}

namespace detail {

inline int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline void appendUtf8(std::string& out, unsigned cp) {
    if (cp <= 0x7Fu) out += static_cast<char>(cp);
    else if (cp <= 0x7FFu) {
        out += static_cast<char>(0xC0u | (cp >> 6));
        out += static_cast<char>(0x80u | (cp & 0x3Fu));
    }
    else if (cp <= 0xFFFFu) {
        out += static_cast<char>(0xE0u | (cp >> 12));
        out += static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu));
        out += static_cast<char>(0x80u | (cp & 0x3Fu));
    }
    else if (cp <= 0x10FFFFu) {
        out += static_cast<char>(0xF0u | (cp >> 18));
        out += static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu));
        out += static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu));
        out += static_cast<char>(0x80u | (cp & 0x3Fu));
    }
    else out += '?';
}

} // namespace detail

// The text value of "key": "value" in a JSON document, starting the search at `from`. Empty if absent.
// (GitHub's release JSON is plain enough that this is all that's needed, and it doesn't depend on a JSON library.)
inline std::string field(std::string_view json, std::string_view key, size_t from = 0, size_t* after = nullptr) {
    std::string needle = "\"" + std::string(key) + "\"";
    size_t at = json.find(needle, from);
    while (at != std::string_view::npos) {
        size_t i = at + needle.size();
        while (i < json.size() && (json[i] == ' ' || json[i] == '\n' || json[i] == '\r' || json[i] == '\t')) ++i;
        if (i < json.size() && json[i] == ':') {
            ++i;
            while (i < json.size() && (json[i] == ' ' || json[i] == '\n' || json[i] == '\r' || json[i] == '\t')) ++i;
            if (i < json.size() && json[i] == '"') {
                size_t end = json.find('"', i + 1);
                if (end == std::string_view::npos) return "";
                if (after) *after = end + 1;
                return std::string(json.substr(i + 1, end - i - 1));
            }
        }
        at = json.find(needle, at + needle.size());
    }
    return "";
}

// The decoded text value of "key": "value" in a JSON document. JSON escapes (newlines, quotes,
// backslashes, \uXXXX and surrogate pairs) are decoded. Empty if the field is missing or broken.
inline std::string stringField(std::string_view json, std::string_view key, size_t from = 0) {
    std::string needle = "\"" + std::string(key) + "\"";
    size_t at = json.find(needle, from);
    while (at != std::string_view::npos) {
        size_t i = at + needle.size();
        while (i < json.size() && (json[i] == ' ' || json[i] == '\n' || json[i] == '\r' || json[i] == '\t')) ++i;
        if (i < json.size() && json[i] == ':') {
            ++i;
            while (i < json.size() && (json[i] == ' ' || json[i] == '\n' || json[i] == '\r' || json[i] == '\t')) ++i;
            if (i < json.size() && json[i] == '"') {
                ++i;
                std::string out;
                while (i < json.size()) {
                    char c = json[i++];
                    if (c == '"') return out;
                    if (c != '\\') {
                        out += c;
                        continue;
                    }
                    if (i >= json.size()) return "";
                    char esc = json[i++];
                    if (esc == '"' || esc == '\\' || esc == '/') out += esc;
                    else if (esc == 'b') out += '\b';
                    else if (esc == 'f') out += '\f';
                    else if (esc == 'n') out += '\n';
                    else if (esc == 'r') out += '\r';
                    else if (esc == 't') out += '\t';
                    else if (esc == 'u') {
                        auto readHex4 = [&](size_t pos, unsigned& value) {
                            if (pos + 4 > json.size()) return false;
                            value = 0;
                            for (int k = 0; k < 4; ++k) {
                                int h = detail::hexValue(json[pos + static_cast<size_t>(k)]);
                                if (h < 0) return false;
                                value = value * 16u + static_cast<unsigned>(h);
                            }
                            return true;
                        };
                        unsigned cp = 0;
                        if (!readHex4(i, cp)) return out;
                        i += 4;
                        if (cp >= 0xD800u && cp <= 0xDBFFu && i + 6 <= json.size() && json[i] == '\\' && json[i + 1] == 'u') {
                            unsigned low = 0;
                            if (readHex4(i + 2, low) && low >= 0xDC00u && low <= 0xDFFFu) {
                                cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
                                i += 6;
                            }
                            else cp = 0xFFFDu;
                        }
                        else if (cp >= 0xD800u && cp <= 0xDFFFu) cp = 0xFFFDu;
                        detail::appendUtf8(out, cp);
                    }
                }
                return ""; // a string that never closes is not usable
            }
        }
        at = json.find(needle, at + needle.size());
    }
    return "";
}

// The short release notes from GitHub's Markdown release body: the changelog lines before the
// packages and install lists, with Markdown marks removed. Empty if the release has no notes.
inline std::string releaseNotes(std::string_view body, std::size_t maxChars = 4000) {
    auto asciiLower = [](std::string_view text) {
        std::string out;
        out.reserve(text.size());
        for (char c : text) out += (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        return out;
    };
    auto cleanLine = [&](std::string_view raw) {
        bool bullet = raw.size() >= 2 && (raw[0] == '-' || raw[0] == '*' || raw[0] == '+') && raw[1] == ' ';
        if (bullet) raw.remove_prefix(2);
        while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t' || raw.front() == '#')) raw.remove_prefix(1);
        std::string linked;
        for (std::size_t i = 0; i < raw.size();) {
            if (raw[i] == '[') {
                auto close = raw.find(']', i + 1);
                if (close != std::string_view::npos && close + 1 < raw.size() && raw[close + 1] == '(') {
                    auto paren = raw.find(')', close + 2);
                    if (paren != std::string_view::npos) {
                        linked.append(raw.substr(i + 1, close - i - 1));
                        i = paren + 1;
                        continue;
                    }
                }
            }
            linked += raw[i++];
        }
        std::string text;
        for (std::size_t i = 0; i < linked.size();) {
            if (i + 1 < linked.size() && ((linked[i] == '*' && linked[i + 1] == '*') || (linked[i] == '_' && linked[i + 1] == '_'))) {
                i += 2;
                continue;
            }
            if (linked[i] == '`') {
                ++i;
                continue;
            }
            text += linked[i++];
        }
        std::string out;
        bool space = false;
        for (char c : text) {
            if (c == ' ' || c == '\t') {
                if (!out.empty()) space = true;
            }
            else {
                if (space) out += ' ';
                space = false;
                out += c;
            }
        }
        if (bullet && !out.empty()) return "- " + out;
        return out;
    };

    std::string out;
    bool haveNotes = false;
    std::size_t at = 0;
    while (at <= body.size() && out.size() <= maxChars) {
        auto end = body.find('\n', at);
        if (end == std::string_view::npos) end = body.size();
        std::string_view raw = body.substr(at, end - at);
        at = end + 1;
        while (!raw.empty() && (raw.back() == '\r' || raw.back() == ' ' || raw.back() == '\t')) raw.remove_suffix(1);
        while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t')) raw.remove_prefix(1);
        if (raw.empty()) continue;
        std::string lower = asciiLower(raw);
        if (lower == "**packages**" || lower == "**install**" || lower == "packages" || lower == "install") break;
        bool bullet = raw.size() >= 2 && (raw[0] == '-' || raw[0] == '*' || raw[0] == '+') && raw[1] == ' ';
        if (!haveNotes && !bullet) {
            if (raw[0] == '#' || (raw.size() >= 4 && raw.starts_with("**") && raw.ends_with("**"))) continue;
        }
        std::string line = cleanLine(raw);
        if (line.empty()) continue;
        if (!out.empty()) out += '\n';
        out += line;
        haveNotes = true;
    }
    if (out.empty()) return "";
    if (out.size() > maxChars) {
        constexpr std::string_view dots = "...";
        if (maxChars <= dots.size()) return std::string(dots.substr(0, maxChars));
        std::size_t cut = maxChars - dots.size();
        while (cut > 0 && cut < out.size() && (static_cast<unsigned char>(out[cut]) & 0xC0u) == 0x80u) --cut;
        auto soft = out.rfind('\n', cut);
        if (soft == std::string::npos || soft < cut / 2) soft = out.rfind(' ', cut);
        if (soft != std::string::npos && soft >= cut / 2) cut = soft;
        while (cut > 0 && (out[cut - 1] == ' ' || out[cut - 1] == '\n')) --cut;
        out.resize(cut);
        out += dots;
    }
    return out;
}

// Wrap text at a fixed number of characters per line so Geometry Dash's alert text cannot run
// past the sides of the box. Existing newlines are kept and long words are split.
inline std::string wrapText(std::string_view text, std::size_t maxColumns) {
    if (maxColumns == 0) return std::string(text);
    std::string out;
    auto appendLine = [&](std::string_view line) {
        if (!out.empty()) out += '\n';
        out += line;
    };
    std::size_t at = 0;
    while (at <= text.size()) {
        auto end = text.find('\n', at);
        if (end == std::string_view::npos) end = text.size();
        auto line = text.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == ' ' || line.back() == '\r')) line.remove_suffix(1);
        if (line.size() <= maxColumns) {
            appendLine(line);
            continue;
        }
        std::string current;
        std::size_t i = 0;
        while (i < line.size()) {
            while (i < line.size() && line[i] == ' ') ++i;
            if (i >= line.size()) break;
            auto wordEnd = i;
            while (wordEnd < line.size() && line[wordEnd] != ' ') ++wordEnd;
            auto word = line.substr(i, wordEnd - i);
            i = wordEnd;
            while (word.size() > maxColumns) {
                if (!current.empty()) {
                    appendLine(current);
                    current.clear();
                }
                appendLine(word.substr(0, maxColumns));
                word.remove_prefix(maxColumns);
            }
            if (word.empty()) continue;
            if (!current.empty() && current.size() + 1 + word.size() > maxColumns) {
                appendLine(current);
                current.clear();
            }
            if (!current.empty()) current += ' ';
            current += word;
        }
        if (!current.empty()) appendLine(current);
        else if (line.empty()) appendLine("");
    }
    return out;
}

// The update offer: version numbers, plus the release notes when the release has them.
inline std::string offerText(std::string_view installed, std::string_view latest, std::string_view notes) {
    std::string out = "v" + plain(installed) + " installed. Latest is v" + plain(latest) + ".";
    if (!notes.empty()) {
        out += "\n\nWhat's new:\n";
        out += notes;
    }
    return out;
}

// The release file for this game version. GD 2.2081 runs the Geode 5 build of the mod, which is a
// different package: its binary is for 2.2081 and will not load on 2.2091, or the other way round.
inline std::string assetName(std::string_view gameVersion) {
    if (gameVersion.starts_with("2.2081")) return "lumin.altflow-2.2081.geode";
    return "lumin.altflow.geode";
}

// The tag of the newest release in GitHub's releases.atom feed (the first entry). Empty if the feed
// has no release link. This feed has no API rate limit, so it is the updater's fallback.
inline std::string atomTag(std::string_view xml) {
    auto entry = xml.find("<entry");
    if (entry == std::string_view::npos) return "";
    auto endEntry = xml.find("</entry>", entry);
    auto text = xml.substr(entry, endEntry == std::string_view::npos ? std::string_view::npos : endEntry - entry);
    size_t at = 0;
    while (true) {
        auto link = text.find("<link", at);
        if (link == std::string_view::npos) break;
        auto close = text.find('>', link);
        auto end = close == std::string_view::npos ? text.size() : close;
        auto tag = text.substr(link, end - link);
        auto href = tag.find("href=\"");
        if (href != std::string_view::npos) {
            auto start = href + 6;
            auto quote = tag.find('"', start);
            if (quote != std::string_view::npos) {
                auto url = tag.substr(start, quote - start);
                auto marker = url.find("/releases/tag/");
                if (marker != std::string_view::npos) {
                    auto value = url.substr(marker + 14);
                    if (!value.empty()) return std::string(value);
                }
            }
        }
        at = end + 1;
    }
    return "";
}

// The release download link for a tag and package name, used when the release feed is the source
// (the feed does not list assets, and every Alt Flow release carries both packages).
inline std::string releaseDownloadUrl(std::string_view tag, std::string_view fileName) {
    if (tag.empty() || fileName.empty()) return "";
    return "https://github.com/WooHoooh/alt-flow/releases/download/" + std::string(tag) + "/" + std::string(fileName);
}

// The download link of the release file called `fileName`; empty if the release doesn't have it.
inline std::string assetUrl(std::string_view json, std::string_view fileName) {
    size_t from = 0;
    while (true) {
        size_t after = 0;
        std::string url = field(json, "browser_download_url", from, &after);
        if (url.empty()) return "";
        if (url.size() >= fileName.size() && url.compare(url.size() - fileName.size(), fileName.size(), fileName) == 0) return url;
        from = after;
    }
}

inline std::string megabytes(double bytes) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f", bytes / 1048576.0);
    return buf;
}

// The size line on the progress card: "1.0 / 3.1 MB", or "1.0 MB" while the total is unknown.
// Empty until the first bytes arrive.
inline std::string updateSizeText(double done, double total) {
    if (total > 0.0) return megabytes(done) + " / " + megabytes(total) + " MB";
    if (done > 0.0) return megabytes(done) + " MB";
    return "";
}

// "Downloading: 45% (1.0 MB / 2.3 MB) @ 0.7 MB/s"
inline std::string progressText(double done, double total, double bytesPerSecond) {
    std::string out = "Downloading: ";
    if (total > 0) {
        char pct[16];
        std::snprintf(pct, sizeof pct, "%.0f%%", 100.0 * (done < total ? done : total) / total);
        out += std::string(pct) + " (" + megabytes(done) + " MB / " + megabytes(total) + " MB)";
    }
    else {
        out += megabytes(done) + " MB";
    }
    out += " @ " + megabytes(bytesPerSecond) + " MB/s";
    return out;
}

inline std::string restartText(int seconds) {
    return "Update complete. Restarting in " + std::to_string(seconds) + (seconds == 1 ? " second..." : " seconds...");
}

namespace detail {

inline std::uint16_t zipLe16(std::span<const std::uint8_t> bytes, std::size_t at) {
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(bytes[at]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[at + 1]) << 8));
}

inline std::uint32_t zipLe32(std::span<const std::uint8_t> bytes, std::size_t at) {
    return static_cast<std::uint32_t>(bytes[at]) |
           (static_cast<std::uint32_t>(bytes[at + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[at + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[at + 3]) << 24);
}

inline bool zipNameIs(std::span<const std::uint8_t> bytes, std::size_t at, std::size_t length, std::string_view name) {
    if (length != name.size() || at > bytes.size() || length > bytes.size() - at) return false;
    for (std::size_t i = 0; i < length; ++i) {
        if (bytes[at + i] != static_cast<std::uint8_t>(name[i])) return false;
    }
    return true;
}

inline bool zipNamesEqual(std::span<const std::uint8_t> bytes, std::size_t a, std::size_t b, std::size_t length) {
    if (a > bytes.size() || length > bytes.size() - a || b > bytes.size() || length > bytes.size() - b) return false;
    for (std::size_t i = 0; i < length; ++i) {
        if (bytes[a + i] != bytes[b + i]) return false;
    }
    return true;
}

} // namespace detail

// A downloaded .geode must be a complete ZIP archive with one non-empty mod.json at its root.
// This checks the end record, the central directory and every local header, so a truncated
// download, an HTML error page, a plain PK header or a misleading ZIP layout is rejected. The
// updater also opens it with Geode's unzip reader and extracts mod.json before installing it.
inline bool isModPackage(std::span<const std::uint8_t> bytes) {
    constexpr std::uint32_t kLocalSig = 0x04034b50u;
    constexpr std::uint32_t kCentralSig = 0x02014b50u;
    constexpr std::uint32_t kEndSig = 0x06054b50u;
    if (bytes.size() < 22 || detail::zipLe32(bytes, 0) != kLocalSig) return false;

    std::size_t last = bytes.size() - 22;
    std::size_t searchFrom = bytes.size() > 22 + 0xFFFFu ? bytes.size() - (22 + 0xFFFFu) : 0;
    std::size_t eocd = bytes.size();
    for (std::size_t i = last + 1; i-- > searchFrom;) {
        if (detail::zipLe32(bytes, i) == kEndSig && i + 22 + detail::zipLe16(bytes, i + 20) == bytes.size()) {
            eocd = i;
            break;
        }
    }
    if (eocd == bytes.size()) return false;

    std::size_t disk = detail::zipLe16(bytes, eocd + 4);
    std::size_t centralDisk = detail::zipLe16(bytes, eocd + 6);
    std::size_t entriesOnDisk = detail::zipLe16(bytes, eocd + 8);
    std::size_t entries = detail::zipLe16(bytes, eocd + 10);
    std::size_t centralSize = detail::zipLe32(bytes, eocd + 12);
    std::size_t centralOffset = detail::zipLe32(bytes, eocd + 16);
    if (disk != 0 || centralDisk != 0 || entriesOnDisk != entries || entries == 0) return false;
    if (entries == 0xFFFFu || centralOffset == 0xFFFFFFFFu || centralSize == 0xFFFFFFFFu) return false; // ZIP64
    if (centralOffset > eocd || centralSize > eocd - centralOffset) return false;

    std::size_t centralEnd = centralOffset + centralSize;
    std::size_t at = centralOffset;
    int manifests = 0;
    for (std::size_t index = 0; index < entries; ++index) {
        if (at > centralEnd || centralEnd - at < 46) return false;
        if (detail::zipLe32(bytes, at) != kCentralSig) return false;
        std::size_t flags = detail::zipLe16(bytes, at + 8);
        std::size_t method = detail::zipLe16(bytes, at + 10);
        std::size_t compressed = detail::zipLe32(bytes, at + 20);
        std::size_t uncompressed = detail::zipLe32(bytes, at + 24);
        std::size_t nameLength = detail::zipLe16(bytes, at + 28);
        std::size_t extraLength = detail::zipLe16(bytes, at + 30);
        std::size_t commentLength = detail::zipLe16(bytes, at + 32);
        std::size_t diskStart = detail::zipLe16(bytes, at + 34);
        std::size_t localOffset = detail::zipLe32(bytes, at + 42);
        if ((flags & 0x41u) != 0) return false; // encrypted
        if (method != 0 && method != 8) return false; // only stored or deflated entries
        if (method == 0 && compressed != uncompressed) return false;
        if (diskStart != 0 || localOffset == 0xFFFFFFFFu || compressed == 0xFFFFFFFFu || uncompressed == 0xFFFFFFFFu) return false;
        if (nameLength == 0) return false;
        std::size_t recordLength = 46 + nameLength + extraLength + commentLength;
        if (recordLength > centralEnd - at) return false;
        std::size_t nameAt = at + 46;

        if (detail::zipNameIs(bytes, nameAt, nameLength, "mod.json")) {
            if (compressed == 0 || uncompressed == 0) return false;
            if (++manifests > 1) return false;
        }

        if (localOffset >= centralOffset || centralOffset - localOffset < 30) return false;
        if (detail::zipLe32(bytes, localOffset) != kLocalSig) return false;
        std::size_t localFlags = detail::zipLe16(bytes, localOffset + 6);
        std::size_t localMethod = detail::zipLe16(bytes, localOffset + 8);
        std::size_t localNameLength = detail::zipLe16(bytes, localOffset + 26);
        std::size_t localExtraLength = detail::zipLe16(bytes, localOffset + 28);
        if ((localFlags & 0x41u) != 0) return false;
        if (localMethod != method || localNameLength != nameLength) return false;
        if (!detail::zipNamesEqual(bytes, localOffset + 30, nameAt, nameLength)) return false;
        std::size_t localData = localOffset + 30 + localNameLength + localExtraLength;
        if (localData > centralOffset || compressed > centralOffset - localData) return false;
        at += recordLength;
    }
    return at == centralEnd && manifests == 1;
}

} // namespace aa::update
