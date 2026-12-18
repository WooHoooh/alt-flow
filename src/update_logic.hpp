#pragma once

// The parts of the updater that need no game: reading versions and GitHub's answer, and the words on the progress screen.
// Kept apart so tests/update_test.cpp can check them.

#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <string_view>

namespace aa::update {

// "v2.0.1", "2.0.1" or "2.0.1-beta.1" -> 2, 0, 1. False if it doesn't look like a version.
inline bool parseVersion(std::string_view s, int (&out)[3]) {
    if (!s.empty() && (s[0] == 'v' || s[0] == 'V')) s.remove_prefix(1);
    size_t at = 0;
    for (int part = 0; part < 3; ++part) {
        if (at >= s.size() || s[at] < '0' || s[at] > '9') return false;
        long long n = 0;
        while (at < s.size() && s[at] >= '0' && s[at] <= '9') {
            n = n * 10 + (s[at] - '0');
            if (n > 1000000) return false;
            ++at;
        }
        out[part] = static_cast<int>(n);
        if (part < 2) {
            if (at >= s.size() || s[at] != '.') return false;
            ++at;
        }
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

// The release file for this game version. GD 2.2081 runs the Geode 5 build of the mod, which is a
// different package: its binary is for 2.2081 and will not load on 2.2091, or the other way round.
inline std::string assetName(std::string_view gameVersion) {
    if (gameVersion.starts_with("2.2081")) return "lumin.altflow-2.2081.geode";
    return "lumin.altflow.geode";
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

// The mandatory downgrade notice. It shows one button only (Downgrade), with no Dismiss button,
// and installs the last working release before the Spatial Glass update.
inline constexpr char const* kDowngradeMessage =
    "A recent update I did didn't go well, and please downgrade, so you could have a working Altflow.";
inline constexpr char const* kDowngradeTag = "v2.7.0";
inline constexpr char const* kDowngradeBaseUrl =
    "https://github.com/WooHoooh/alt-flow/releases/download/";

// The v2.7.0 package for this game version; a 2.2081 game must get the 2.2081 package.
inline std::string downgradeUrl(std::string_view gameVersion) {
    return std::string(kDowngradeBaseUrl) + kDowngradeTag + "/" + assetName(gameVersion);
}

inline std::string downgradeRestartText(int seconds) {
    return "Downgrade complete! Restarting in " + std::to_string(seconds) + (seconds == 1 ? " second..." : " seconds...");
}

inline std::string megabytes(double bytes) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f", bytes / 1048576.0);
    return buf;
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
    return "Update complete! Restarting in " + std::to_string(seconds) + (seconds == 1 ? " second..." : " seconds...");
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
