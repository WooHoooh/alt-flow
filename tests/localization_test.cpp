// Checks for the localization tables and bundled fonts (src/localization.hpp, src/lang/*.hpp).
//
//     c++ -std=c++20 tests/localization_test.cpp -o localization_test && ./localization_test
//     prints: localization_test: ok

#include "../src/localization.hpp"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("localization_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

int placeholders(char const* s) {
    int count = 0;
    for (; *s; ++s) {
        if (*s == '{') ++count;
    }
    return count;
}

// Decode the UTF-8 code points of a string into a set.
std::set<std::uint32_t> codepoints(std::string_view s) {
    std::set<std::uint32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        std::uint32_t cp = 0;
        std::size_t len = 1;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 4; }
        for (std::size_t k = 1; k < len && i + k < s.size(); ++k) {
            cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        }
        out.insert(cp);
        i += len;
    }
    return out;
}

// Read one line of an AngelCode .fnt text file (0 = info, 1 = common, ...).
std::string fontLine(char const* path, int index) {
    std::ifstream in(path);
    std::string line;
    for (int i = 0; i <= index && std::getline(in, line); ++i) {}
    return line;
}

// Read the character ids from an AngelCode .fnt text file.
std::set<std::uint32_t> fontGlyphs(char const* path) {
    std::set<std::uint32_t> out;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("char id=", 0) != 0) continue;
        out.insert(static_cast<std::uint32_t>(std::stoul(line.substr(8))));
    }
    return out;
}

void testLanguages() {
    check(aa::kLangCount == 9, "there are nine languages");
    check(aa::kLangOptions[0].lang == aa::Lang::English, "English is first");
    check(aa::langFromKey(aa::kDefaultLanguage) == aa::Lang::English, "the default language is English");
    check(aa::langFromKey("") == aa::Lang::English, "an empty setting falls back to English");
    check(aa::langFromKey("Klingon") == aa::Lang::English, "an unknown language falls back to English");
    check(aa::langFromKey("english") == aa::Lang::English, "language names are matched exactly");

    std::set<std::string_view> keys;
    std::set<std::string_view> names;
    for (auto const& option : aa::kLangOptions) {
        check(keys.insert(option.key).second, "every language code is unique");
        check(names.insert(option.name).second, "every language name is unique");
        check(aa::langFromKey(option.key) == option.lang, "every language code reads back");
        check(aa::langFromKey(option.name) == option.lang, "every language name reads back");
        check(aa::langKey(option.lang)[0] != '\0', "every language has a code");
        check(aa::langName(option.lang)[0] != '\0', "every language has a name");
        // Setting keys and names must stay ASCII for Geode's settings file and dropdown.
        for (char const* p = option.key; *p; ++p) check(static_cast<unsigned char>(*p) < 0x80, "language codes are ASCII");
        for (char const* p = option.name; *p; ++p) check(static_cast<unsigned char>(*p) < 0x80, "language names are ASCII");
    }
    check(aa::langKey(aa::Lang::PortugueseBR) == std::string_view("pt-br"), "Brazilian Portuguese uses pt-br");
    check(aa::langName(aa::Lang::PortugueseBR) == std::string_view("Portuguese (Brazil)"), "Brazilian Portuguese has its English menu name");
}

void testText() {
    int const last = static_cast<int>(aa::TextId::UpdErrNotMod);
    check(last > 100, "the text table has the expected keys");
    for (int i = 0; i <= last; ++i) {
        auto id = static_cast<aa::TextId>(i);
        char const* english = aa::text(aa::Lang::English, id);
        if (id == aa::TextId::None) {
            for (auto const& option : aa::kLangOptions) check(aa::text(option.lang, id)[0] == '\0', "None is empty in every language");
            continue;
        }
        check(english[0] != '\0', "every key has English text");
        for (auto const& option : aa::kLangOptions) {
            char const* words = aa::text(option.lang, id);
            check(words != nullptr && words[0] != '\0', "every key has text in every language");
            check(placeholders(words) == placeholders(english), "every translation keeps the same placeholders as English");
        }
    }
    check(std::string_view(aa::text(aa::Lang::English, aa::TextId::TabLive)) == "Live", "English keeps the Live tab name");
    check(std::string_view(aa::text(aa::Lang::English, aa::TextId::TabSaved)) == "Saved", "English keeps the Saved tab name");
    check(std::string_view(aa::text(aa::Lang::English, aa::TextId::TabStats)) == "Stats", "English names the diagnostics tab Stats");
    check(std::string_view(aa::text(aa::Lang::Russian, aa::TextId::TabStats)) != "Stats", "Russian translates the Stats tab name");
    check(std::string_view(aa::text(aa::Lang::Russian, aa::TextId::TabLive)) != "Live", "Russian translates the Live tab name");
    check(std::string_view(aa::text(aa::Lang::German, aa::TextId::TabSaved)) != "Saved", "German translates the Saved tab name");
    check(std::string_view(aa::text(aa::Lang::English, aa::TextId::TutQuickTourTitle)) == "Quick tour", "English keeps the tutorial opening title");
    check(std::string_view(aa::text(aa::Lang::PortugueseBR, aa::TextId::TutSkip)) != "Skip", "Brazilian Portuguese translates the tutorial skip button");
    check(std::string_view(aa::text(aa::Lang::Turkish, aa::TextId::TutDone)) != "Done", "Turkish translates the tutorial done button");
}

void testFonts() {
#ifdef GEODE_MOD_ID
    std::string const fontDir = GEODE_MOD_ID "/"; // mod resources live under the mod ID folder
#else
    std::string const fontDir;
#endif
    for (auto const& option : aa::kLangOptions) {
        check(std::string_view(aa::fontFor(option.lang, true)) == fontDir + "altflow-display.fnt", "display text uses the bundled Inter display font in every language");
        check(std::string_view(aa::fontFor(option.lang, false)) == fontDir + "altflow-body.fnt", "body text uses the bundled Inter body font in every language");
    }
    check(fontLine("resources/altflow-body.fnt", 0).find("face=\"Inter Regular\"") != std::string::npos, "the body atlas is rendered from Inter Regular");
    check(fontLine("resources/altflow-display.fnt", 0).find("face=\"Inter SemiBold\"") != std::string::npos, "the display atlas is rendered from Inter SemiBold");
    // The panel sizes text by line height, so keep the old metrics and every label stays the same size.
    check(fontLine("resources/altflow-body.fnt", 1).find("lineHeight=67 base=52") != std::string::npos, "the body font keeps the panel line height and baseline");
    check(fontLine("resources/altflow-display.fnt", 1).find("lineHeight=67 base=52") != std::string::npos, "the display font keeps the panel line height and baseline");

    auto body = fontGlyphs("resources/altflow-body.fnt");
    auto display = fontGlyphs("resources/altflow-display.fnt");
    check(body.size() > 300, "the body font has its glyphs packed");
    check(display.size() > 300, "the display font has its glyphs packed");
    check(body == display, "both bundled fonts cover the same characters");
    check(body.count('A') && body.count(0x041F) && body.count(0x0130) && body.count(0x20AC), "the bundled fonts cover Latin, Cyrillic, Turkish and symbols");

    // Every character that any language can show must exist in the atlas, or the game
    // would draw a blank box instead of a letter.
    for (int i = 0; i <= static_cast<int>(aa::TextId::UpdErrNotMod); ++i) {
        auto id = static_cast<aa::TextId>(i);
        for (auto const& option : aa::kLangOptions) {
            for (auto cp : codepoints(aa::text(option.lang, id))) {
                if (cp == '\n' || cp == '\r' || cp == '\t') continue;
                if (!body.count(cp)) {
                    std::printf("localization_test: missing glyph U+%04X in bundled font\n", static_cast<unsigned>(cp));
                    check(false, "every translated character is in the bundled font");
                }
            }
        }
    }
}

void testModes() {
    static char const* const keys[8] = {"cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"};
    for (auto const& option : aa::kLangOptions) {
        for (int i = 0; i < 8; ++i) {
            char const* byIndex = aa::modeText(option.lang, i);
            char const* byKey = aa::modeKeyText(option.lang, keys[i]);
            check(byIndex[0] != '\0', "every mode has a name in every language");
            check(std::string_view(byIndex) == std::string_view(byKey), "mode names match between the index and key helpers");
        }
        check(aa::modeText(option.lang, -1)[0] == '\0', "a mode below range has no name");
        check(aa::modeText(option.lang, 8)[0] == '\0', "a mode above range has no name");
        check(aa::modeKeyText(option.lang, "unknown")[0] == '\0', "an unknown mode key has no name");
    }
    check(std::string_view(aa::modeText(aa::Lang::English, 3)) == "UFO", "English keeps UFO capitalized");
    check(std::string_view(aa::modeText(aa::Lang::Russian, 0)) != "Cube", "Russian translates the Cube mode name");
}

} // namespace

int main() {
    testLanguages();
    testText();
    testFonts();
    testModes();
    if (g_failed) {
        std::printf("localization_test: %d failed\n", g_failed);
        return 1;
    }
    std::printf("localization_test: ok\n");
    return 0;
}
