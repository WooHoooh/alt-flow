#pragma once

// Panel themes and how their choice is stored.
//
// The theme belongs to the mod's saved values, not to its Geode settings, and not to
// per-level profiles: it describes how the panel looks on this device, not how a level is
// played. The stored keys are stable strings because they are written to saved.json.

#include <string>
#include <string_view>

namespace aa {

enum class Theme { Classic, Frosted, Liquid };

constexpr int kThemeCount = 3;

// The order shown by the switcher in the panel.
constexpr Theme kThemeOrder[kThemeCount] = {Theme::Classic, Theme::Frosted, Theme::Liquid};

constexpr char const* themeKey(Theme theme) {
    switch (theme) {
        case Theme::Frosted: return "frosted";
        case Theme::Liquid: return "liquid";
        case Theme::Classic:
        default: return "classic";
    }
}

// "glass" was the name of the old Glass choice; that look is Liquid Glass now.
constexpr Theme themeFromKey(std::string_view key) {
    if (key == "frosted") return Theme::Frosted;
    if (key == "liquid" || key == "glass") return Theme::Liquid;
    return Theme::Classic;
}

constexpr bool isGlassTheme(Theme theme) {
    return theme == Theme::Frosted || theme == Theme::Liquid;
}

// The value to store under "theme", with old saved values folded in.
// `saved` is what saved.json holds under "theme" (maybe empty or an old name), and
// `legacyGlass` is the old "ui-glass" switch. The result is always a current key.
// A missing theme starts on Liquid Glass, whether it is a fresh install or an old install with
// no saved theme (the old ui-glass switch is kept for the migration call, and both of its values
// now land on the default). Unknown non-empty values stay on Classic so a damaged value never
// forces a look the user did not pick.
inline std::string migrateTheme(std::string_view saved, bool legacyGlass) {
    if (saved == "classic" || saved == "frosted" || saved == "liquid") return std::string(saved);
    if (saved == "glass") return "liquid";
    if (!saved.empty()) return "classic";
    (void)legacyGlass;
    return "liquid";
}

// The theme for a stored string. A missing string uses the default (Liquid); an unknown
// non-empty string falls back to Classic.
inline Theme themeFromSaved(std::string_view saved) {
    return themeFromKey(migrateTheme(saved, false));
}

} // namespace aa
