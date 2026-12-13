#pragma once

// The parts of the updater that need no game: reading versions and GitHub's answer, and the words on the progress screen.
// Kept apart so tests/update_test.cpp can check them.

#include <cstdio>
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

} // namespace aa::update
