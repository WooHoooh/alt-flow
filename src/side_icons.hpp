// Alt Flow sidebar icons: pure vector shapes on one 16 x 16 grid, shared stroke width and
// round caps and joins. Each icon is a signed distance function (negative inside the ink).
// The panel rasterises the shapes at the screen's real pixel size with analytic coverage
// (plus 2 x 2 sub-samples), so the edges stay smooth and the icons stay sharp at every panel
// size, window size and DPI. Nothing here depends on Geode, so tests can render it too.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace aa::icons {

constexpr int kCount = 7;
constexpr float kGridHalf = 8.f; // the icon grid runs from -8 to 8 around its centre
constexpr float kStroke = 1.7f;  // one stroke width for every icon, in grid units
constexpr float kBox = 17.6f;    // the raster box, with room for the stroke and the AA edge

namespace detail {

struct P {
    float x, y;
};

inline float len(float x, float y) { return std::sqrt(x * x + y * y); }

// distance to a line segment
inline float seg(P p, P a, P b) {
    float pax = p.x - a.x, pay = p.y - a.y, bax = b.x - a.x, bay = b.y - a.y;
    float h = std::clamp((pax * bax + pay * bay) / std::max(1e-6f, bax * bax + bay * bay), 0.f, 1.f);
    return len(pax - bax * h, pay - bay * h);
}

// rounded box, negative inside
inline float roundBox(P p, P c, float hx, float hy, float r) {
    float qx = std::abs(p.x - c.x) - (hx - r), qy = std::abs(p.y - c.y) - (hy - r);
    return len(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r;
}

// a chain of line segments with round caps and round joins; hw is the stroke half-width
inline float stroke(P p, std::initializer_list<P> pts, float hw) {
    float d = 1e9f;
    P prev{};
    bool first = true;
    for (P q : pts) {
        if (!first) d = std::min(d, seg(p, prev, q) - hw);
        prev = q;
        first = false;
    }
    return d;
}

inline float strokePath(P p, P const* pts, int n, float hw) {
    float d = 1e9f;
    for (int i = 0; i + 1 < n; ++i) d = std::min(d, seg(p, pts[i], pts[i + 1]) - hw);
    return d;
}

inline float ring(P p, P c, float R, float r) { return std::abs(len(p.x - c.x, p.y - c.y) - R) - r; }
inline float disc(P p, P c, float R) { return len(p.x - c.x, p.y - c.y) - R; }

} // namespace detail

// signed distance to one icon's ink, in grid units
inline float distance(int icon, float x, float y) {
    using namespace detail;
    P p{x, y};
    constexpr float r = kStroke * .5f;
    switch (icon) {
        case 0: { // Live: a terminal prompt chevron and a cursor line, no box
            float d = stroke(p, {{-6.6f, 5.2f}, {-2.0f, 0.f}, {-6.6f, -5.2f}}, r);
            d = std::min(d, stroke(p, {{0.8f, -5.2f}, {6.6f, -5.2f}}, r));
            return d;
        }
        case 1: { // Speed: a stopwatch with a crown, one hand and a hub
            float d = ring(p, {0.f, -0.9f}, 5.1f, r);
            d = std::min(d, stroke(p, {{-2.2f, 6.2f}, {2.2f, 6.2f}}, r));
            d = std::min(d, stroke(p, {{0.f, 4.2f}, {0.f, 6.2f}}, r));
            d = std::min(d, stroke(p, {{0.f, -0.9f}, {2.5f, 1.4f}}, r));
            d = std::min(d, disc(p, {0.f, -0.9f}, 1.05f));
            return d;
        }
        case 2: { // Modes: three sliders, each with a thick pill handle and a clean gap in the rail
            float d = 1e9f;
            constexpr float y[3] = {4.5f, 0.f, -4.5f};
            constexpr float kx[3] = {-1.8f, 2.2f, -0.6f};
            for (int i = 0; i < 3; ++i) {
                P k{kx[i], y[i]};
                float rail = seg(p, {-7.0f, y[i]}, {7.0f, y[i]}) - r;
                float gap = 2.55f - len(p.x - k.x, p.y - k.y); // cuts the rail around the handle
                d = std::min(d, std::max(rail, gap));
                d = std::min(d, roundBox(p, k, 1.25f, 2.7f, 1.25f));
            }
            return d;
        }
        case 3: { // Wave: a rising zigzag arrow
            float d = stroke(p, {{-6.2f, -5.6f}, {-2.0f, -0.8f}, {1.0f, -3.9f}, {6.2f, 5.6f}}, r);
            d = std::min(d, stroke(p, {{2.8f, 5.6f}, {6.2f, 5.6f}, {6.2f, 2.2f}}, r));
            return d;
        }
        case 4: { // Saved: a bookmark ribbon with rounded top corners and a bottom notch
            P pts[18];
            int n = 0;
            constexpr float x = 5.2f, top = 6.4f, bot = -6.6f, rad = 1.9f, peakY = -1.4f;
            pts[n++] = {-x, bot};
            pts[n++] = {-x, top - rad};
            for (int i = 1; i <= 4; ++i) {
                float a = 3.14159265f - i * (1.5707963f / 4.f);
                pts[n++] = {-x + rad + std::cos(a) * rad, top - rad + std::sin(a) * rad};
            }
            pts[n++] = {x - rad, top};
            for (int i = 1; i <= 4; ++i) {
                float a = 1.5707963f - i * (1.5707963f / 4.f);
                pts[n++] = {x - rad + std::cos(a) * rad, top - rad + std::sin(a) * rad};
            }
            pts[n++] = {x, bot};
            pts[n++] = {0.f, peakY};
            pts[n++] = {-x, bot};
            return strokePath(p, pts, n, r);
        }
        case 5: { // Stats: a baseline and three rounded bars of rising height
            float d = stroke(p, {{-6.4f, -5.2f}, {6.4f, -5.2f}}, r);
            d = std::min(d, roundBox(p, {-4.1f, -2.3f}, 1.6f, 3.0f, 1.2f));
            d = std::min(d, roundBox(p, {0.f, -0.7f}, 1.6f, 4.6f, 1.2f));
            d = std::min(d, roundBox(p, {4.1f, 0.45f}, 1.6f, 5.75f, 1.2f));
            return d;
        }
        default: { // Winter: a six-arm snowflake, two branches on every arm, and a small hub
            float d = disc(p, {0.f, 0.f}, 1.1f);
            constexpr float c = .61566f, s = .78801f; // cos and sin of 52 degrees
            for (int i = 0; i < 3; ++i) {
                float a = i * 1.0471976f;
                P u{std::cos(a), std::sin(a)};
                d = std::min(d, stroke(p, {{-u.x * 7.f, -u.y * 7.f}, {u.x * 7.f, u.y * 7.f}}, r));
                for (float sgn : {-1.f, 1.f}) {
                    P b{u.x * 7.f * .60f * sgn, u.y * 7.f * .60f * sgn};
                    P out{u.x * sgn, u.y * sgn};
                    P perp{-out.y, out.x};
                    for (float side : {-1.f, 1.f}) {
                        P tip{b.x + out.x * 2.45f * c + perp.x * 2.45f * s * side,
                              b.y + out.y * 2.45f * c + perp.y * 2.45f * s * side};
                        d = std::min(d, stroke(p, {b, tip}, r));
                    }
                }
            }
            return d;
        }
    }
}

// The smallest power-of-two texture that holds the icon at this many pixels per grid unit.
inline int textureSize(float pixelsPerGridUnit) {
    float need = kBox * pixelsPerGridUnit;
    int n = 32;
    while (n < need && n < 512) n <<= 1;
    return n;
}

// Fills an RGBA buffer (size x size, top row first): white with the anti-aliased coverage in
// alpha, so a CCSprite can tint it to any ink colour.
inline void rasterize(int icon, int size, std::uint8_t* rgba) {
    constexpr int kSub = 2;
    float gridPerPx = kBox / static_cast<float>(size);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float cover = 0.f;
            for (int sy = 0; sy < kSub; ++sy) {
                for (int sx = 0; sx < kSub; ++sx) {
                    float gx = ((x + (sx + .5f) / kSub) / size - .5f) * kBox;
                    float gy = (.5f - (y + (sy + .5f) / kSub) / size) * kBox;
                    cover += std::clamp(.5f - distance(icon, gx, gy) / gridPerPx, 0.f, 1.f);
                }
            }
            cover /= kSub * kSub;
            auto* px = rgba + (static_cast<size_t>(y) * size + x) * 4;
            px[0] = 255;
            px[1] = 255;
            px[2] = 255;
            px[3] = static_cast<std::uint8_t>(std::lround(std::clamp(cover, 0.f, 1.f) * 255.f));
        }
    }
}

} // namespace aa::icons
