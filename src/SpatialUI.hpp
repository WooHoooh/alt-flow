#pragma once

// The Spatial UI drawing and typography toolkit for Alt Flow.
//
// Shapes, glows, toggles, sliders and small icons are drawn with CCDrawNode primitives, so they
// work the same on Windows, macOS, iOS and both Android ABIs without any shader or extra pass.
// Typography uses the packaged Poppins bitmap fonts (resources/afterflow-*.fnt), with GD's own
// bitmap fonts as a safe fallback if a resource is missing.
//
// All coordinates are in the local space of the CCDrawNode that receives the drawing.

#include "ui_logic.hpp"

#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/include/ccTypes.h>
#include <Geode/cocos/label_nodes/CCLabelBMFont.h>

#include <string>

namespace aa::spatial {

// ---- palette helpers ----

inline cocos2d::ccColor3B hex(int rgb) {
    return cocos2d::ccc3(
        static_cast<unsigned char>((rgb >> 16) & 0xFF),
        static_cast<unsigned char>((rgb >> 8) & 0xFF),
        static_cast<unsigned char>(rgb & 0xFF)
    );
}

inline cocos2d::ccColor4F color(cocos2d::ccColor3B c, float a = 1.f) {
    return cocos2d::ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, clamp01(a));
}

inline cocos2d::ccColor4F white(float a) {
    return cocos2d::ccc4f(1.f, 1.f, 1.f, clamp01(a));
}

inline cocos2d::ccColor3B colorBg() { return hex(kColorBg); }
inline cocos2d::ccColor3B colorSurface() { return hex(kColorSurface); }
inline cocos2d::ccColor3B colorCard() { return hex(kColorCard); }
inline cocos2d::ccColor3B colorAccent() { return hex(kColorAccent); }
inline cocos2d::ccColor3B colorAccentBright() { return hex(kColorAccentBright); }
inline cocos2d::ccColor3B colorText() { return hex(kColorText); }
inline cocos2d::ccColor3B colorMuted() { return hex(kColorMuted); }
inline cocos2d::ccColor3B colorGood() { return hex(kColorGood); }
inline cocos2d::ccColor3B colorTrackOff() { return hex(kColorTrackOff); }
inline cocos2d::ccColor3B colorSlate() { return hex(kColorSlate); }

// ---- rounded shapes ----

// Filled rounded rectangle with an optional border. Corners use 10 segments at a radius of 12px
// or more and 8 segments below that, so the curve stays smooth on a 1px border.
void roundRect(cocos2d::CCDrawNode* d, cocos2d::CCRect const& rect, float radius,
               cocos2d::ccColor4F fill, float border = 0.f,
               cocos2d::ccColor4F edge = {0.f, 0.f, 0.f, 0.f});

// A rounded rectangle whose radius is always half its height (or half its width, if narrower).
inline void pill(cocos2d::CCDrawNode* d, cocos2d::CCRect const& rect, cocos2d::ccColor4F fill,
                 float border = 0.f, cocos2d::ccColor4F edge = {0.f, 0.f, 0.f, 0.f}) {
    float r = std::min(rect.size.width, rect.size.height) * 0.5f;
    roundRect(d, rect, r, fill, border, edge);
}

// Soft glow built from three cheap translucent rounded layers. Draw it BEFORE the solid shape:
// the layers expand outside `rect`, getting fainter with distance. `strength` is around 0..1.
void glow(cocos2d::CCDrawNode* d, cocos2d::CCRect const& rect, float radius,
          cocos2d::ccColor3B tint, float strength);

// ---- controls ----

// A pill toggle. Clears `d`, draws the track, glow and thumb for progress 0 (off) to 1 (on).
// The thumb slides with easeOutCubic, so pass the linear progress and let this ease it.
// Disabled switches are dimmed and have no glow.
void drawSwitch(cocos2d::CCDrawNode* d, cocos2d::CCRect const& track, float progress,
                bool enabled = true);

// A minimalist slider. Clears `d`, then draws a 4px rounded track, teal fill, glow and a circular
// thumb. `track` is the full bar bounds; the bar is centred on track.getMidY() and the thumb
// centres sit thumbRadius inside both ends. progress 0..1 places the thumb. Disabled sliders
// stay in place but use muted slate with no glow.
void drawSlider(cocos2d::CCDrawNode* d, cocos2d::CCRect const& track, float progress,
                bool enabled = true, float thumbRadius = 6.f);

// ---- icons (they draw on top of whatever is already in `d`; they never clear it) ----

void drawResetIcon(cocos2d::CCDrawNode* d, cocos2d::CCSize const& size,
                   cocos2d::ccColor3B tint, float alpha = 1.f);
void drawCloseIcon(cocos2d::CCDrawNode* d, cocos2d::CCSize const& size,
                   cocos2d::ccColor3B tint, float alpha = 1.f);
void drawHelpGlyph(cocos2d::CCDrawNode* d, cocos2d::CCSize const& size,
                   cocos2d::ccColor3B tint, float alpha = 1.f);
void drawCheck(cocos2d::CCDrawNode* d, cocos2d::CCSize const& size,
               cocos2d::ccColor3B tint, float alpha = 1.f);

// ---- typography ----

enum class FontKind { Display, Body };

// At a font size S the rendered cap height is about 0.75*S and one line of a multi-line label
// advances by about 1.45*S. The bitmap fonts are Poppins SemiBold (Display) and Poppins Regular
// (Body), loaded from the packaged resources. If one cannot be loaded, GD's bigFont.fnt (Display)
// or chatFont.fnt (Body) is used instead. Text is expected to be ASCII (the fonts cover 32..126).
cocos2d::CCLabelBMFont* createLabel(std::string const& text, FontKind kind, float fontSize,
                                    cocos2d::ccColor3B colour, float maxWidth = 0.f);

// Native line height of the bitmap font in use (before scaling). Mostly useful for tests/diags.
float fontLineHeight(FontKind kind);

// Visual line advance for a multi-line label at the given font size.
inline float labelLineStep(float fontSize) {
    return fontSize * 1.45f;
}

} // namespace aa::spatial
