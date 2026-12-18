// Checks for the panel theme names and saved values (src/theme_logic.hpp).
//
//     c++ -std=c++20 tests/theme_test.cpp && ./a.out     # prints: theme_test: ok

#include "../src/theme_logic.hpp"

#include <cstdio>
#include <initializer_list>
#include <string>
#include <string_view>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("theme_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

bool same(std::string const& got, char const* want) {
    return got == want;
}

void testKeys() {
    check(same(aa::themeKey(aa::Theme::Classic), "classic"), "Classic is stored as classic");
    check(same(aa::themeKey(aa::Theme::Frosted), "frosted"), "Frosted is stored as frosted");
    check(same(aa::themeKey(aa::Theme::Liquid), "liquid"), "Liquid is stored as liquid");
}

void testParse() {
    check(aa::themeFromKey("classic") == aa::Theme::Classic, "classic reads as Classic");
    check(aa::themeFromKey("frosted") == aa::Theme::Frosted, "frosted reads as Frosted");
    check(aa::themeFromKey("liquid") == aa::Theme::Liquid, "liquid reads as Liquid");
    check(aa::themeFromKey("glass") == aa::Theme::Liquid, "the old Glass name reads as Liquid");
    check(aa::themeFromKey("") == aa::Theme::Classic, "an empty name falls back to Classic");
    check(aa::themeFromKey("unknown") == aa::Theme::Classic, "an unknown name falls back to Classic");
    // Names are matched exactly, so wrong case is unknown and falls back to Classic.
    check(aa::themeFromKey("Classic") == aa::Theme::Classic, "Classic with a capital C still falls back to Classic");
    check(aa::themeFromKey("Frosted") == aa::Theme::Classic, "Frosted with a capital F falls back to Classic");
    check(aa::themeFromKey("FROSTED") == aa::Theme::Classic, "FROSTED falls back to Classic");
    check(aa::themeFromKey("Liquid") == aa::Theme::Classic, "Liquid with a capital L falls back to Classic");
    check(aa::themeFromKey("Glass") == aa::Theme::Classic, "Glass with a capital G falls back to Classic");
    check(aa::themeFromKey(" glass") == aa::Theme::Classic, "a name with a leading space falls back to Classic");
    check(aa::themeFromKey("glass ") == aa::Theme::Classic, "a name with a trailing space falls back to Classic");
}

void testOrder() {
    check(aa::kThemeCount == 3, "there are three themes");
    check(aa::kThemeOrder[0] == aa::Theme::Classic, "the switcher shows Classic first");
    check(aa::kThemeOrder[1] == aa::Theme::Frosted, "the switcher shows Frosted second");
    check(aa::kThemeOrder[2] == aa::Theme::Liquid, "the switcher shows Liquid third");

    for (int i = 0; i < aa::kThemeCount; ++i) {
        for (int j = i + 1; j < aa::kThemeCount; ++j) {
            check(aa::kThemeOrder[i] != aa::kThemeOrder[j], "no theme is listed twice");
        }
        auto theme = aa::kThemeOrder[i];
        check(same(aa::themeKey(aa::themeFromKey(aa::themeKey(theme))), aa::themeKey(theme)),
              "every theme key reads back to the same key");
        check(aa::themeFromKey(aa::themeKey(theme)) == theme, "every theme key reads back to the same theme");
    }
}

void testGlass() {
    check(!aa::isGlassTheme(aa::Theme::Classic), "Classic is not a glass theme");
    check(aa::isGlassTheme(aa::Theme::Frosted), "Frosted is a glass theme");
    check(aa::isGlassTheme(aa::Theme::Liquid), "Liquid is a glass theme");
}

void testSaved() {
    check(aa::themeFromSaved("classic") == aa::Theme::Classic, "a saved classic is Classic");
    check(aa::themeFromSaved("frosted") == aa::Theme::Frosted, "a saved frosted is Frosted");
    check(aa::themeFromSaved("liquid") == aa::Theme::Liquid, "a saved liquid is Liquid");
    check(aa::themeFromSaved("glass") == aa::Theme::Liquid, "a saved old glass is Liquid");
    check(aa::themeFromSaved("") == aa::Theme::Liquid, "a fresh install with no saved theme is Liquid");
    check(aa::themeFromSaved("banana") == aa::Theme::Classic, "a garbage saved theme is Classic");
}

void testMigrate() {
    check(same(aa::migrateTheme("classic", false), "classic"), "classic stays classic");
    check(same(aa::migrateTheme("classic", true), "classic"), "the old glass switch does not override classic");
    check(same(aa::migrateTheme("frosted", false), "frosted"), "frosted stays frosted");
    check(same(aa::migrateTheme("frosted", true), "frosted"), "the old glass switch does not override frosted");
    check(same(aa::migrateTheme("liquid", false), "liquid"), "liquid stays liquid");
    check(same(aa::migrateTheme("liquid", true), "liquid"), "the old glass switch does not override liquid");

    check(same(aa::migrateTheme("glass", false), "liquid"), "the old glass name becomes liquid");
    check(same(aa::migrateTheme("glass", true), "liquid"), "the old glass name and switch both become liquid");
    check(same(aa::migrateTheme("", true), "liquid"), "the old ui-glass switch becomes liquid");
    check(same(aa::migrateTheme("", false), "liquid"), "a fresh install defaults to liquid");
    check(same(aa::migrateTheme("banana", false), "classic"), "an unknown saved theme becomes classic");
    check(same(aa::migrateTheme("banana", true), "classic"), "an unknown saved theme is not treated as the old switch");
    check(same(aa::migrateTheme(" glass", true), "classic"), "a malformed glass name is not treated as the old switch");

    for (char const* saved : {"", "classic", "frosted", "liquid", "glass", "banana"}) {
        for (bool legacyGlass : {false, true}) {
            std::string result = aa::migrateTheme(saved, legacyGlass);
            check(result == aa::themeKey(aa::themeFromSaved(result)),
                  "a migrated value is always a canonical key that reads back");
        }
    }
}

} // namespace

int main() {
    testKeys();
    testParse();
    testOrder();
    testGlass();
    testSaved();
    testMigrate();

    if (g_failed) {
        std::printf("theme_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("theme_test: ok\n");
    return 0;
}
