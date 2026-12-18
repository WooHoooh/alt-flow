#pragma once

// Pure helpers for the Alt Flow Spatial UI. This header has no Geode or Cocos includes, so the
// geometry, slider maths and easing can be checked on any computer (tests/ui_test.cpp).
//
// All rectangles use the same space as cocos2d nodes: x goes right, y goes up, and a rectangle
// is {origin.x, origin.y, width, height}. Colours are stored as 0xRRGGBB integers.

#include <algorithm>
#include <cmath>

namespace aa::spatial {

// ---- palette: dark spatial modules, teal accents, white and slate text ----
inline constexpr int kColorBg = 0x0B1120;          // main window / deep background
inline constexpr int kColorSurface = 0x0F172A;     // floating surfaces
inline constexpr int kColorCard = 0x1E293B;        // inner cards (rgb 30, 41, 59)
inline constexpr int kColorAccent = 0x2DD4BF;      // teal accent
inline constexpr int kColorAccentBright = 0x5EEAD4; // bright cyan for text and highlights
inline constexpr int kColorText = 0xF8FAFC;        // primary text
inline constexpr int kColorMuted = 0x94A3B8;       // secondary text
inline constexpr int kColorGood = 0x34D399;        // active / success state
inline constexpr int kColorTrackOff = 0x334155;    // switch and slider track behind the fill
inline constexpr int kColorSlate = 0x64748B;       // off thumb and disabled marks

inline constexpr float kPi = 3.14159265358979323846f;

inline float clamp01(float value) {
    return std::clamp(value, 0.f, 1.f);
}

inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// ---- rounded rectangles ----

// Signed distance to a rounded rectangle centred on the origin. Negative inside, zero on the
// border and positive outside. `radius` is clamped to the shorter half side.
inline float roundedRectSdf(float px, float py, float halfW, float halfH, float radius) {
    halfW = std::max(halfW, 0.f);
    halfH = std::max(halfH, 0.f);
    float r = std::clamp(radius, 0.f, std::min(halfW, halfH));
    float qx = std::abs(px) - (halfW - r);
    float qy = std::abs(py) - (halfH - r);
    float outsideX = std::max(qx, 0.f);
    float outsideY = std::max(qy, 0.f);
    float outside = std::sqrt(outsideX * outsideX + outsideY * outsideY);
    float inside = std::min(std::max(qx, qy), 0.f);
    return outside + inside - r;
}

// True when the point (px, py) is inside the rounded rectangle {x, y, w, h}. A point exactly on
// the border counts as inside. Degenerate rectangles contain nothing.
inline bool roundedRectContains(float x, float y, float w, float h, float radius, float px, float py) {
    if (!(w > 0.f) || !(h > 0.f)) return false;
    float halfW = w * 0.5f;
    float halfH = h * 0.5f;
    float localX = (px - x) - halfW;
    float localY = (py - y) - halfH;
    return roundedRectSdf(localX, localY, halfW, halfH, radius) <= 0.f;
}

// ---- sliders ----

// Where a value sits in its range, from 0 at `min` to 1 at `max`.
inline float sliderFraction(int value, int min, int max) {
    if (max <= min) return 0.f;
    float t = static_cast<float>(value - min) / static_cast<float>(max - min);
    return clamp01(t);
}

// Map a pointer x on a slider bar to the nearest valid stepped value. The thumb itself travels
// between the two ends of the track, so any x beyond them clamps to the end value. Reversed end
// points are accepted. `step` <= 0 behaves as 1, and values never pass `min` or `max`.
inline int sliderValueAt(float x, float trackStartX, float trackEndX, int min, int max, int step) {
    if (max <= min) return min;
    float left = std::min(trackStartX, trackEndX);
    float right = std::max(trackStartX, trackEndX);
    float fraction = 0.f;
    if (!(right - left > 0.0001f) || x <= left) fraction = 0.f;
    else if (x >= right) fraction = 1.f;
    else fraction = (x - left) / (right - left);
    fraction = clamp01(fraction);

    if (step <= 0) step = 1;
    int span = max - min;
    int steps = span / step; // complete steps that still fit in the range
    if (steps <= 0) return min;
    long rounded = std::lround(static_cast<double>(fraction) * static_cast<double>(steps));
    int index = static_cast<int>(std::clamp<long>(rounded, 0, steps));
    return min + index * step;
}

// Position of the thumb centre between two end centres. Works when the ends are reversed too.
inline float sliderThumbX(float startCenterX, float endCenterX, float fraction) {
    return lerp(startCenterX, endCenterX, clamp01(fraction));
}

// ---- easing ----

// Fast start, gentle stop. Used for the sliding switch thumb and other short UI moves.
inline float easeOutCubic(float t) {
    t = clamp01(t);
    float inv = 1.f - t;
    return 1.f - inv * inv * inv;
}

// A small overshoot past the end before settling. At t=0 it returns 0 and at t=1 it returns 1;
// between those points it can pass 1, which gives the thumb a soft spring feel.
inline float easeOutBack(float t, float overshoot = 1.2f) {
    t = clamp01(t);
    float c3 = overshoot + 1.f;
    float inv = t - 1.f;
    return 1.f + c3 * inv * inv * inv + overshoot * inv * inv;
}

} // namespace aa::spatial
