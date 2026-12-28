// Checks for the game-independent half of per-level profiles (src/level_profiles.hpp).
//
//     c++ -std=c++20 tests/profiles_test.cpp && ./a.out     # prints: profiles_test: ok
//
// It simulates entering different levels: each one asks the store for its own values, and falls
// back to the default when it has none.

#include "../src/level_profiles.hpp"

#include <cstdio>
#include <string>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("profiles_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

aa::ProfileValues values(int trigger, bool ship, std::string name) {
    aa::ProfileValues v;
    v.trigger = trigger;
    v.modes[1] = ship;
    v.wavePath = std::move(name);
    return v;
}

aa::ProfileValues enter(aa::ProfileStore const& store, std::string const& key) {
    if (auto* profile = store.find(key)) return profile->values;
    return store.defaults();
}

void testSwitchAndFallback() {
    aa::ProfileStore store;
    aa::ProfileValues normal;
    normal.trigger = 11;
    store.setDefaults(normal);
    check(store.hasDefaults(), "the default profile is marked as saved");

    check(store.put({"id-100-c", "First", values(9, true, "up")}), "save the first level");
    check(store.put({"id-200-p", "Second", values(17, false, "down")}), "save the second level");
    check(store.size() == 2, "two levels are stored");

    check(enter(store, "id-100-c").trigger == 9, "entering the first level loads its trigger");
    check(enter(store, "id-100-c").wavePath == "up", "entering the first level loads its wave path");
    check(enter(store, "id-200-p").trigger == 17, "entering the second level loads its own trigger");
    check(enter(store, "id-200-p").modes[1] == false, "entering the second level loads its own mode");
    check(enter(store, "id-999-c").trigger == 11, "a level without a profile uses the default");
    check(enter(store, "id-999-c") == normal, "the missing level gets the whole default");
}

void testSeparateEvenWithSameName() {
    aa::ProfileStore store;
    store.setDefaults(values(8, true, "straight"));
    store.put({"id-1-c", "Same name", values(10, true, "straight")});
    store.put({"id-2-p", "Same name", values(20, false, "up")});
    check(store.size() == 2, "the same name on two levels makes two profiles");
    check(enter(store, "id-1-c").trigger == 10, "the first same-name level keeps its values");
    check(enter(store, "id-2-p").trigger == 20, "the second same-name level keeps its values");
}

void testRoundTrip() {
    aa::ProfileStore store;
    aa::ProfileValues normal = values(13, true, "straight");
    normal.enabled = false;
    normal.handBack = "original";
    normal.hold = 35;
    store.setDefaults(normal);
    store.put({"local-0123456789abcdef-p", "A level % with = signs\tand more", values(21, false, "down")});

    auto text = store.serialize();
    bool ok = false;
    auto loaded = aa::ProfileStore::parse(text, ok);
    check(ok, "the saved text reads back");
    check(loaded.hasDefaults(), "the default comes back too");
    check(loaded.defaults() == normal, "the default values survive the round trip");
    check(loaded.size() == 1, "the level comes back");
    auto* profile = loaded.find("local-0123456789abcdef-p");
    check(profile != nullptr, "the level key comes back");
    check(profile && profile->name == "A level % with = signs and more", "a name with % and = comes back");
    check(profile && profile->values.trigger == 21, "the level values come back");
}

void testResetOnlyOneLevel() {
    aa::ProfileStore store;
    store.setDefaults(values(8, true, "straight"));
    store.put({"id-1-c", "One", values(9, true, "up")});
    store.put({"id-2-c", "Two", values(10, true, "down")});
    check(store.remove("id-1-c"), "reset removes the first level");
    check(store.find("id-1-c") == nullptr, "the first level is gone");
    check(store.find("id-2-c") != nullptr, "the second level is still there");
    check(store.remove("id-1-c") == false, "resetting an empty level is safe");
    check(enter(store, "id-1-c") == store.defaults(), "a reset level goes back to the default");
}

void testUpdateDoesNotOverwriteAnother() {
    aa::ProfileStore store;
    store.setDefaults(values(8, true, "straight"));
    store.put({"id-1-c", "One", values(9, true, "up")});
    store.put({"id-2-c", "Two", values(10, true, "down")});
    store.put({"id-1-c", "One again", values(30, false, "down")});
    check(store.size() == 2, "saving an existing level does not add another one");
    check(enter(store, "id-1-c").trigger == 30, "the saved level takes the new values");
    check(enter(store, "id-2-c").trigger == 10, "the other level is untouched");
}

void testInvalid() {
    bool ok = true;
    auto empty = aa::ProfileStore::parse("", ok);
    check(!ok && empty.size() == 0, "an empty file is not treated as valid");
    check(!empty.hasDefaults(), "an empty file has no saved default");

    auto junk = aa::ProfileStore::parse("not a profile file\n", ok);
    check(!ok && junk.size() == 0, "junk is rejected without crashing");

    auto wrong = aa::ProfileStore::parse("version=2\nlevel.id-1-c.trigger-cps=9\n", ok);
    check(!ok && wrong.size() == 0, "an unknown version is rejected");

    auto cut = aa::ProfileStore::parse("version=1\ndefault.trigger-cps=8\nlevel.id-1-c.trigger-cps=9", ok);
    check(!ok, "a file that stops in the middle is marked as not safe");
    check(cut.size() == 0, "a cut file exposes no partial profiles");
    check(!cut.hasDefaults(), "a cut file exposes no partial default");
    check(cut.find("id-1-c") == nullptr, "a cut file does not expose the readable part");

    auto malformedLine = aa::ProfileStore::parse("version=1\nthis is not a field\n", ok);
    check(!ok && malformedLine.size() == 0 && !malformedLine.hasDefaults(), "a line without = rejects the whole file");
    auto malformedKey = aa::ProfileStore::parse("version=1\nlevel.id-1-c=9\n", ok);
    check(!ok && malformedKey.size() == 0 && !malformedKey.hasDefaults(), "a malformed level key rejects the whole file");
    auto duplicateVersion = aa::ProfileStore::parse("version=1\nversion=1\n", ok);
    check(!ok && duplicateVersion.size() == 0 && !duplicateVersion.hasDefaults(), "a duplicate version line rejects the file");

    std::string brokenValues = "version=1\ndefault.trigger-cps=8\nlevel.id-1-c.name=One\nlevel.id-1-c.hold-percent=999\n"
                               "level.id-1-c.mode-ship=maybe\nlevel.id-1-c.wave-path=nope\nlevel.id-1-c.trigger-cps=12\n";
    auto bad = aa::ProfileStore::parse(brokenValues, ok);
    check(ok, "a readable file with broken values is still usable");
    check(bad.find("id-1-c") != nullptr, "the valid part of a broken profile is kept");
    check(bad.find("id-1-c")->values.trigger == 12, "a valid field next to broken ones is kept");
    check(bad.find("id-1-c")->values.hold == 50, "an out-of-range value falls back to the built-in default");
    check(bad.find("id-1-c")->values.modes[1] == true, "an invalid mode falls back to the built-in default");
    check(bad.find("id-1-c")->values.wavePath == "straight", "an invalid choice falls back to the built-in default");

    auto future = aa::ProfileStore::parse("version=1\nfuture-top=hello\ndefault.future=1\ndefault.trigger-cps=14\n"
                                         "level.id-1-c.name=One\nlevel.id-1-c.future=abc\nlevel.id-1-c.trigger-cps=9\n"
                                         "other.section=x\n", ok);
    check(ok && future.hasDefaults() && future.defaults().trigger == 14, "unknown future fields do not break parsing");
    auto* futureProfile = future.find("id-1-c");
    check(futureProfile && futureProfile->name == "One" && futureProfile->values.trigger == 9,
          "a profile with unknown future fields keeps its known values");

    auto crlf = aa::ProfileStore::parse("version=1\r\ndefault.trigger-cps=12\r\n", ok);
    check(ok && crlf.hasDefaults() && crlf.defaults().trigger == 12, "CRLF line endings are accepted");
}

void testCleanNames() {
    check(aa::cleanProfileName("   ") == "", "a name of only spaces becomes empty");
    check(aa::cleanProfileName("A\nB\tC\rD") == "A B C D", "line breaks and tabs become spaces");
    check(aa::cleanProfileName(std::string(100, 'a')) == std::string(80, 'a'), "a long ASCII name is cut at 80 bytes");

    std::string twoCross(79, 'a');
    twoCross += "\xC3\xA9"; // 81 bytes: the 2-byte character starts at byte 80
    check(aa::cleanProfileName(twoCross) == std::string(79, 'a'), "a 2-byte character crossing the limit is dropped whole");
    std::string twoFit(78, 'a');
    twoFit += "\xC3\xA9";
    check(aa::cleanProfileName(twoFit) == twoFit, "a 2-byte character ending exactly at 80 bytes is kept");

    std::string threeCross(78, 'a');
    threeCross += "\xE2\x82\xAC"; // 81 bytes
    check(aa::cleanProfileName(threeCross) == std::string(78, 'a'), "a 3-byte character crossing the limit is dropped whole");
    std::string threeFit(77, 'a');
    threeFit += "\xE2\x82\xAC";
    check(aa::cleanProfileName(threeFit) == threeFit, "a 3-byte character ending exactly at 80 bytes is kept");

    std::string fourCross(77, 'a');
    fourCross += "\xF0\x9F\x98\x80"; // 81 bytes
    check(aa::cleanProfileName(fourCross) == std::string(77, 'a'), "a 4-byte character crossing the limit is dropped whole");
    std::string fourFit(76, 'a');
    fourFit += "\xF0\x9F\x98\x80";
    check(aa::cleanProfileName(fourFit) == fourFit, "a 4-byte character ending exactly at 80 bytes is kept");

    std::string invalid = "A" "\x80" "\xC0" "\xAF" "\xED" "\xA0" "\x80" "\xF4" "\x90" "\x80" "\x80" "B" "\xE2" "\x82";
    check(aa::cleanProfileName(invalid) == "AB", "invalid, overlong, surrogate and cut-off UTF-8 sequences are dropped");
    check(aa::cleanProfileName("\xC3\xA9") == "\xC3\xA9", "valid 2-byte UTF-8 is kept");
    check(aa::cleanProfileName("\xE2\x82\xAC") == "\xE2\x82\xAC", "valid 3-byte UTF-8 is kept");
    check(aa::cleanProfileName("\xF0\x9F\x98\x80") == "\xF0\x9F\x98\x80", "valid 4-byte UTF-8 is kept");
    check(aa::cleanProfileName(std::string("a") + "\xF0\x9F\x98\x80") == std::string("a") + "\xF0\x9F\x98\x80",
          "valid UTF-8 next to ASCII is kept");
}

void testLimits() {
    bool ok = true;
    std::string huge(aa::ProfileStore::kMaxText + 1, 'x');
    auto over = aa::ProfileStore::parse(huge, ok);
    check(!ok && over.size() == 0 && !over.hasDefaults(), "an oversized profile file is rejected cleanly");

    std::string atLimit = "version=1\n";
    for (std::size_t i = 1; i < aa::ProfileStore::kMaxLines; ++i) atLimit += "x=1\n";
    auto good = aa::ProfileStore::parse(atLimit, ok);
    check(ok && good.size() == 0 && !good.hasDefaults(), "a file at the line cap is still readable");

    std::string overLimit = atLimit + "x=1\n";
    auto tooManyLines = aa::ProfileStore::parse(overLimit, ok);
    check(!ok && tooManyLines.size() == 0 && !tooManyLines.hasDefaults(), "exceeding the line cap rejects the whole file");

    std::string tooManyProfiles = "version=1\n";
    for (std::size_t i = 0; i <= aa::ProfileStore::kMaxProfiles; ++i) {
        tooManyProfiles += "level.id-" + std::to_string(i) + "-c.trigger-cps=9\n";
    }
    auto overCap = aa::ProfileStore::parse(tooManyProfiles, ok);
    check(!ok && overCap.size() == 0 && !overCap.hasDefaults(), "too many level profiles rejects the whole file");
}

void testClearAll() {
    aa::ProfileStore store;
    auto normal = values(8, true, "straight");
    store.setDefaults(normal);
    store.put({"id-1-c", "One", values(9, true, "up")});
    store.put({"id-2-c", "Two", values(10, true, "down")});
    check(store.clearLevels() == 2, "clear all reports every removed level");
    check(store.size() == 0, "clear all removes every saved level");
    check(store.find("id-1-c") == nullptr && store.find("id-2-c") == nullptr, "cleared levels are gone");
    check(store.hasDefaults() && store.defaults() == normal, "clear all keeps the default settings");
    check(store.clearLevels() == 0, "clearing an empty store is safe");
    bool ok = false;
    auto loaded = aa::ProfileStore::parse(store.serialize(), ok);
    check(ok && loaded.size() == 0 && loaded.hasDefaults() && loaded.defaults() == normal,
          "a cleared store still saves and loads its defaults");
}

void testAllGamemodeSettingsRoundTrip() {
    aa::ProfileValues normal;
    normal.enabled = false;
    normal.trigger = 17;
    normal.quickStart = true;
    normal.handBack = "original";
    normal.goStraight = false;
    normal.rhythm = "match your speed";
    normal.hold = 65;
    normal.cpsShip = 33;
    normal.cpsWave = 44;
    normal.cpsUfo = 22;
    normal.cpsSwing = 28;
    normal.targetCps = 19;
    normal.waveControl = true;
    normal.wavePath = "down";
    normal.waveAngle = 35;
    normal.modes = {true, false, true, false, true, true, false, false};

    aa::ProfileValues level = normal;
    level.enabled = true;
    level.trigger = 5;
    level.quickStart = false;
    level.handBack = "quick";
    level.goStraight = true;
    level.rhythm = "fixed";
    level.hold = 25;
    level.cpsShip = 12;
    level.cpsWave = 9;
    level.cpsUfo = 7;
    level.cpsSwing = 6;
    level.targetCps = 14;
    level.waveControl = false;
    level.wavePath = "up";
    level.waveAngle = 10;
    level.modes = {false, true, false, true, false, false, true, true};

    aa::ProfileStore store;
    store.setDefaults(normal);
    check(store.put({"id-42-p", "Mode settings", level}), "save a profile with every gamemode setting");

    bool ok = false;
    auto loaded = aa::ProfileStore::parse(store.serialize(), ok);
    check(ok, "the full gamemode settings file reads back");
    check(loaded.defaults() == normal, "every default gamemode setting survives the round trip");
    auto* profile = loaded.find("id-42-p");
    check(profile != nullptr, "the full gamemode profile is present");
    check(profile && profile->values == level, "every per-mode toggle, CPS and wave setting survives the round trip");
}

void testValuesAreSanitizedBeforeSaving() {
    aa::ProfileValues bad;
    bad.trigger = 999;
    bad.hold = 0;
    bad.cpsShip = 1;
    bad.cpsWave = 99;
    bad.cpsUfo = -4;
    bad.cpsSwing = 61;
    bad.targetCps = 2;
    bad.waveAngle = 100;
    bad.handBack = "turbo";
    bad.rhythm = "whatever";
    bad.wavePath = "left";

    aa::ProfileStore store;
    store.setDefaults(bad);
    auto const& d = store.defaults();
    check(d.trigger == 30 && d.hold == 10 && d.cpsShip == 2 && d.cpsWave == 60 && d.cpsUfo == 2 &&
              d.cpsSwing == 60 && d.targetCps == 2 && d.waveAngle == 35,
          "out-of-range numbers are clamped when defaults are stored");
    check(d.handBack == "quick" && d.rhythm == "fixed" && d.wavePath == "straight",
          "unknown choices fall back to valid defaults when stored");

    aa::ProfileValues badLevel = bad;
    badLevel.trigger = -5;
    badLevel.cpsShip = 500;
    check(store.put({"id-7-c", "Bad values", badLevel}), "save a level whose values were out of range");
    auto* saved = store.find("id-7-c");
    check(saved && saved->values.trigger == 3 && saved->values.cpsShip == 60,
          "out-of-range level values are clamped before saving");

    // Even a value mutated through the non-const defaults() view is written in a readable range.
    store.defaults().trigger = 0;
    bool ok = false;
    auto loaded = aa::ProfileStore::parse(store.serialize(), ok);
    check(ok, "a store with invalid values still serializes to a readable file");
    check(loaded.defaults().trigger == 3, "serialize sanitizes values it writes");
    auto* reread = loaded.find("id-7-c");
    check(reread && reread->values.trigger == 3 && reread->values.cpsShip == 60,
          "the saved level values read back clamped instead of turning into built-in defaults");
}

void testBomAndCrlf() {
    std::string text = "\xEF\xBB\xBFversion=1\r\ndefault.trigger-cps=12\r\n"
                       "level.id-9-c.name=One%20Level\r\nlevel.id-9-c.trigger-cps=20\r\n";
    bool ok = false;
    auto loaded = aa::ProfileStore::parse(text, ok);
    check(ok, "a UTF-8 BOM and CRLF line endings are accepted");
    check(loaded.hasDefaults() && loaded.defaults().trigger == 12, "the BOM does not corrupt the version or default line");
    auto* profile = loaded.find("id-9-c");
    check(profile && profile->name == "One Level" && profile->values.trigger == 20, "the level after a BOM is readable");

    auto onlyBom = aa::ProfileStore::parse("\xEF\xBB\xBF", ok);
    check(!ok && onlyBom.size() == 0, "a BOM with no content is still rejected");

    std::string overCap = "\xEF\xBB\xBF";
    overCap += std::string(aa::ProfileStore::kMaxText - 2, 'a');
    ok = true;
    auto over = aa::ProfileStore::parse(overCap, ok);
    check(!ok && over.size() == 0, "the BOM counts toward the stored file byte cap");
}

void testFutureFieldsDoNotUseProfileSlots() {
    std::string text = "version=1\n";
    for (int i = 0; i < 200; ++i) {
        text += "level.future-" + std::to_string(i) + "-c.new-metadata=ignored\n";
    }
    text += "level.id-50-c.name=Real level\nlevel.id-50-c.trigger-cps=11\n";
    bool ok = false;
    auto loaded = aa::ProfileStore::parse(text, ok);
    check(ok, "unknown future fields on unseen keys do not reject the file");
    check(loaded.size() == 1, "only the real profile is stored");
    auto* profile = loaded.find("id-50-c");
    check(profile && profile->name == "Real level" && profile->values.trigger == 11,
          "the real profile next to future metadata is intact");
}

void testCap() {
    aa::ProfileStore store;
    store.setDefaults(values(8, true, "straight"));
    for (std::size_t i = 0; i < aa::ProfileStore::kMaxProfiles; ++i) {
        auto key = "id-" + std::to_string(i) + "-c";
        check(store.put({key, "Level", values(9, true, "up")}), "the store takes profiles up to its limit");
    }
    check(store.put({"id-over-c", "Too many", values(9, true, "up")}) == false, "the store refuses one too many");
    check(store.size() == aa::ProfileStore::kMaxProfiles, "the limit is not exceeded");

    bool ok = false;
    auto loaded = aa::ProfileStore::parse(store.serialize(), ok);
    check(ok, "a full store still serializes to a valid file");
    check(loaded.size() == aa::ProfileStore::kMaxProfiles, "all profiles survive at the cap");
}

} // namespace

int main() {
    testSwitchAndFallback();
    testSeparateEvenWithSameName();
    testRoundTrip();
    testResetOnlyOneLevel();
    testUpdateDoesNotOverwriteAnother();
    testInvalid();
    testCleanNames();
    testAllGamemodeSettingsRoundTrip();
    testValuesAreSanitizedBeforeSaving();
    testBomAndCrlf();
    testFutureFieldsDoNotUseProfileSlots();
    testLimits();
    testClearAll();
    testCap();

    if (g_failed) {
        std::printf("profiles_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("profiles_test: ok\n");
    return 0;
}
