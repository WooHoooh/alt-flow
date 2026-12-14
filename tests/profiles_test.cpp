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
    check(cut.find("id-1-c") != nullptr, "the readable part of a cut file is still available for a backup");

    std::string truncated = "version=1\ndefault.trigger-cps=8\nlevel.id-1-c.name=One\nlevel.id-1-c.hold-percent=999\n"
                            "level.id-1-c.mode-ship=maybe\nlevel.id-1-c.wave-path=nope\nlevel.id-1-c.trigger-cps=12\n";
    auto bad = aa::ProfileStore::parse(truncated, ok);
    check(ok, "a readable file with broken values is still usable");
    check(bad.find("id-1-c") != nullptr, "the valid part of a broken profile is kept");
    check(bad.find("id-1-c")->values.trigger == 12, "a valid field next to broken ones is kept");
    check(bad.find("id-1-c")->values.hold == 50, "an out-of-range value falls back to the built-in default");
    check(bad.find("id-1-c")->values.modes[1] == true, "an invalid mode falls back to the built-in default");
    check(bad.find("id-1-c")->values.wavePath == "straight", "an invalid choice falls back to the built-in default");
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
}

} // namespace

int main() {
    testSwitchAndFallback();
    testSeparateEvenWithSameName();
    testRoundTrip();
    testResetOnlyOneLevel();
    testUpdateDoesNotOverwriteAnother();
    testInvalid();
    testCap();

    if (g_failed) {
        std::printf("profiles_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("profiles_test: ok\n");
    return 0;
}
