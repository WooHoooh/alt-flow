// Checks for the game-independent half of the updater (src/update_logic.hpp).
//
//     c++ -std=c++20 tests/update_test.cpp && ./a.out     # prints: update_test: ok

#include "../src/update_logic.hpp"

#include <cstdio>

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

void testWords() {
    check(aa::update::progressText(1.0 * 1048576, 2.0 * 1048576, 1048576) ==
              "Downloading: 50% (1.0 MB / 2.0 MB) @ 1.0 MB/s",
          "the progress line reads well");
    check(aa::update::progressText(1048576, 0, 0) == "Downloading: 1.0 MB @ 0.0 MB/s",
          "an unknown total still shows the size");
    check(aa::update::restartText(1) == "Update complete! Restarting in 1 second...", "one second is singular");
    check(aa::update::restartText(3) == "Update complete! Restarting in 3 seconds...", "three seconds is plural");
}

} // namespace

int main() {
    testVersions();
    testReleaseAnswer();
    testAssetChoice();
    testWords();
    if (g_failed) {
        std::printf("update_test: %d failed\n", g_failed);
        return 1;
    }
    std::printf("update_test: ok\n");
    return 0;
}
