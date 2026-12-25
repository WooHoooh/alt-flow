#pragma once

// Panel themes and how their choice is stored.
//
// The theme belongs to the mod's saved values, not to its Geode settings, and not to
// per-level profiles: it describes how the panel looks on this device, not how a level is
// played. The stored keys are stable strings because they are written to saved.json.
//
// Classic is the flat card. Frosted and Liquid are the two GPU glass looks. Christmas is the
// seasonal theme: it is its own choice, and its surfaces reuse the same glass pipeline in
// either the Liquid or the Frosted look ("christmas-glass"), with Christmas colours, lights
// and snow on top.

#include <string>
#include <string_view>

namespace aa {

enum class Theme { Classic, Frosted, Liquid, Christmas };

constexpr int kThemeCount = 4;

// The order shown by the switcher in the panel.
constexpr Theme kThemeOrder[kThemeCount] = {Theme::Classic, Theme::Frosted, Theme::Liquid, Theme::Christmas};

constexpr char const* themeKey(Theme theme) {
    switch (theme) {
        case Theme::Frosted: return "frosted";
        case Theme::Liquid: return "liquid";
        case Theme::Christmas: return "christmas";
        case Theme::Classic:
        default: return "classic";
    }
}

// "glass" was the name of the old Glass choice; that look is Liquid Glass now.
constexpr Theme themeFromKey(std::string_view key) {
    if (key == "frosted") return Theme::Frosted;
    if (key == "liquid" || key == "glass") return Theme::Liquid;
    if (key == "christmas") return Theme::Christmas;
    return Theme::Classic;
}

// True for themes drawn on the GPU glass pipeline. Christmas reuses that glass, so it counts.
constexpr bool isGlassTheme(Theme theme) {
    return theme == Theme::Frosted || theme == Theme::Liquid || theme == Theme::Christmas;
}

constexpr bool isChristmasTheme(Theme theme) {
    return theme == Theme::Christmas;
}

// The glass look under the Christmas styling. Christmas is one theme; its glass is a layer
// that can be Liquid or Frosted. Saved as "christmas-glass"; anything unknown is Liquid.
enum class ChristmasGlass { Liquid, Frosted };

constexpr char const* kChristmasGlassDefault = "liquid";

constexpr char const* christmasGlassKey(ChristmasGlass glass) {
    return glass == ChristmasGlass::Frosted ? "frosted" : "liquid";
}

constexpr ChristmasGlass christmasGlassFromKey(std::string_view key) {
    return key == "frosted" ? ChristmasGlass::Frosted : ChristmasGlass::Liquid;
}

// The value to store under "theme", with old saved values folded in.
// `saved` is what saved.json holds under "theme" (maybe empty or an old name), and
// `legacyGlass` is the old "ui-glass" switch. The result is always a current key.
inline std::string migrateTheme(std::string_view saved, bool legacyGlass) {
    if (saved == "classic" || saved == "frosted" || saved == "liquid" || saved == "christmas") return std::string(saved);
    if (saved == "glass") return "liquid";
    if (!saved.empty()) return "classic";
    return legacyGlass ? "liquid" : "classic";
}

// The theme for a stored string. Unknown or missing strings fall back to Classic.
inline Theme themeFromSaved(std::string_view saved) {
    return themeFromKey(migrateTheme(saved, false));
}

} // namespace aa
