// Afterflow UI - the shape of everything: corners, glow, spacing, motion. MIT license, see LICENSE.
#pragma once

#include <Geode/Geode.hpp>

#include <string>

namespace afui {

struct Style {
    float corners = 1.f;     // 0 is square, 2 is very round
    float glow = 1.f;        // light around the panel, 0 turns it off
    float tint = 1.f;        // how much the accents color the surface and the cards
    float borders = 1.f;     // how strong outlines are, 0 hides them
    float rowHeight = 25.f;  // 21 is compact, 32 is roomy
    float textSize = 1.f;
    float bounce = 1.f;      // 0 moves without any overshoot
    bool isSidebarRight = false;
};

// what your mod starts with. change it once while your mod loads, players can then override it
inline Style& defaultStyle() {
    static Style style;
    return style;
}

namespace detail {
    inline constexpr char const* STYLE_PREFIX = "afui-style-";

    inline float savedStyle(char const* name, float initial, float min, float max) {
        double const value = geode::Mod::get()->getSavedValue<double>(std::string(STYLE_PREFIX) + name, initial);
        return std::clamp(static_cast<float>(value), min, max);
    }

    inline Style loadStyle() {
        auto const& base = defaultStyle();
        return {
            .corners = savedStyle("corners", base.corners, 0.f, 2.f),
            .glow = savedStyle("glow", base.glow, 0.f, 2.f),
            .tint = savedStyle("tint", base.tint, 0.f, 2.f),
            .borders = savedStyle("borders", base.borders, 0.f, 2.f),
            .rowHeight = savedStyle("row-height", base.rowHeight, 21.f, 40.f),
            .textSize = savedStyle("text-size", base.textSize, 0.8f, 1.2f),
            .bounce = savedStyle("bounce", base.bounce, 0.f, 3.f),
            .isSidebarRight = geode::Mod::get()->getSavedValue<bool>(std::string(STYLE_PREFIX) + "sidebar-right", base.isSidebarRight)
        };
    }

    inline Style& activeStyle() {
        static Style style = loadStyle();
        return style;
    }
}

inline Style const& style() { return detail::activeStyle(); }

// reads the saved values again. an open panel also needs rebuild()
inline void reloadStyle() { detail::activeStyle() = detail::loadStyle(); }

}  // namespace afui
