// Afterflow UI - colors and presets. MIT license, see LICENSE.
#pragma once

#include <Geode/Geode.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace afui {

constexpr cocos2d::ccColor3B hex(int rgb) {
    return { static_cast<GLubyte>((rgb >> 16) & 0xFF), static_cast<GLubyte>((rgb >> 8) & 0xFF), static_cast<GLubyte>(rgb & 0xFF) };
}

struct Theme {
    std::string name;
    cocos2d::ccColor3B primary;    // accent: switches, sliders, the active tab
    cocos2d::ccColor3B secondary;  // the other end of a gradient
    cocos2d::ccColor3B surface;    // the panel itself
    cocos2d::ccColor3B text;
    bool gradient = false;         // sweep colors from primary to secondary
    bool snow = false;             // snow falls inside the panel
};

// the theme that is made of colors people picked themselves
inline constexpr char const* CUSTOM_THEME = "custom";

// presets from Afterflow. add your own with presets().push_back({...}) while your mod loads
inline std::vector<Theme>& presets() {
    static std::vector<Theme> themes = {
        { "cherry", hex(0xFF5C8A), hex(0xFFB0C4), hex(0x1F0B14), hex(0xFFEFF4), true },
        { "violet", hex(0x7C4DFF), hex(0xB79CFF), hex(0x16161A), hex(0xE8E9EE), false },
        { "ocean", hex(0x3BA3FF), hex(0x8FD0FF), hex(0x121820), hex(0xE6EDF5), false },
        { "mint", hex(0x34D399), hex(0x8EE8C4), hex(0x101A17), hex(0xE4F2EC), false },
        { "amber", hex(0xFFB454), hex(0xFFD79B), hex(0x1B1712), hex(0xF4EDE3), false },
        { "rose", hex(0xFF6B8A), hex(0xFFB3C3), hex(0x1B1418), hex(0xF5E8EC), false },
        { "crimson", hex(0xF43F5E), hex(0xFF9EB0), hex(0x1B1115), hex(0xF5E4E8), false },
        { "dark", hex(0xF4F5F8), hex(0x9DA6B5), hex(0x08090C), hex(0xF4F5F8), false },
        { "white", hex(0x17181D), hex(0x6E7685), hex(0xF7F6F2), hex(0x17181D), false },
        { "aurora", hex(0x2AF5A8), hex(0x7C5CFF), hex(0x08131A), hex(0xECFFF8), true },
        { "nebula", hex(0xFF4FD8), hex(0x8B5CF6), hex(0x120A1F), hex(0xF8E9FF), true },
        { "neon", hex(0xFF5C8A), hex(0x38BDF8), hex(0x130C1A), hex(0xFFF0F6), true },
        { "solar", hex(0xFFB21E), hex(0xFF4D3D), hex(0x1A1008), hex(0xFFF4DE), true },
        { "lagoon", hex(0x22D3EE), hex(0x3B82F6), hex(0x07131F), hex(0xE6F7FF), true },
        { "candy", hex(0xF472B6), hex(0xFBBF24), hex(0x1A0F17), hex(0xFFF0F7), true },
        { "gold", hex(0xFBBF24), hex(0xFDE68A), hex(0x191104), hex(0xFFF7E0), true },
        { "dusk", hex(0x818CF8), hex(0xFB923C), hex(0x141126), hex(0xF2F0FF), true },
        { "christmas", hex(0xEF4444), hex(0x22C55E), hex(0x170C0D), hex(0xFFF1EE), true, true },
        { "evergreen", hex(0x2FBF71), hex(0xFACC15), hex(0x0A1710), hex(0xEEFBF1), true, true },
        { "candy cane", hex(0xFF4D5E), hex(0xFFF1F2), hex(0x1C0D11), hex(0xFFF3F4), true, true },
        { "snowfall", hex(0x93C5FD), hex(0xF0F9FF), hex(0x0C1626), hex(0xF3F9FF), true, true },
        { "blizzard", hex(0x60A5FA), hex(0xA5F3FC), hex(0x0A1020), hex(0xEAF4FF), true, true },
    };
    return themes;
}

// the saved value that remembers which preset was picked
inline constexpr char const* THEME_KEY = "afui-theme";

namespace detail {
    inline int number(cocos2d::ccColor3B color) { return color.r << 16 | color.g << 8 | color.b; }

    inline Theme loadCustomTheme() {
        auto* mod = geode::Mod::get();
        auto const& base = presets().front();
        auto color = [mod](char const* name, cocos2d::ccColor3B initial) {
            return hex(mod->getSavedValue<int>(std::string("afui-custom-") + name, number(initial)));
        };
        return { CUSTOM_THEME, color("primary", base.primary), color("secondary", base.secondary), color("surface", base.surface), color("text", base.text),
            mod->getSavedValue<bool>("afui-custom-gradient", true), mod->getSavedValue<bool>("afui-custom-snow", false) };
    }

    inline void saveCustomTheme(Theme const& theme) {
        auto* mod = geode::Mod::get();
        mod->setSavedValue<int>("afui-custom-primary", number(theme.primary));
        mod->setSavedValue<int>("afui-custom-secondary", number(theme.secondary));
        mod->setSavedValue<int>("afui-custom-surface", number(theme.surface));
        mod->setSavedValue<int>("afui-custom-text", number(theme.text));
        mod->setSavedValue<bool>("afui-custom-gradient", theme.gradient);
        mod->setSavedValue<bool>("afui-custom-snow", theme.snow);
    }
}

inline Theme& theme() {
    static Theme current = [] {
        auto const saved = geode::Mod::get()->getSavedValue<std::string>(THEME_KEY, "");
        if (saved == CUSTOM_THEME) {
            return detail::loadCustomTheme();
        }
        for (auto const& preset : presets()) {
            if (preset.name == saved) {
                return preset;
            }
        }
        return presets().front();
    }();
    return current;
}

// an open panel does not repaint by itself: call its rebuild() after this
inline void setTheme(Theme value, bool save = true) {
    if (save) {
        geode::Mod::get()->setSavedValue<std::string>(THEME_KEY, value.name);
        if (value.name == CUSTOM_THEME) {
            detail::saveCustomTheme(value);
        }
    }
    theme() = std::move(value);
}

inline float brightness(cocos2d::ccColor3B color) {
    return (0.299f * color.r + 0.587f * color.g + 0.114f * color.b) / 255.f;
}

inline cocos2d::ccColor3B mix(cocos2d::ccColor3B from, cocos2d::ccColor3B to, float t) {
    auto channel = [t](GLubyte a, GLubyte b) {
        return static_cast<GLubyte>(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t);
    };
    return { channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b) };
}

inline cocos2d::ccColor4F fade(cocos2d::ccColor3B color, float alpha) {
    return { color.r / 255.f, color.g / 255.f, color.b / 255.f, alpha };
}

// every other color is made from the ones in the theme
inline bool isLight() { return brightness(theme().surface) > 0.57f; }
inline cocos2d::ccColor3B accent() { return theme().primary; }
inline cocos2d::ccColor3B accentEnd() { return theme().gradient ? theme().secondary : theme().primary; }
inline cocos2d::ccColor3B textStrong() { return theme().text; }
inline cocos2d::ccColor3B textSoft() { return mix(theme().surface, theme().text, 0.78f); }
inline cocos2d::ccColor3B textFaint() { return mix(theme().surface, theme().text, 0.56f); }
inline cocos2d::ccColor3B danger() { return hex(0xFF6B6B); }
// a veil that lifts cards off the surface: white on dark themes, black on light ones
inline cocos2d::ccColor4F veil(float alpha) { return fade(isLight() ? hex(0x000000) : hex(0xFFFFFF), alpha); }
// readable on top of a filled color
inline cocos2d::ccColor3B textOn(cocos2d::ccColor3B fill) { return brightness(fill) > 0.59f ? hex(0x14151A) : hex(0xF6F7FC); }

}  // namespace afui
