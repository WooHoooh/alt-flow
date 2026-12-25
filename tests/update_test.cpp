// Checks for the game-independent half of the updater (src/update_logic.hpp).
//
//     c++ -std=c++20 tests/update_test.cpp && ./a.out     # prints: update_test: ok

#include "../src/update_logic.hpp"

#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("update_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

// The shape of GitHub's /releases/latest answer, including the 2.2081 package first.
constexpr char const* kRelease = R"JSON({
  "url": "https://api.github.com/repos/WooHoooh/alt-flow/releases/1",
  "tag_name": "v2.0.2",
  "name": "Alt Flow v2.0.2",
  "assets": [
    {
      "name": "lumin.altflow-2.2081.geode",
      "browser_download_url": "https://github.com/WooHoooh/alt-flow/releases/download/v2.0.2/lumin.altflow-2.2081.geode"
    },
    {
      "name": "lumin.altflow.geode",
      "browser_download_url": "https://github.com/WooHoooh/alt-flow/releases/download/v2.0.2/lumin.altflow.geode"
    }
  ]
})JSON";

void testVersions() {
    check(aa::update::newer("v2.0.2", "v2.0.1"), "a newer release is newer");
    check(!aa::update::newer("v2.0.1", "v2.0.1"), "the same version is not newer");
    check(aa::update::newer("2.0.10", "2.0.9"), "numbers compare as numbers, not text");
    check(aa::update::newer("v2.0.1", "v2.0.0"), "going forward is newer");
    check(!aa::update::newer("v2.0.0", "v2.0.1"), "an older release is not newer");
    check(aa::update::newer("v2.1.0-beta.1", "v2.0.9"), "a beta tag still compares its numbers");
    check(!aa::update::newer("not a version", "v2.0.1"), "nonsense never nags");
    check(!aa::update::newer("v2.0.2", ""), "an unreadable installed version never nags");
    check(aa::update::newer("v2.8.8", "v2.7.0"), "an old release is outdated");
    check(aa::update::newer("v2.8.8", "v2.7"), "a two-part old version is outdated");
    check(aa::update::newer("v2.8.8", "v1"), "a one-part old version is outdated");
    check(aa::update::plain("v2.0.2") == "2.0.2", "the v is dropped for showing");
}

void testReleaseAnswer() {
    check(aa::update::field(kRelease, "tag_name") == "v2.0.2", "the tag is read from GitHub's answer");
    check(aa::update::field(kRelease, "missing").empty(), "a missing field is empty");

    auto old = aa::update::assetUrl(kRelease, "lumin.altflow-2.2081.geode");
    check(old == "https://github.com/WooHoooh/alt-flow/releases/download/v2.0.2/lumin.altflow-2.2081.geode",
          "the 2.2081 package is found");
    auto current = aa::update::assetUrl(kRelease, "lumin.altflow.geode");
    check(current == "https://github.com/WooHoooh/alt-flow/releases/download/v2.0.2/lumin.altflow.geode",
          "the 2.2091 package is found and does not match the 2.2081 name");
    check(aa::update::assetUrl(kRelease, "other.geode").empty(), "a missing package has no link");
}

void testAssetChoice() {
    // the 2.2091 mod must not install the 2.2081 binary, or the other way round
    check(aa::update::assetName("2.2081") == "lumin.altflow-2.2081.geode", "2.2081 gets its own package");
    check(aa::update::assetName("2.2091") == "lumin.altflow.geode", "2.2091 gets the current package");
    check(aa::update::assetName("") == "lumin.altflow.geode", "an unknown version gets the current package");
}

void testReleaseNotes() {
    constexpr char const* withBody = R"JSON({
      "tag_name": "v2.10.0",
      "body": "**Alt Flow v2.10.0**\n\n- **Saved levels page.** See and delete saved levels.\n- **Update offer.** Shows what's new.\n\n**packages**\n- `lumin.altflow.geode` - GD 2.2091"
    })JSON";
    auto decoded = aa::update::stringField(withBody, "body");
    check(decoded.find("\n\n- **Saved levels page.**") != std::string::npos, "the release body is decoded from JSON");
    auto notes = aa::update::releaseNotes(decoded);
    check(notes == "- Saved levels page. See and delete saved levels.\n- Update offer. Shows what's new.",
          "release notes are cleaned and stop before the package list");
    auto offer = aa::update::offerText("v2.9.0", "v2.10.0", notes);
    check(offer == "v2.9.0 installed. Latest is v2.10.0.\n\nWhat's new:\n" + notes,
          "the update offer shows the version numbers and the notes");
    check(aa::update::offerText("v2.9.0", "v2.10.0", "") == "v2.9.0 installed. Latest is v2.10.0.",
          "an update offer without notes still shows the versions");
    check(aa::update::releaseNotes("**Alt Flow v2**\n\n**packages**\n- x").empty(),
          "a release with no notes gives no notes");

    auto escaped = aa::update::stringField(R"({"body": "Line\n\"quoted\" \\ \u00e9 \uD83D\uDE00"})", "body");
    check(escaped == "Line\n\"quoted\" \\ \xC3\xA9 \xF0\x9F\x98\x80",
          "JSON escapes and unicode are decoded");
    check(aa::update::releaseNotes("- **Bold** and `code` and [link](https://example.com)  spaces") ==
              "- Bold and code and link spaces",
          "markdown marks are removed and spaces collapse");
    auto cut = aa::update::releaseNotes("- " + std::string(700, 'a'), 60);
    check(cut.size() <= 60 && cut.ends_with("..."), "long notes are cut cleanly with three dots");
}

void testFeedFallback() {
    constexpr char const* feed = R"XML(<?xml version="1.0" encoding="UTF-8"?>
<feed xmlns="http://www.w3.org/2005/Atom">
  <entry>
    <id>tag:github.com,2008:Repository/1/v2.11.1</id>
    <link rel="alternate" type="text/html" href="https://github.com/WooHoooh/alt-flow/releases/tag/v2.11.1"/>
    <title>Alt Flow v2.11.1</title>
  </entry>
  <entry>
    <link rel="alternate" type="text/html" href="https://github.com/WooHoooh/alt-flow/releases/tag/v2.11.0"/>
  </entry>
</feed>
)XML";
    check(aa::update::atomTag(feed) == "v2.11.1", "the release feed gives the newest tag first");
    check(aa::update::atomTag("<feed></feed>").empty(), "an empty feed gives no tag");
    check(aa::update::atomTag("<entry><link href=\"https://example.com/no-tag\"/></entry>").empty(),
          "a feed entry without a release link gives no tag");
    auto url = aa::update::releaseDownloadUrl("v2.11.1", "lumin.altflow-2.2081.geode");
    check(url == "https://github.com/WooHoooh/alt-flow/releases/download/v2.11.1/lumin.altflow-2.2081.geode",
          "the feed fallback builds the package download link");
    check(aa::update::releaseDownloadUrl("", "lumin.altflow.geode").empty(), "no tag gives no download link");
}

void testWrapText() {
    check(aa::update::wrapText("short line", 20) == "short line", "short text stays on one line");
    auto wrapped = aa::update::wrapText("one two three four five six seven eight nine ten", 20);
    check(wrapped == "one two three four\nfive six seven eight\nnine ten", "long text wraps on spaces");
    bool fits = !wrapped.empty();
    std::size_t at = 0;
    while (at <= wrapped.size()) {
        auto end = wrapped.find('\n', at);
        if (end == std::string::npos) end = wrapped.size();
        if (end - at > 20) fits = false;
        if (end == wrapped.size()) break;
        at = end + 1;
    }
    check(fits, "no wrapped line is longer than the limit");
    check(aa::update::wrapText("head\n\nbody", 20) == "head\n\nbody", "existing blank lines are kept");
    check(aa::update::wrapText(std::string(25, 'x'), 10) == "xxxxxxxxxx\nxxxxxxxxxx\nxxxxx", "a word longer than a line is split");
    check(aa::update::wrapText("- " + std::string(60, 'a') + " tail", 60).find('\n') != std::string::npos,
          "a wrapped bullet keeps every line short");
}

void testWords() {
    check(aa::update::progressText(1.0 * 1048576, 2.0 * 1048576, 1048576) ==
              "Downloading: 50% (1.0 MB / 2.0 MB) @ 1.0 MB/s",
          "the progress line reads well");
    check(aa::update::progressText(1048576, 0, 0) == "Downloading: 1.0 MB @ 0.0 MB/s",
          "an unknown total still shows the size");
    check(aa::update::restartText(1) == "Update complete. Restarting in 1 second...", "one second is singular");
    check(aa::update::restartText(3) == "Update complete. Restarting in 3 seconds...", "three seconds is plural");
    check(aa::update::updateSizeText(0, 0).empty(), "no size line before the first bytes arrive");
    check(aa::update::updateSizeText(1048576, 0) == "1.0 MB", "an unknown total shows the bytes so far");
    check(aa::update::updateSizeText(1048576, 3145728) == "1.0 / 3.0 MB", "a known total shows both sizes");
}

void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
}

void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFF));
}

std::uint32_t crc32(std::string const& text) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char c : text) {
        crc ^= c;
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

// Build a small stored-entry ZIP archive. It is only a test fixture, but its headers use the
// same layout as a real .geode package.
std::vector<std::uint8_t> makeZip(std::initializer_list<std::pair<std::string, std::string>> files) {
    struct Entry {
        std::string name;
        std::string data;
        std::uint32_t crc = 0;
        std::uint32_t offset = 0;
    };
    std::vector<Entry> entries;
    std::vector<std::uint8_t> out;
    for (auto const& [name, data] : files) {
        Entry entry{name, data, crc32(data), static_cast<std::uint32_t>(out.size())};
        put32(out, 0x04034b50u);
        put16(out, 20);
        put16(out, 0);
        put16(out, 0);
        put16(out, 0);
        put16(out, 0);
        put32(out, entry.crc);
        put32(out, static_cast<std::uint32_t>(entry.data.size()));
        put32(out, static_cast<std::uint32_t>(entry.data.size()));
        put16(out, static_cast<std::uint16_t>(entry.name.size()));
        put16(out, 0);
        out.insert(out.end(), entry.name.begin(), entry.name.end());
        out.insert(out.end(), entry.data.begin(), entry.data.end());
        entries.push_back(std::move(entry));
    }

    std::uint32_t centralOffset = static_cast<std::uint32_t>(out.size());
    for (auto const& entry : entries) {
        put32(out, 0x02014b50u);
        put16(out, 20);
        put16(out, 20);
        put16(out, 0);
        put16(out, 0);
        put16(out, 0);
        put16(out, 0);
        put32(out, entry.crc);
        put32(out, static_cast<std::uint32_t>(entry.data.size()));
        put32(out, static_cast<std::uint32_t>(entry.data.size()));
        put16(out, static_cast<std::uint16_t>(entry.name.size()));
        put16(out, 0);
        put16(out, 0);
        put16(out, 0);
        put16(out, 0);
        put32(out, 0);
        put32(out, entry.offset);
        out.insert(out.end(), entry.name.begin(), entry.name.end());
    }
    std::uint32_t centralSize = static_cast<std::uint32_t>(out.size()) - centralOffset;
    put32(out, 0x06054b50u);
    put16(out, 0);
    put16(out, 0);
    put16(out, static_cast<std::uint16_t>(entries.size()));
    put16(out, static_cast<std::uint16_t>(entries.size()));
    put32(out, centralSize);
    put32(out, centralOffset);
    put16(out, 0);
    return out;
}

void testPackageValidation() {
    auto good = makeZip({{"about.md", "Alt Flow"}, {"mod.json", "{\"id\":\"lumin.altflow\"}"}});
    check(aa::update::isModPackage(good), "a complete ZIP package with mod.json is accepted");

    auto noManifest = makeZip({{"about.md", "Alt Flow"}});
    check(!aa::update::isModPackage(noManifest), "a ZIP without mod.json is rejected");
    auto duplicateManifest = makeZip({{"mod.json", "{}"}, {"mod.json", "{}"}});
    check(!aa::update::isModPackage(duplicateManifest), "a ZIP with two mod.json entries is rejected");

    std::vector<std::uint8_t> empty;
    check(!aa::update::isModPackage(empty), "an empty download is rejected");
    std::vector<std::uint8_t> prefix(2000, 'P');
    prefix[0] = 'P';
    prefix[1] = 'K';
    prefix[2] = 3;
    prefix[3] = 4;
    check(!aa::update::isModPackage(prefix), "a PK header with junk after it is rejected");

    auto truncated = good;
    truncated.resize(truncated.size() - 1);
    check(!aa::update::isModPackage(truncated), "a truncated ZIP is rejected");
    auto trailing = good;
    trailing.push_back(0);
    check(!aa::update::isModPackage(trailing), "bytes after the end record are rejected");
    auto brokenLocal = good;
    brokenLocal[0] = 'X';
    check(!aa::update::isModPackage(brokenLocal), "a broken local header is rejected");
    auto brokenCentral = good;
    brokenCentral[good.size() - 22 - 46] = 'X';
    check(!aa::update::isModPackage(brokenCentral), "a broken central directory header is rejected");
}

} // namespace

int main() {
    testVersions();
    testReleaseAnswer();
    testAssetChoice();
    testReleaseNotes();
    testFeedFallback();
    testWrapText();
    testWords();
    testPackageValidation();
    if (g_failed) {
        std::printf("update_test: %d failed\n", g_failed);
        return 1;
    }
    std::printf("update_test: ok\n");
    return 0;
}
