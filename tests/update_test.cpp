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

void testDowngrade() {
    check(aa::update::downgradeUrl("2.2091") ==
              "https://github.com/WooHoooh/alt-flow/releases/download/v2.7.0/lumin.altflow.geode",
          "a 2.2091 game downgrades to the v2.7.0 package");
    check(aa::update::downgradeUrl("2.2081") ==
              "https://github.com/WooHoooh/alt-flow/releases/download/v2.7.0/lumin.altflow-2.2081.geode",
          "a 2.2081 game downgrades to the v2.7.0 package");
    check(aa::update::downgradeUrl("") ==
              "https://github.com/WooHoooh/alt-flow/releases/download/v2.7.0/lumin.altflow.geode",
          "an unknown game version downgrades to the current package");
    check(std::string(aa::update::kDowngradeMessage).find("please downgrade") != std::string::npos,
          "the downgrade notice asks the player to downgrade");
    check(std::string(aa::update::kDowngradeMessage).find("Dismiss") == std::string::npos,
          "the downgrade notice does not mention a Dismiss button");
    check(aa::update::downgradeRestartText(1) == "Downgrade complete! Restarting in 1 second...",
          "one second is singular on the downgrade screen");
    check(aa::update::downgradeRestartText(3) == "Downgrade complete! Restarting in 3 seconds...",
          "three seconds is plural on the downgrade screen");
}

void testWords() {
    check(aa::update::progressText(1.0 * 1048576, 2.0 * 1048576, 1048576) ==
              "Downloading: 50% (1.0 MB / 2.0 MB) @ 1.0 MB/s",
          "the progress line reads well");
    check(aa::update::progressText(1048576, 0, 0) == "Downloading: 1.0 MB @ 0.0 MB/s",
          "an unknown total still shows the size");
    check(aa::update::restartText(1) == "Update complete! Restarting in 1 second...", "one second is singular");
    check(aa::update::restartText(3) == "Update complete! Restarting in 3 seconds...", "three seconds is plural");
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
    testDowngrade();
    testWords();
    testPackageValidation();
    if (g_failed) {
        std::printf("update_test: %d failed\n", g_failed);
        return 1;
    }
    std::printf("update_test: ok\n");
    return 0;
}
