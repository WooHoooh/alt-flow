// Alt Flow control panel: a violet glass card with a soft violet glowing rim, a left
// sidebar of icon pages and a big page title, drawn with plain cocos nodes inside a Geode popup,
// so it works the same with a mouse or a finger. Opened from the pause menu (or F5 on PC). Four
// themes, picked below the page: classic (flat and solid), frosted glass (translucent surfaces
// over a GPU blur of the paused game), liquid glass (the same blur, bent through a refractive
// lens at every rim) and Christmas Wonderland (the same glass in emerald and champagne gold,
// with a garland, ornaments, fairy lights and interactive snowfall, plus a Winter page for the
// snow settings). Bundled Inter bitmap fonts, nothing borrowed from another mod.

#include "shared.hpp"
#include "LiquidGlassPanel.hpp"
#include "ChristmasSnow.hpp"
#include "ChristmasTheme.hpp"
#include "SnowParticle.hpp"
#include "theme_logic.hpp"
#include "side_icons.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/cocos/textures/CCTexture2D.h>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/Popup.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

using T = aa::TextId;

// ---- layout, in panel units (the card is scaled to fit the screen) ----
constexpr float W = 472.f, H = 312.f, PAD = 16.f;
constexpr float HEAD = 54.f, FOOT = 27.f;
constexpr float CX = 84.f;                       // content column, right of the sidebar
constexpr float CW = W - CX - PAD;               // content width
constexpr float SIDE_X = 10.f, SIDE_W = 64.f;    // page list on the left
constexpr float TOP = 220.f;                     // top of the page content
constexpr float PAGE_HEAD = H - 68.f;            // small page label and its action pills
constexpr float kGripX = 276.f; // the drag dots in the header
constexpr float GAP = 12.f;
constexpr float kColW = (CW - GAP) / 2;

// The build that is running. A phone cannot tell a new mod file from an old one any other way, so the
// Live page shows this under the tabs when it has no level profile to show.
template <class T>
std::string versionOf(T const& mod) {
    if constexpr (requires { mod.getVersion().toVString(); }) return mod.getVersion().toVString();
    else if constexpr (requires { mod.getVersion().toString(); }) return mod.getVersion().toString();
    else return "";
}

std::string runningVersion() { return versionOf(*Mod::get()); }

constexpr char const* kModes[] = {"cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"};
constexpr aa::TextId kModeIds[] = {T::ModeCube, T::ModeShip, T::ModeBall, T::ModeUfo, T::ModeWave, T::ModeRobot, T::ModeSpider, T::ModeSwing};
constexpr aa::TextId kTabIds[] = {T::TabLive, T::TabSpeed, T::TabModes, T::TabWave, T::TabSaved, T::TabStats, T::TabWinter};
constexpr int kTabCount = 6;          // Classic, Frosted and Liquid
constexpr int kTabCountChristmas = 7; // ...plus the Winter page of the Christmas theme

aa::Lang g_lang = aa::Lang::English; // the picked language; loaded again on every rebuild
char const* tr(aa::TextId id) { return aa::text(g_lang, id); }

struct Stepper {
    char const* key;
    aa::TextId name;
    int min, max, step;
    char const* unit;
};

// ---- colors: one palette, violet to match the logo ----
ccColor3B hex(int rgb) {
    return ccc3((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}

ccColor4F c4(ccColor3B c, float a = 1.f) {
    return ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, a);
}

bool isChristmasTheme();

// Classic, Frosted and Liquid keep the violet of the logo, on the Afterflow-style layout.
// Christmas swaps in deep emerald, champagne gold and snow white from the shared Christmas palette.
ccColor3B cBg() { return hex(isChristmasTheme() ? aa::xmas::kBg : 0x13101C); }                 // the card
ccColor3B cCard() { return hex(isChristmasTheme() ? aa::xmas::kCard : 0x1B1829); }             // rows and tiles on the card
ccColor3B cInset() { return hex(isChristmasTheme() ? aa::xmas::kInset : 0x262238); }           // controls sitting on a row
ccColor3B cAccent() { return hex(isChristmasTheme() ? aa::xmas::kGold : 0x8B5CF6); }           // violet, or champagne gold
ccColor3B cAccentSoft() { return hex(isChristmasTheme() ? aa::xmas::kGoldSoft : 0xB9A4FF); }   // accent for text and icons on dark
ccColor3B cText() { return hex(isChristmasTheme() ? aa::xmas::kSnow : 0xF4F2FB); }
ccColor3B cSub() { return hex(isChristmasTheme() ? aa::xmas::kSub : 0xB0AAC8); }
ccColor3B cMute() { return hex(isChristmasTheme() ? aa::xmas::kMute : 0x8E89AB); }
ccColor3B cGood() { return hex(isChristmasTheme() ? aa::xmas::kGood : 0x34D399); }             // the assist has the button
ccColor3B cInk() { return isChristmasTheme() ? hex(aa::xmas::kInk) : ccc3(255, 255, 255); }    // text and knobs on an accent fill

ccColor4F hairline(float a) {
    return ccc4f(1.f, 1.f, 1.f, a);
}

// ---- themes: classic is the flat card; frosted and liquid run the GPU glass pipeline;
// christmas is the seasonal theme drawn on that same glass (liquid or frosted), with its own
// palette, lights, decorations and snow. The choice is saved in the mod's saved values (not
// Geode settings), so it comes back after a restart. It stays global: it describes the panel,
// not how a level is played. ----
aa::Theme g_theme = aa::Theme::Classic;
aa::ChristmasGlass g_xmasGlass = aa::ChristmasGlass::Liquid;

bool isChristmasTheme() { return aa::isChristmasTheme(g_theme); }
bool isGlass() { return aa::isGlassTheme(g_theme); }
bool isFrosted() { return g_theme == aa::Theme::Frosted || (g_theme == aa::Theme::Christmas && g_xmasGlass == aa::ChristmasGlass::Frosted); }
bool isLiquid() { return g_theme == aa::Theme::Liquid || (g_theme == aa::Theme::Christmas && g_xmasGlass == aa::ChristmasGlass::Liquid); }

void loadSavedTheme() {
    g_theme = aa::themeFromSaved(Mod::get()->getSavedValue<std::string>("theme", "classic"));
    g_xmasGlass = aa::christmasGlassFromKey(Mod::get()->getSavedValue<std::string>("christmas-glass", aa::kChristmasGlassDefault));
}

void saveTheme(aa::Theme theme) {
    g_theme = theme;
    Mod::get()->setSavedValue<std::string>("theme", aa::themeKey(theme));
}

// The glass look under the Christmas styling ("liquid" or "frosted").
void saveChristmasGlass(aa::ChristmasGlass glass) {
    g_xmasGlass = glass;
    Mod::get()->setSavedValue<std::string>("christmas-glass", aa::christmasGlassKey(glass));
}

// On glass the rows are thin white washes, so the paused game shows through them. Liquid keeps
// its original washes; frosted is a little fuller so the blur reads as a soft frosted pane.
ccColor4F surfaceCard() { return isFrosted() ? hairline(.12f) : isLiquid() ? hairline(.09f) : c4(cCard()); }
ccColor4F surfaceInset() { return isFrosted() ? hairline(.16f) : isLiquid() ? hairline(.13f) : c4(cInset()); }

// ---- settings ----
Mod* mod() {
    return Mod::get();
}

bool flag(char const* key) {
    return mod()->getSettingValue<bool>(key);
}

int num(char const* key) {
    return static_cast<int>(mod()->getSettingValue<int64_t>(key));
}

bool isMobile() {
#ifdef GEODE_IS_MOBILE
    return true;
#else
    return false;
#endif
}

// ---- Christmas settings: saved values, so they persist without adding to Geode's settings
// screen and without becoming part of a level profile ----
aa::snow::SnowSettings loadSnowSettings() {
    auto* m = mod();
    aa::snow::SnowSettings s;
    s.enabled = m->getSavedValue<bool>("snow-enabled", true);
    s.preset = aa::snow::snowPresetFromKey(m->getSavedValue<std::string>("snow-preset", aa::snow::kSnowDefaultPreset));
    s.density = static_cast<int>(m->getSavedValue<double>("snow-density", 70.0));
    s.speed = static_cast<int>(m->getSavedValue<double>("snow-speed", 100.0));
    s.wind = static_cast<int>(m->getSavedValue<double>("snow-wind", 60.0));
    s.size = static_cast<int>(m->getSavedValue<double>("snow-size", 100.0));
    s.opacity = static_cast<int>(m->getSavedValue<double>("snow-opacity", 100.0));
    s.quality = aa::snow::qualityFromKey(m->getSavedValue<std::string>("snow-quality", aa::snow::qualityKey(aa::snow::kDefaultQuality)));
    s.animate = m->getSavedValue<bool>("snow-motion", true);
    return aa::snow::clampSnowSettings(s);
}

bool snowLights() { return mod()->getSavedValue<bool>("snow-lights", true); }
bool snowDecor() { return mod()->getSavedValue<bool>("snow-decor", true); }

// ---- text: bundled Inter bitmap fonts, sized by line height so the look doesn't depend on a font's metrics ----
enum class FontKind { Display, Body };

char const* fontFile(FontKind kind) {
    return aa::fontFor(g_lang, kind == FontKind::Display);
}

float lineHeightOf(FontKind kind) {
    static float cache[aa::kLangCount][2] = {};
    int lang = static_cast<int>(g_lang);
    int slot = kind == FontKind::Display ? 0 : 1;
    if (lang < 0 || lang >= aa::kLangCount) lang = 0;
    float& h = cache[lang][slot];
    if (h <= 0.f) {
        if (auto probe = CCLabelBMFont::create("Ag", fontFile(kind))) h = probe->getContentSize().height;
        if (h <= 1.f) h = 40.f; // never divide by nothing
    }
    return h;
}

std::string titleCase(std::string s) {
    if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}

// ---- shapes ----

// corner radii in order top-right, top-left, bottom-left, bottom-right
void roundRect(CCDrawNode* d, CCRect r, std::array<float, 4> rad, ccColor4F fill, float border = 0.f, ccColor4F edge = {0, 0, 0, 0}) {
    if (r.size.width <= 0.f || r.size.height <= 0.f) return;
    for (auto& x : rad) x = std::min({x, r.size.width / 2, r.size.height / 2});
    CCPoint corners[4] = {
        {r.getMaxX() - rad[0], r.getMaxY() - rad[0]}, {r.getMinX() + rad[1], r.getMaxY() - rad[1]},
        {r.getMinX() + rad[2], r.getMinY() + rad[2]}, {r.getMaxX() - rad[3], r.getMinY() + rad[3]},
    };
    constexpr int seg = 6;
    CCPoint pts[4 * (seg + 1)];
    int n = 0;
    // A corner can land on the point before it (a pill whose width is its height), so skip
    // repeated points. Zero-length edges make some GPUs draw a thin spike.
    auto push = [&](CCPoint p) {
        if (n > 0) {
            float dx = pts[n - 1].x - p.x, dy = pts[n - 1].y - p.y;
            if (dx * dx + dy * dy < 1e-8f) return;
        }
        pts[n++] = p;
    };
    for (int c = 0; c < 4; ++c) {
        if (rad[c] <= 0.f) {
            push(corners[c]);
            continue;
        }
        for (int i = 0; i <= seg; ++i) {
            float a = (c + i / static_cast<float>(seg)) * 1.5707963f;
            push(corners[c] + CCPoint{std::cos(a), std::sin(a)} * rad[c]);
        }
    }
    if (n > 1) {
        float dx = pts[n - 1].x - pts[0].x, dy = pts[n - 1].y - pts[0].y;
        if (dx * dx + dy * dy < 1e-8f) --n;
    }
    if (n >= 3) d->drawPolygon(pts, n, fill, border, border > 0.f ? edge : fill);
}

void roundRect(CCDrawNode* d, CCRect r, float rad, ccColor4F fill, float border = 0.f, ccColor4F edge = {0, 0, 0, 0}) {
    roundRect(d, r, {rad, rad, rad, rad}, fill, border, edge);
}

ccColor4F mix4(ccColor3B a, ccColor3B b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return ccc4f((a.r + (b.r - a.r) * t) / 255.f, (a.g + (b.g - a.g) * t) / 255.f,
                 (a.b + (b.b - a.b) * t) / 255.f, 1.f);
}

// A rounded border that runs from the left colour to the right colour, with an outer glow
// when the line is wide and faint. The glow passes behind the card make it look lit from both
// sides: violet to lilac, or gold in the Christmas theme.
void gradientRing(CCDrawNode* d, CCRect r, float rad, float width, float alpha, ccColor3B left, ccColor3B right) {
    if (!d || r.size.width <= 0.f || r.size.height <= 0.f || width <= 0.f) return;
    rad = std::min({rad, r.size.width / 2, r.size.height / 2});
    constexpr int seg = 8;
    CCPoint corners[4] = {
        {r.getMaxX() - rad, r.getMaxY() - rad}, {r.getMinX() + rad, r.getMaxY() - rad},
        {r.getMinX() + rad, r.getMinY() + rad}, {r.getMaxX() - rad, r.getMinY() + rad},
    };
    CCPoint pts[4 * (seg + 1)];
    int n = 0;
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i <= seg; ++i) {
            float a = (c + i / static_cast<float>(seg)) * 1.5707963f;
            pts[n++] = corners[c] + CCPoint{std::cos(a), std::sin(a)} * rad;
        }
    }
    for (int i = 0; i < n; ++i) {
        CCPoint a = pts[i], b = pts[(i + 1) % n];
        auto col = mix4(left, right, ((a.x + b.x) * .5f - r.getMinX()) / r.size.width);
        col.a = alpha;
        d->drawSegment(a, b, width, col);
        if (width <= 1.7f) { // round the joins of the crisp line only
            auto join = mix4(left, right, (a.x - r.getMinX()) / r.size.width);
            join.a = alpha * .5f;
            d->drawCircle(a, width * .5f, join, 0, {0, 0, 0, 0}, 8);
        }
    }
}

// One pill from a plain quad and two round caps. A long rounded outline can draw a thin
// sliver at its right end on some GPUs, so the small slider parts are built from primitives.
void pill(CCDrawNode* d, float x, float y, float w, float h, ccColor4F c) {
    if (w <= 0.f || h <= 0.f) return;
    if (w <= h) {
        d->drawCircle({x + w / 2.f, y + h / 2.f}, w / 2.f, c, 0, {0, 0, 0, 0}, 14);
        return;
    }
    float r = h / 2.f;
    CCPoint quad[4] = {{x + r, y}, {x + w - r, y}, {x + w - r, y + h}, {x + r, y + h}};
    d->drawPolygon(quad, 4, c, 0, c);
    d->drawCircle({x + r, y + r}, r, c, 0, {0, 0, 0, 0}, 14);
    d->drawCircle({x + w - r, y + r}, r, c, 0, {0, 0, 0, 0}, 14);
}

// The slider in a value capsule: the value text sits on the upper line (with the - and + on
// either side) and a slim rail runs under it. The rail is filled from the accent to its soft
// tint up to the value, with a small white pill thumb at the value, like the Afterflow sliders.
void valueSlider(CCDrawNode* d, CCRect cap, float fill, ccColor3B from, ccColor3B to) {
    fill = std::clamp(fill, 0.f, 1.f);
    constexpr float inset = 10.f, railH = 2.4f, thumbW = 3.2f, thumbH = 6.2f;
    CCRect rail{cap.getMinX() + inset, cap.getMinY() + 2.6f, cap.size.width - 2 * inset, railH};
    if (rail.size.width <= railH) return;
    float cy = rail.getMidY();
    pill(d, rail.getMinX(), rail.getMinY(), rail.size.width, railH, ccc4f(1.f, 1.f, 1.f, .13f));
    float tx = rail.getMinX() + thumbW / 2 + (rail.size.width - thumbW) * fill;
    float x0 = rail.getMinX(), span = tx - x0;
    if (span > 0.f) {
        if (span <= railH) {
            d->drawCircle({x0 + span / 2, cy}, span / 2, mix4(from, to, 0.f), 0, {0, 0, 0, 0}, 10);
        } else {
            float r = railH / 2;
            d->drawCircle({x0 + r, cy}, r, mix4(from, to, 0.f), 0, {0, 0, 0, 0}, 14);
            for (float x = x0 + r; x < tx - r - .01f;) {
                float xe = std::min(tx - r, x + 2.f);
                auto col = mix4(from, to, ((x + xe) * .5f - x0) / rail.size.width);
                CCPoint quad[4] = {{x, rail.getMinY()}, {xe, rail.getMinY()}, {xe, rail.getMaxY()}, {x, rail.getMaxY()}};
                d->drawPolygon(quad, 4, col, 0, col);
                x = xe;
            }
            d->drawCircle({tx - r, cy}, r, mix4(from, to, span / rail.size.width), 0, {0, 0, 0, 0}, 14);
        }
    }
    pill(d, tx - thumbW / 2, cy - thumbH / 2 - .35f, thumbW, thumbH, ccc4f(0, 0, 0, .30f));
    pill(d, tx - thumbW / 2, cy - thumbH / 2, thumbW, thumbH, ccc4f(1.f, 1.f, 1.f, .98f));
}

// One sidebar icon as a crisp sprite: the vector shapes in side_icons.hpp (one 16 x 16 grid,
// one stroke width, round caps and joins) are rasterised at the screen's real pixel size with
// smooth anti-aliased edges, then tinted to the ink colour. Nothing is stretched from a fixed
// bitmap, so the icons stay sharp at every panel size, window size and DPI.
CCSprite* sideIconSprite(int icon, float halfUnits, float pixelsPerUnit, ccColor4F ink) {
    float unitsPerGrid = halfUnits / aa::icons::kGridHalf;
    int size = aa::icons::textureSize(pixelsPerUnit * unitsPerGrid);
    std::vector<std::uint8_t> px(static_cast<size_t>(size) * static_cast<size_t>(size) * 4);
    aa::icons::rasterize(icon, size, px.data());
    auto* tex = new CCTexture2D();
    if (!tex->initWithData(px.data(), kCCTexture2DPixelFormat_RGBA8888, static_cast<unsigned int>(size),
                           static_cast<unsigned int>(size), CCSize{static_cast<float>(size), static_cast<float>(size)})) {
        tex->release();
        return nullptr;
    }
    tex->setAntiAliasTexParameters();
    auto* sp = CCSprite::createWithTexture(tex);
    tex->release(); // the sprite keeps the texture alive
    if (!sp) return nullptr;
    sp->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
    sp->setScale(unitsPerGrid * aa::icons::kBox / static_cast<float>(size));
    sp->setOpacity(static_cast<GLubyte>(std::clamp(ink.a, 0.f, 1.f) * 255.f + .5f));
    return sp;
}

// One translucent surface. Glass sends it through the lens shader; classic draws the same
// rounded polygon as before. Solid fills (an accent pill, a switch that is on) stay flat.
// A translucent surface gets a thin light border by default.
void surface(CCDrawNode* d, CCRect r, float rad, ccColor4F fill, float border = 0.f,
             ccColor4F edge = {0, 0, 0, 0}, float floor = -1.f) {
    if (border <= 0.f && fill.a > .001f && fill.a < .95f) {
        border = 1.f;
        edge = hairline(isGlass() ? (isFrosted() ? .18f : .13f) : .085f);
    }
    if (isGlass() && fill.a > .001f && fill.a < .95f) {
        if (auto* glass = aa::LiquidGlassPanel::attach(d)) {
            // Every surface carries a little of the panel accent, so glass reads as one material.
            auto accent = cAccentSoft();
            ccColor4F tint = fill;
            tint.r += (accent.r / 255.f - tint.r) * .18f;
            tint.g += (accent.g / 255.f - tint.g) * .18f;
            tint.b += (accent.b / 255.f - tint.b) * .18f;
            glass->add(r, rad, tint, border > 0.f ? edge : ccColor4F{0, 0, 0, 0}, floor);
            return;
        }
    }
    roundRect(d, r, rad, fill, border, edge);
}

// an on/off switch: a pill with a knob
void drawSwitch(CCDrawNode* d, CCRect track, bool on) {
    float h = track.size.height;
    if (on) surface(d, track, h / 2, c4(cAccent(), .92f), 1.f, c4(cAccentSoft(), .55f));
    else surface(d, track, h / 2, surfaceInset(), 1.f, hairline(.10f));
    CCPoint knob{on ? track.getMaxX() - h / 2 : track.getMinX() + h / 2, track.getMidY()};
    d->drawCircle({knob.x, knob.y - .6f}, h / 2 - 2.f, ccc4f(0, 0, 0, .28f), 0, {0, 0, 0, 0}, 16);
    d->drawCircle(knob, h / 2 - 2.2f, on ? c4(cInk(), .97f) : ccc4f(1.f, 1.f, 1.f, .97f), 0, {0, 0, 0, 0}, 16);
}

// a tiny picture of the wave's trail: dir 0 level, 1 climbing, -1 falling; the tilt is the Angle setting
void drawTrail(CCDrawNode* d, CCPoint center, float width, int dir, float angleDeg, ccColor4F color, float maxHeight = 38.f) {
    constexpr int cycles = 3;
    float slope = std::tan(angleDeg * 3.14159265f / 180.f);
    float hold = std::clamp(.5f + .5f * dir * slope, .15f, .85f);
    float cw = width / cycles;
    CCPoint pts[2 * cycles + 1];
    pts[0] = CCPoint(0.f, 0.f);
    float x = 0.f, y = 0.f, lo = 0.f, hi = 0.f;
    for (int c = 0; c < cycles; ++c) {
        x += cw * hold, y += cw * hold;
        pts[2 * c + 1] = CCPoint(x, y);
        x += cw * (1.f - hold), y -= cw * (1.f - hold);
        pts[2 * c + 2] = CCPoint(x, y);
    }
    for (auto const& q : pts) lo = std::min(lo, q.y), hi = std::max(hi, q.y);
    float fit = std::min(1.f, maxHeight / std::max(1.f, hi - lo)); // keep steep ones inside the tile, same angle
    CCPoint mid{x / 2, (lo + hi) / 2};
    for (int i = 0; i < 2 * cycles; ++i) {
        d->drawSegment(center + (pts[i] - mid) * fit, center + (pts[i + 1] - mid) * fit, .9f, color);
    }
    d->drawCircle(center + (pts[2 * cycles] - mid) * fit, 2.2f, color, 0, {0, 0, 0, 0}, 10);
}

CCRect grow(CCRect r, float by) {
    return {r.origin.x - by, r.origin.y - by, r.size.width + 2 * by, r.size.height + 2 * by};
}

CCRect join(CCRect a, CCRect b) {
    float x0 = std::min(a.getMinX(), b.getMinX()), y0 = std::min(a.getMinY(), b.getMinY());
    return {x0, y0, std::max(a.getMaxX(), b.getMaxX()) - x0, std::max(a.getMaxY(), b.getMaxY()) - y0};
}

// ---- where things sit, shared by the drawing and the tutorial spotlight ----
CCRect closeRect() { return {W - PAD - 28, H - HEAD / 2 - 14, 28, 28}; }
CCRect masterRect() { return {closeRect().getMinX() - 8 - 68, H - HEAD / 2 - 10, 68, 20}; } // the status pill
CCRect helpRect() { return {masterRect().getMinX() - 6 - 20, H - HEAD / 2 - 10, 20, 20}; }
CCRect resetPosRect() { return {helpRect().getMinX() - 6 - 20, H - HEAD / 2 - 10, 20, 20}; }
CCRect gripRect() { return {kGripX - 6, H - HEAD / 2 - 8, 12, 16}; }
int tabCount() { return isChristmasTheme() ? kTabCountChristmas : kTabCount; }
float sideSlot() { int c = std::max(1, tabCount()); return std::min(45.f, (H - HEAD - 16.f) / c); }
CCRect sideItemRect(int i) { float s = sideSlot(); return {SIDE_X, H - HEAD - 8.f - s * (i + 1), SIDE_W, s}; }
CCRect sideRect() { float s = sideSlot(); return {SIDE_X, H - HEAD - 8.f - s * tabCount(), SIDE_W, s * tabCount()}; }
CCRect tabsRect() { return sideRect(); } // the whole page list, for the tour
float tabCenterY(int tab) { return sideItemRect(tab).getMidY(); }
// The theme row sits just above the footer, so the page area stays clear.
CCRect themeRowRect() { return {CX, 30, CW, 18}; }
// The Winter page: seven compact rows (19 high, 4 apart) fill the content area exactly.
CCRect winterRowRect(int row) { return {CX, TOP - 19.f - row * 23.f, CW, 19}; }
CCRect winterHalfRect(int row, int col) {
    CCRect r = winterRowRect(row);
    float w = (r.size.width - GAP) / 2;
    return {r.getMinX() + col * (w + GAP), r.getMinY(), w, r.size.height};
}
CCRect statusCardRect() { return {CX, 86, 150, TOP - 86}; }
CCRect showCpsRect() { return {CX, 56, 150, 24}; }
CCRect activityRect() { return {CX + 160, 56, CW - 160, TOP - 56}; }
CCRect speedRow(int col, int i) { return {CX + col * (kColW + GAP), TOP - 25 - 29.f * i, kColW, 25}; }
CCRect tileRect(int i) {
    float w = (CW - 24) / 4, h = 72;
    return {CX + (i % 4) * (w + 8), TOP - h - (i / 4) * (h + 8), w, h};
}
CCRect controlRowRect() { return {CX, TOP - 24, CW, 24}; }
CCRect pathTileRect(int i) {
    float w = (CW - 16) / 3, h = 66;
    return {CX + i * (w + 8), TOP - 24 - 8 - h, w, h};
}
CCRect angleRowRect() { return {CX, TOP - 24 - 8 - 66 - 8 - 24, CW, 24}; }
CCRect savedRowRect(int i) { return {CX, TOP - 24 - 27.f * i, CW, 24}; }
// The Stats page: two columns of compact cards, four rows, filling the same page area.
CCRect statsCardRect(int i) {
    constexpr float gap = 4.f, h = 37.f, colGap = 8.f;
    float w = (CW - colGap) / 2.f;
    return {CX + (i % 2) * (w + colGap), TOP - h - (i / 2) * (h + gap), w, h};
}
CCRect settingsRect() { return {W - PAD - 84, 2, 84, 22}; }
CCRect resetRect() { return {settingsRect().getMinX() - 8 - 104, 2, 104, 22}; }
CCRect levelResetRect() { return {settingsRect().getMinX() - 8 - 74, 2, 74, 22}; }
CCRect levelSaveRect() { return {levelResetRect().getMinX() - 6 - 48, 2, 48, 22}; }

// the settings the recommended preset resets (their defaults are the recommended values)
constexpr char const* kPresetKeys[] = {
    "trigger-cps", "quick-start", "go-straight", "rhythm", "hold-percent", "cps-ship", "cps-wave", "cps-ufo", "cps-swing",
    "target-cps", "mode-ship", "mode-wave", "mode-ufo", "mode-swing", "mode-cube", "mode-ball", "mode-robot", "mode-spider",
};

struct TutorialStep {
    int tab;
    CCRect target; // zero size: no spotlight, card in the middle
    aa::TextId title;
    aa::TextId text;
    aa::TextId mobileText; // T::None: same as text
};

std::vector<TutorialStep> const& tutorialSteps() {
    static std::vector<TutorialStep> const steps = {
        {0, {}, T::TutQuickTourTitle, T::TutQuickTourText, T::None},
        {0, masterRect(), T::TutOnOffTitle, T::TutOnOffText, T::TutOnOffMobile},
        {0, helpRect(), T::TutReplayTitle, T::TutReplayText, T::None},
        {0, gripRect(), T::TutMoveTitle, T::TutMoveText, T::None},
        {0, tabsRect(), T::TutPagesTitle, T::TutPagesText, T::None},
        {0, statusCardRect(), T::TutLiveTitle, T::TutLiveText, T::None},
        {0, {activityRect().getMinX(), activityRect().getMaxY() - 62, activityRect().size.width, 62}, T::TutActivityTitle, T::TutActivityText, T::None},
        {1, speedRow(0, 0), T::TutTriggerTitle, T::TutTriggerText, T::None},
        {1, speedRow(0, 2), T::TutStraightTitle, T::TutStraightText, T::None},
        {1, join(speedRow(1, 0), speedRow(1, 1)), T::TutCpsModeTitle, T::TutCpsModeText, T::None},
        {1, resetRect(), T::TutRecommendedTitle, T::TutRecommendedText, T::None},
        {2, join(tileRect(0), tileRect(3)), T::TutModesTitle, T::TutModesText, T::None},
        {3, controlRowRect(), T::TutWaveControlTitle, T::TutWaveControlText, T::None},
        {3, join(pathTileRect(0), pathTileRect(2)), T::TutWavePathTitle, T::TutWavePathText, T::None},
        {3, angleRowRect(), T::TutAngleTitle, T::TutAngleText, T::None},
        {0, {}, T::TutDoneTitle, T::TutDoneText, T::TutDoneMobile},
    };
    return steps;
}

CCDrawNode* drawNode() {
    auto d = CCDrawNode::create();
    d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
    return d;
}

class AAPanel : public Popup {
public:
    static inline AAPanel* s_open = nullptr;

    static AAPanel* create() {
        auto p = new AAPanel();
        if (p->init()) {
            p->autorelease();
            return p;
        }
        delete p;
        return nullptr;
    }

    void close() {
        if (!m_closing) onClose(nullptr);
    }

    ~AAPanel() override {
        if (s_open == this) s_open = nullptr;
        if (m_glassSession) aa::glass::endSession();
        if (m_snow) {
            m_snow->removeFromParentAndCleanup(false);
            m_snow->release();
            m_snow = nullptr;
        }
        if (m_decor) {
            m_decor->removeFromParentAndCleanup(false);
            m_decor->release();
            m_decor = nullptr;
        }
    }

protected:
    CCNode* m_anim = nullptr; // only for the opening motion
    CCNode* m_pan = nullptr;  // the drag offset; the whole card, its glass and its buttons are below it
    CCNode* m_root = nullptr;
    CCNode* m_logo = nullptr; // the mod's own icon, from the packaged logo.png
    CCDrawNode* m_back = nullptr;  // shadows and the card surface
    CCDrawNode* m_draw = nullptr;  // everything on the card
    bool m_glassSession = false;   // the shared backdrop belongs to this open panel
    bool m_closing = false;        // F5 or a double tap must not close the popup twice
    float m_centerX = .5f;         // where the card sits, as a share of the screen (saved)
    float m_centerY = .5f;
    CCPoint m_panOffset{0.f, 0.f}; // ...and in points from the middle of the screen
    bool m_dragging = false;
    bool m_dragMoved = false;      // a press that has passed the wobble of a tap
    CCTouch* m_panTouch = nullptr; // the touch that owns the drag, so a second finger cannot end it
    CCPoint m_dragTouchStart{0.f, 0.f};
    CCPoint m_dragOffsetStart{0.f, 0.f};
    CCPoint m_dragPrev{0.f, 0.f};
    CCPoint m_dragVelocity{0.f, 0.f};
    bool m_settling = false;       // a short spring after the release, or the glide back to the middle
    CCPoint m_settleTarget{0.f, 0.f};
    CCPoint m_settleVelocity{0.f, 0.f};
    std::vector<CCRect> m_noDrag;  // rows with their own value controls: a press there never moves the card
    float m_glassRetry = 0.f;      // asks for the capture again while it is missing
    CCSize m_builtFor{0.f, 0.f};   // window size the panel was laid out for
    CCMenu* m_menu = nullptr;
    CCNode* m_page = nullptr;      // the current page, so a tab change can slide it in
    CCDrawNode* m_pageDraw = nullptr;
    CCMenu* m_pageMenu = nullptr;
    bool m_inPage = false;         // labels and buttons go to the page while it is built
    bool m_pageEnter = false;      // slide the page in on this build
    bool m_closeAnim = false;      // the closing scale is playing; Popup::onClose follows
    float m_closeTime = 0.f;
    int m_tab = 0;
    float m_pillFrom = -1.f;
    bool m_dirty = false;
    float m_clock = 0.f;
    float m_baseScale = 1.f;  // panel size setting, before the glass spring
    float m_spring = 1.f;     // glass only: 1 = rest; a tap kicks it below 1 and it springs back
    float m_springV = 0.f;
    float m_hoverTarget = 1.f; // glass only: 1 at rest, a little more over the card
    // Soft bounce on the control that was just clicked or tapped, in every theme. The panel
    // rebuilds its menu on each tap, so the bounce is timed in update() and found again by rect.
    CCRect m_jiggleRect{0.f, 0.f, 0.f, 0.f};
    int m_jiggleLayer = 0;          // 0 = header/footer, 1 = page, 2 = tutorial card
    float m_jiggleTime = -1.f;      // < 0: no bounce running
    float m_jiggleDir = 1.f;        // tilt direction, alternating each tap for a little jiggle
    float m_jiggleFlip = 1.f;
    CCNode* m_jiggleFace = nullptr; // the face of the control bouncing in the current build
    CCLabelBMFont* m_cpsLabel = nullptr;
    unsigned m_seenLog = 0;
    bool m_seenActive = false;
    bool m_seenEnabled = true;
    aa::CalibrationView m_seenCalib;
    float m_profileCheck = aa::kProfileSaveInterval; // keeps the default or the level profile in step with the settings
    float m_resetArm = 0.f;      // "Reset level" waits this long for a second tap
    int m_savedPage = 0;         // the Saved page currently shown
    float m_savedArm = 0.f;      // Delete and Clear all wait this long for a second tap
    std::string m_savedArmKey;   // the saved level waiting for its second Delete tap
    bool m_savedArmClear = false; // Clear all is waiting for its second tap
    // Christmas theme: the snow and decoration nodes are kept across rebuilds of the card, so
    // switching a tab or a switch never restarts the snowfall.
    aa::ChristmasSnow* m_snow = nullptr;   // retained; re-added in build() while Christmas is on
    aa::ChristmasDecor* m_decor = nullptr; // retained; same
    CCPoint m_snowPointer{0.f, 0.f};       // last touch on the card, in card coordinates
    float m_snowPointerHold = 0.f;         // seconds the touch keeps steering the snow
    float m_snowFrame = 0.f;               // smoothed frame time while the snow is on screen
    float m_snowSlow = 0.f;                // seconds the frame time has stayed slow
    int m_snowAutoCap = aa::snow::kDefaultQuality; // runtime quality cap found from slow frames
    // tutorial: step (-1 = off), spotlight easing toward its goal
    int m_tut = -1;
    float m_tutTime = 0.f;
    CCRect m_spot{W / 2, H / 2, 0, 0};
    CCRect m_spotGoal{W / 2, H / 2, 0, 0};
    CCDrawNode* m_tutShade = nullptr;
    CCSprite* m_tutCursor = nullptr; // the Bibata pointer that points at the highlighted control
    CCRect m_tutCard{W / 2, H / 2, 0, 0}; // the tutorial card, so the pointer stays clear of it when it can
    static constexpr int kTutBlurCopies = 12;     // fading copies in the pointer's motion blur
    static constexpr int kTutBlurHistory = 48;    // recent pointer positions, enough for 240 fps
    static constexpr float kTutBlurWindow = .16f; // how far behind the pointer the blur reaches, in seconds
    struct TutTrailSample {
        float time = 0.f;
        CCPoint pos{0.f, 0.f};
    };
    std::array<CCSprite*, kTutBlurCopies> m_tutBlur{}; // the copies, drawn behind the pointer
    std::array<TutTrailSample, kTutBlurHistory> m_tutTrail{};
    int m_tutTrailCount = 0;
    float m_tutBlurGate = 0.f; // 0 at rest, 1 while the pointer moves fast enough to blur

    bool init() override {
        if (!Popup::init(W, H)) return false;
        s_open = this;
        m_snowAutoCap = aa::snow::kDefaultQuality; // each open starts at the picked quality
        m_bgSprite->setVisible(false);
        m_closeBtn->setVisible(false);
        // Where the card was left last time, as a share of the screen, so a new screen size keeps it.
        double savedX = mod()->getSavedValue<double>("panel-pos-x", .5);
        double savedY = mod()->getSavedValue<double>("panel-pos-y", .5);
        m_centerX = std::isfinite(savedX) ? std::clamp(static_cast<float>(savedX), 0.f, 1.f) : .5f;
        m_centerY = std::isfinite(savedY) ? std::clamp(static_cast<float>(savedY), 0.f, 1.f) : .5f;
        m_anim = CCNode::create();
        m_anim->setContentSize({W, H});
        m_anim->setAnchorPoint({.5f, .5f});
        m_anim->setPosition({W / 2, H / 2});
        m_mainLayer->addChild(m_anim);
        m_pan = CCNode::create();
        m_pan->setContentSize({W, H});
        m_pan->setAnchorPoint({.5f, .5f});
        m_pan->setPosition({W / 2, H / 2});
        m_anim->addChild(m_pan);
        m_root = CCNode::create();
        m_root->setContentSize({W, H});
        m_root->setAnchorPoint({.5f, .5f});
        m_root->setPosition({W / 2, H / 2});
        m_pan->addChild(m_root);
        m_anim->setScale(.92f);
        m_anim->runAction(CCEaseBackOut::create(CCScaleTo::create(.34f, 1.f)));
        if (!mod()->getSavedValue<bool>("tutorial-done", false) || flag("replay-tutorial")) startTutorial();
        // A new open may follow a lost GL context (the game was in the background), so drop the
        // old program handles and the old capture. Shaders compile again on a main-thread tick.
        aa::glass::invalidate();
        m_pageEnter = true;
        build();
        this->scheduleUpdate();
        return true;
    }

    void onClose(CCObject* sender) override {
        if (m_closing) return;
        m_closing = true;
        if (m_dragging) { // a close in the middle of a drag still remembers where the card is
            m_dragging = false;
            m_panTouch = nullptr;
            savePan();
        }
        if (m_tut >= 0) finishTutorial();
        aa::flushLevelProfile();
        aa::refreshDefaultProfile();
        // Shrink away smoothly before the popup goes; update() finishes the close.
        if (m_anim && !m_closeAnim) {
            m_closeAnim = true;
            m_closeTime = 0.f;
            m_anim->stopAllActions();
            return;
        }
        Popup::onClose(sender);
    }

    // The cursor steers the edge light on desktop; these keep the popup's own touch handling
    // and only read the finger's point, so a drag over the card steers the light on a phone.
    void followTouch(CCTouch* touch) {
        if (!touch) return;
        if (isGlass()) aa::glass::pointer(touch->getLocation());
        if (isChristmasTheme() && m_root) {
            // The last touch steers the snow for a short moment, like the glass edge light.
            // On a phone this is the only pointer the snow gets; wind and sway never need it.
            m_snowPointer = m_root->convertToNodeSpace(touch->getLocation());
            m_snowPointerHold = .9f;
        }
    }

    // The popup is a full-screen layer and takes every touch before its menus, so this one path
    // reaches the whole card, even the part that has moved past the popup's middle. A press on a
    // control is left to the menus; a second finger never takes the card from the first.
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        followTouch(touch);
        if (!m_dragging && dragBegin(touch->getLocation())) {
            m_panTouch = touch;
            return true;
        }
        return Popup::ccTouchBegan(touch, event);
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        followTouch(touch);
        if (m_dragging && touch == m_panTouch) return dragMove(touch->getLocation());
        Popup::ccTouchMoved(touch, event);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        followTouch(touch);
        if (m_dragging && touch == m_panTouch) return dragEnd();
        Popup::ccTouchEnded(touch, event);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        if (m_dragging && touch == m_panTouch) dragEnd();
        Popup::ccTouchCancelled(touch, event);
    }

    // ---- position: the card can be picked up and put down anywhere on the screen ----

    static float worldScaleOf(CCNode* node) {
        if (!node) return 1.f;
        auto t = node->nodeToWorldTransform();
        float s = std::sqrt(t.a * t.a + t.b * t.b);
        return s > .01f ? s : 1.f;
    }

    // Keep the whole card on screen, with a small margin, at any window size or aspect ratio.
    CCPoint clampPan(CCPoint offset) const {
        auto win = CCDirector::get()->getWinSize();
        constexpr float margin = 4.f;
        float limitX = std::max(0.f, win.width * .5f - W * m_baseScale * .5f - margin);
        float limitY = std::max(0.f, win.height * .5f - H * m_baseScale * .5f - margin);
        return {std::clamp(offset.x, -limitX, limitX), std::clamp(offset.y, -limitY, limitY)};
    }

    void applyPan() {
        if (m_pan) m_pan->setPosition({W / 2 + m_panOffset.x, H / 2 + m_panOffset.y});
    }

    void setPan(CCPoint offset, bool remember) {
        m_panOffset = clampPan(offset);
        applyPan();
        if (!remember) return;
        auto win = CCDirector::get()->getWinSize();
        if (win.width <= 0.f || win.height <= 0.f) return;
        m_centerX = std::clamp(.5f + m_panOffset.x / win.width, 0.f, 1.f);
        m_centerY = std::clamp(.5f + m_panOffset.y / win.height, 0.f, 1.f);
    }

    void restorePan() {
        auto win = CCDirector::get()->getWinSize();
        m_panOffset = clampPan({(m_centerX - .5f) * win.width, (m_centerY - .5f) * win.height});
        applyPan();
    }

    void savePan() {
        mod()->setSavedValue<double>("panel-pos-x", m_centerX);
        mod()->setSavedValue<double>("panel-pos-y", m_centerY);
    }

    // The way back to the middle; the card glides there instead of jumping.
    void resetPan() {
        m_centerX = m_centerY = .5f;
        savePan();
        m_dragging = false;
        m_panTouch = nullptr;
        m_settleTarget = CCPointZero;
        m_settleVelocity = CCPointZero;
        m_settling = true;
    }

    // A press belongs to the card when it lands on the card but not on a control. Small wobbles
    // are still a tap, so the card only starts moving after 5 points.
    bool dragBegin(CCPoint world) {
        if (m_tut >= 0 || m_closing || !m_root || !m_pan) return false;
        CCPoint local = m_root->convertToNodeSpace(world);
        if (local.x < 0.f || local.y < 0.f || local.x > W || local.y > H) return false;
        if (overControl(local)) return false;
        if (anotherPopupOpen()) return false; // a settings window on top keeps the card still
        m_settling = false;
        m_dragging = true;
        m_dragMoved = false;
        m_dragTouchStart = world;
        m_dragOffsetStart = m_panOffset;
        m_dragPrev = m_panOffset;
        m_dragVelocity = CCPointZero;
        if (isGlass()) aa::glass::pointer(world, true);
        return true;
    }

    void dragMove(CCPoint world) {
        if (!m_dragging || !m_pan) return;
        CCPoint delta = world - m_dragTouchStart;
        if (!m_dragMoved && std::abs(delta.x) + std::abs(delta.y) < 5.f) return;
        m_dragMoved = true;
        setPan(m_dragOffsetStart + delta / worldScaleOf(m_pan->getParent()), true);
    }

    void dragEnd() {
        if (!m_dragging) return;
        m_dragging = false;
        m_panTouch = nullptr;
        if (m_dragMoved) {
            savePan();
            // A small carry from the release speed, then a short spring back to the spot: the card
            // settles instead of stopping dead, without bouncing around.
            m_settleTarget = m_panOffset;
            m_settleVelocity = m_dragVelocity * .07f;
            m_settling = true;
        }
        m_dragMoved = false;
    }

    void stepPan(float dt) {
        float span = std::min(std::max(dt, 0.f), .05f);
        if (m_dragging && m_dragMoved && span > .0001f) {
            CCPoint v = (m_panOffset - m_dragPrev) / span;
            m_dragVelocity = m_dragVelocity * .55f + v * .45f;
            float speed = std::sqrt(m_dragVelocity.x * m_dragVelocity.x + m_dragVelocity.y * m_dragVelocity.y);
            if (speed > 300.f) m_dragVelocity = m_dragVelocity * (300.f / speed);
            m_dragPrev = m_panOffset;
        }
        if (!m_settling) return;
        CCPoint d = m_panOffset - m_settleTarget;
        m_settleVelocity -= (d * 240.f + m_settleVelocity * 24.f) * span;
        CCPoint next = m_panOffset + m_settleVelocity * span;
        CCPoint inside = clampPan(next);
        if (std::abs(inside.x - next.x) > .01f || std::abs(inside.y - next.y) > .01f) {
            m_settleVelocity = CCPointZero; // the spring must not push the card off the screen
        }
        m_panOffset = inside;
        applyPan();
        if (std::abs(m_panOffset.x - m_settleTarget.x) < .15f && std::abs(m_panOffset.y - m_settleTarget.y) < .15f &&
            std::abs(m_settleVelocity.x) < 2.f && std::abs(m_settleVelocity.y) < 2.f) {
            m_panOffset = m_settleTarget;
            m_settleVelocity = CCPointZero;
            m_settling = false;
            applyPan();
        }
    }

    // Does this point in the card's own space sit on a button, a switch, a stepper or a tile?
    // Hit areas come from the real menu items, so they stay right at every panel scale and font.
    bool overControl(CCPoint local) {
        if (!m_root) return false;
        for (auto const& r : m_noDrag) {
            if (r.containsPoint(local)) return true;
        }
        auto hits = [&](CCMenu* menu) {
            if (!menu) return false;
            auto* children = menu->getChildren();
            if (!children) return false;
            for (unsigned i = 0; i < children->count(); ++i) {
                auto* item = typeinfo_cast<CCMenuItem*>(children->objectAtIndex(i));
                if (!item || !item->isVisible() || !item->isEnabled()) continue;
                CCPoint a = m_root->convertToNodeSpace(item->convertToWorldSpace(CCPointZero));
                CCPoint b = m_root->convertToNodeSpace(item->convertToWorldSpace(
                    CCPoint(item->getContentSize().width, item->getContentSize().height)));
                CCRect r{std::min(a.x, b.x), std::min(a.y, b.y), std::abs(b.x - a.x), std::abs(b.y - a.y)};
                if (r.containsPoint(local)) return true;
            }
            return false;
        };
        return hits(m_menu) || hits(m_pageMenu);
    }

    // ---- building blocks ----

    CCLabelBMFont* label(std::string const& text, FontKind kind, float size, ccColor3B color, CCPoint pos,
                         CCPoint anchor = {0.f, .5f}, CCNode* parent = nullptr, float maxWidth = 0.f) {
        auto l = CCLabelBMFont::create(text.c_str(), fontFile(kind));
        if (!l) l = CCLabelBMFont::create(text.c_str(), kind == FontKind::Display ? "bigFont.fnt" : "chatFont.fnt"); // fallback
        if (!l) return nullptr;
        l->setScale(size / lineHeightOf(kind));
        l->setColor(color);
        l->setAnchorPoint(anchor);
        l->setPosition(pos);
        if (maxWidth > 0.f) limitNodeWidth(l, maxWidth, l->getScale(), .02f); // shrink to fit, never grow
        CCNode* host = parent ? parent : (m_inPage && m_page ? static_cast<CCNode*>(m_page) : static_cast<CCNode*>(m_root));
        host->addChild(l, 5);
        return l;
    }

    // a tappable area; `draw` paints it in its own 0..w, 0..h space
    CCNode* button(CCRect r, std::function<void(CCDrawNode*, CCNode*)> draw, std::function<void()> action, float bounce = 1.08f,
                   CCMenu* menu = nullptr, bool enabled = true) {
        auto face = CCNode::create();
        face->setContentSize(r.size);
        auto d = drawNode();
        face->addChild(d);
        draw(d, face);
        CCMenu* host = menu ? menu : (m_inPage && m_pageMenu ? m_pageMenu : m_menu);
        int layer = host == m_menu ? 0 : host == m_pageMenu ? 1 : 2;
        auto item = CCMenuItemExt::createSpriteExtra(face, [this, action, r, host, layer](auto) {
            if (isGlass()) {
                m_springV -= .8f; // a gentle squash, sprung back in update()
                // r is in the host menu's space (the panel root, the page or the tutorial card),
                // not always in the root's, so convert from the menu this item really lives in.
                aa::glass::pointer(host->convertToWorldSpace({r.getMidX(), r.getMidY()}), true);
            }
            // Start a soft bounce where the tap landed; the rebuild below picks it up again.
            m_jiggleRect = r;
            m_jiggleLayer = layer;
            m_jiggleTime = 0.f;
            m_jiggleFlip = -m_jiggleFlip;
            m_jiggleDir = m_jiggleFlip;
            action();
            m_dirty = true; // redraw next frame, never from inside the tap
        });
        item->m_scaleMultiplier = bounce;
        item->setEnabled(enabled);
        item->setPosition(r.origin + r.size / 2);
        // Pivot the bounce on the centre of the control, whatever anchor the item setup used.
        face->setAnchorPoint({.5f, .5f});
        face->setPosition(r.size / 2);
        host->addChild(item);
        if (m_jiggleTime >= 0.f && layer == m_jiggleLayer && sameRect(r, m_jiggleRect)) m_jiggleFace = face;
        return face;
    }

    // a small pill button in the footer and the page headers
    void ghostButton(CCRect r, char const* name, std::function<void()> action) {
        button(r, [this, name](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            surface(d, {0, 0, sz.width, sz.height}, sz.height / 2, surfaceCard());
            label(name, FontKind::Body, 9.5f, cSub(), sz / 2, {.5f, .5f}, face, sz.width - 10);
        }, action);
    }

    void ghostButton(CCRect r, aa::TextId id, std::function<void()> action) {
        ghostButton(r, tr(id), action);
    }

    // name on the left, a - value + capsule on the right. Disabled rows stay visible but
    // their +/- buttons do not accept taps, for example Wave angle when it does not apply.
    void stepperRow(CCRect r, Stepper const& s, bool enabled = true) {
        m_noDrag.push_back(r); // the whole row is a setting, so a press on it belongs to the value
        surface(m_pageDraw, r, r.size.height / 2, surfaceCard());
        label(tr(s.name), FontKind::Body, 10.5f, enabled ? cSub() : cMute(), {r.getMinX() + 11, r.getMidY()}, {0.f, .5f}, nullptr, r.size.width - 114);
        int v = num(s.key);
        CCRect cap{r.getMaxX() - 94, r.getMinY() + 3, 88, r.size.height - 6};
        surface(m_pageDraw, cap, cap.size.height / 2, surfaceInset(), 1.f, hairline(.09f));
        if (enabled) valueSlider(m_pageDraw, cap, (v - s.min) / static_cast<float>(std::max(1, s.max - s.min)), cAccent(), cAccentSoft());
        label(fmt::format("{}{}", v, s.unit), FontKind::Body, 10.5f, enabled ? cText() : cMute(), {cap.getMidX(), cap.getMinY() + 12.3f}, {.5f, .5f}, nullptr, 32.f);
        for (int dir : {-1, 1}) {
            CCRect b{dir < 0 ? cap.getMinX() : cap.getMaxX() - 29, r.getMinY(), 29, r.size.height}; // the whole row height, easier to hit
            bool can = enabled && (dir < 0 ? v > s.min : v < s.max);
            button(b, [dir, can](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                ccColor4F ink = c4(can ? cText() : cMute(), can ? .92f : .45f);
                float cx = sz.width / 2, cy = sz.height / 2 + 2.7f;
                d->drawSegment({cx - 4, cy}, {cx + 4, cy}, 1.1f, ink);
                if (dir > 0) d->drawSegment({cx, cy - 4}, {cx, cy + 4}, 1.1f, ink);
            }, [s, v, dir, enabled] {
                if (!enabled) return;
                mod()->setSettingValue<int64_t>(s.key, std::clamp(v + dir * s.step, s.min, s.max));
            }, 1.12f, nullptr, enabled);
        }
    }

    // name on the left, a switch on the right; the whole row is the tap target
    void switchRow(CCRect r, char const* name, bool on, std::function<void()> flip) {
        button(r, [this, name, on](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            surface(d, {0, 0, sz.width, sz.height}, sz.height / 2, surfaceCard());
            label(name, FontKind::Body, 10.5f, cSub(), {11, sz.height / 2}, {0.f, .5f}, face, sz.width - 62);
            drawSwitch(d, {sz.width - 43, sz.height / 2 - 8, 32, 16}, on);
        }, flip, 1.02f);
    }

    void switchRow(CCRect r, char const* name, char const* key) {
        bool on = flag(key);
        switchRow(r, name, on, [key, on] { mod()->setSettingValue<bool>(key, !on); });
    }

    // One place for the spring result, so a rebuild never applies a different shape for a frame.
    // Classic never springs: its card stays exactly where and how it always was.
    void applyCardSpring() {
        if (!m_root) return;
        if (!isGlass()) {
            m_root->setScale(m_baseScale);
            m_root->setPosition({W / 2, H / 2});
            return;
        }
        float sx = m_spring, sy = m_spring;
        if (m_spring < 1.f) { // press: a little wider, a little shorter
            float squash = 1.f - m_spring;
            sx = 1.f + .45f * squash;
            sy = 1.f - .75f * squash;
        }
        m_root->setScale(m_baseScale * sx, m_baseScale * sy);
        m_root->setPosition({W / 2, H / 2 + (m_spring - 1.f) * 40.f});
    }

    // ---- the panel ----

    // A capture must not freeze another popup (the settings window, for example) behind the
    // glass. While one is open, keep the flat fallback and grab the backdrop once it closes.
    bool anotherPopupOpen() const {
        auto* scene = CCDirector::get()->getRunningScene();
        if (!scene) return false;
        std::function<bool(CCNode*)> find = [&](CCNode* node) -> bool {
            auto* children = node->getChildren();
            if (!children) return false;
            for (unsigned i = 0; i < children->count(); ++i) {
                auto* child = static_cast<CCNode*>(children->objectAtIndex(i));
                if (!child || child == this || !child->isVisible()) continue;
                if (typeinfo_cast<Popup*>(child)) return true;
                if (find(child)) return true;
            }
            return false;
        };
        return find(scene);
    }

    void build() {
        g_lang = aa::currentLanguage();
        loadSavedTheme();
        // Leaving Christmas drops the Winter page; the card keeps its place.
        if (!isChristmasTheme() && m_tab >= kTabCount) {
            m_tab = 0;
            m_pillFrom = -1.f;
            m_resetArm = 0.f;
            disarmSaved();
        }
        m_root->removeAllChildren();
        m_jiggleFace = nullptr; // the old control is gone; the pending bounce reattaches below
        m_page = nullptr;
        m_pageDraw = nullptr;
        m_pageMenu = nullptr;
        m_inPage = false;
        m_closeAnim = false;
        m_noDrag.clear();
        m_tutShade = nullptr;
        m_tutCursor = nullptr;
        m_tutBlur.fill(nullptr);
        m_tutTrailCount = 0;
        m_tutBlurGate = 0.f;
        m_cpsLabel = nullptr;
        auto win = CCDirector::get()->getWinSize();
        bool firstLayout = m_builtFor.width <= .5f;
        bool resized = !firstLayout &&
                       (std::abs(win.width - m_builtFor.width) > .5f || std::abs(win.height - m_builtFor.height) > .5f);
        m_builtFor = win;
        m_baseScale = std::min({num("ui-panel-size") / 100.f, (win.width - 8) / W, (win.height - 8) / H});
        // A new open or a rotated phone puts the card back where it was left; a tab change keeps it.
        if (firstLayout || resized) restorePan();
        applyCardSpring();

        m_back = drawNode();
        m_root->addChild(m_back, 0);
        // Christmas: the decoration and snow layers sit above the card surface (the glass layer
        // attaches below the draw node) and below every control, label and menu. Both nodes are
        // added before m_draw at the same z, so they draw under its flat shapes and fringes.
        if (isChristmasTheme()) {
            if (!m_snow) {
                m_snow = aa::ChristmasSnow::create({W, H}, 22.f);
                if (m_snow) m_snow->retain();
            }
            if (!m_decor) {
                m_decor = aa::ChristmasDecor::create({W, H});
                if (m_decor) m_decor->retain();
            }
            auto snow = loadSnowSettings();
            snow.quality = std::min(snow.quality, m_snowAutoCap);
            if (m_decor) {
                m_root->addChild(m_decor, 3);
                m_decor->apply(snowLights(), snowDecor(), snow.animate);
            }
            if (m_snow) {
                m_root->addChild(m_snow, 3);
                m_snow->apply(snow);
            }
        }
        m_draw = drawNode();
        m_root->addChild(m_draw, 3);
        m_logo = geode::createModLogo(Mod::get()); // the icon, made fresh so the rebuild cannot leave it dangling
        if (m_logo) m_root->addChild(m_logo, 6);
        m_menu = CCMenu::create();
        m_menu->setPosition({0, 0});
        m_root->addChild(m_menu, 10);

        // The card: a dark violet pane with a violet-to-lilac glowing rim (gold in the
        // Christmas theme). The glow passes sit behind the card, the crisp rim on top.
        float cardR = 20.f;
        ccColor3B rimL = cAccent(), rimR = isChristmasTheme() ? cGood() : cAccentSoft();
        if (isGlass()) {
            aa::glass::setStyle(isFrosted() ? aa::GlassStyle::Frosted : aa::GlassStyle::Liquid);
            aa::glass::setChristmas(isChristmasTheme());
            aa::glass::setSurfaceColor(cCard());
            for (int i = 4; i >= 1; --i) {
                float g = i * 5.f;
                roundRect(m_back, {-g + 2, -g - 6, W + 2 * g - 4, H + 2 * g}, cardR + g, ccc4f(0, 0, 0, .03f + (4 - i) * .012f));
            }
        }
        else {
            for (int i = 4; i >= 1; --i) {
                float g = i * 3.5f;
                roundRect(m_back, {-g, -g - 3, W + 2 * g, H + 2 * g}, cardR + g, ccc4f(0, 0, 0, .05f + (4 - i) * .018f));
            }
        }
        for (int i = 3; i >= 0; --i) {
            float g = 1.5f + i * 4.f;
            gradientRing(m_back, grow({0, 0, W, H}, g), cardR + g, 9.f + i * 5.f, .020f + i * .008f, rimL, rimR);
        }
        if (isGlass()) {
            // Liquid keeps its tint; frosted lets more of the blurred game through. Christmas
            // keeps a little more emerald behind the gold and snow so they stay crisp.
            float cardAlpha = isFrosted() ? (isChristmasTheme() ? .74f : .68f) : (isChristmasTheme() ? .82f : .80f);
            surface(m_draw, {0, 0, W, H}, cardR, c4(cBg(), cardAlpha), 1.f, c4(cAccent(), isChristmasTheme() ? .40f : .30f), 0.f);
            if (!m_glassSession) {
                m_glassSession = true;
                m_glassRetry = 0.f;
                if (anotherPopupOpen()) aa::glass::endSession();
                else aa::glass::beginSession(this);
            }
        }
        else {
            if (m_glassSession) {
                m_glassSession = false;
                aa::glass::endSession();
            }
            roundRect(m_back, {0, 0, W, H}, cardR, c4(cBg(), .975f), 1.f, hairline(.08f));
        }
        gradientRing(m_draw, {2.2f, 2.2f, W - 4.4f, H - 4.4f}, cardR - 2.2f, 5.f, .045f, rimL, rimR);
        gradientRing(m_draw, {.7f, .7f, W - 1.4f, H - 1.4f}, cardR - .7f, 1.4f, .92f, rimL, rimR);

        header();
        sidebar();
        themeSwitcher();

        // The page lives in its own node, so a tab change slides it in without moving the
        // header, the sidebar or the footer. Its glass layer and its labels move with it.
        m_page = CCNode::create();
        m_page->setContentSize({W, H});
        m_page->setAnchorPoint({0.f, 0.f});
        m_page->setPosition({0.f, 0.f});
        m_root->addChild(m_page, 4);
        m_pageDraw = drawNode();
        m_page->addChild(m_pageDraw, 0);
        m_pageMenu = CCMenu::create();
        m_pageMenu->setPosition({0, 0});
        m_page->addChild(m_pageMenu, 10);
        m_inPage = true;
        switch (m_tab) {
            case 0: liveTab(); break;
            case 1: speedTab(); break;
            case 2: modesTab(); break;
            case 3: waveTab(); break;
            case 4: savedTab(); break;
            case 5: statsTab(); break;
            case 6: winterTab(); break;
            default: liveTab(); break;
        }
        m_inPage = false;
        if (m_pageEnter) {
            m_pageEnter = false;
            m_page->setPosition({0.f, -12.f});
            m_page->runAction(CCEaseExponentialOut::create(CCMoveTo::create(.30f, {0.f, 0.f})));
        }
        footer();
        if (m_tut >= 0) tutorial();

        auto live = aa::liveView();
        m_seenLog = aa::eventCount();
        m_seenActive = live.active;
        m_seenEnabled = live.enabled;
        m_seenCalib = live.calib;
    }

    void header() {
        float cy = H - HEAD / 2;

        // The mod's own icon inside a thin tile, then the two-tone title and the version.
        if (m_logo) {
            m_logo->setScale(22.f / 50.f); // the logo node is 50x50
            m_logo->setPosition({PAD + 13, cy});
        }
        roundRect(m_draw, {PAD + 1, cy - 12.5f, 25, 25}, 7.f, c4(cBg(), .85f), 1.2f, c4(cAccent(), .80f));
        roundRect(m_draw, {PAD + 3.4f, cy - 10.1f, 20.2f, 20.2f}, 5.f, {0, 0, 0, 0}, 1.f, c4(cAccentSoft(), .45f));

        float tx = PAD + 39;
        auto alt = label("Alt", FontKind::Display, 18.f, cAccent(), {tx, cy + .5f}, {0.f, .5f}, nullptr, 70.f);
        float aw = alt->getContentSize().width * alt->getScale();
        auto flow = label("Flow", FontKind::Display, 18.f, cAccentSoft(),
                          {tx + aw + 3.f, cy + .5f}, {0.f, .5f}, nullptr, 90.f);
        float fw = flow->getContentSize().width * flow->getScale();
        auto version = runningVersion();
        if (!version.empty()) {
            label(version, FontKind::Body, 9.5f, cSub(), {tx + aw + fw + 8.f, cy - .5f}, {0.f, .5f}, nullptr, 64.f);
        }

        // The drag dots: a quiet handle that shows the whole card can be picked up and moved.
        for (int row = -1; row <= 1; ++row) {
            for (int col = 0; col < 2; ++col) {
                m_draw->drawCircle({kGripX + col * 4.5f, cy + row * 4.f}, 1.05f, c4(cMute(), .55f), 0, {0, 0, 0, 0}, 8);
            }
        }

        // Back to the middle. The card glides there, and the saved place is cleared too.
        button(resetPosRect(), [this](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            surface(d, {0, 0, sz.width, sz.height}, sz.width / 2, surfaceInset(), 1.f, hairline(.09f));
            float cx = sz.width / 2, cyy = sz.height / 2;
            ccColor4F ink = c4(cSub());
            d->drawCircle({cx, cyy}, 4.2f, {0, 0, 0, 0}, 1.f, ink, 20);
            d->drawCircle({cx, cyy}, 1.2f, ink, 0, {0, 0, 0, 0}, 8);
            for (int i = 0; i < 4; ++i) {
                float a = i * 1.5707963f;
                d->drawSegment({cx + std::cos(a) * 5.6f, cyy + std::sin(a) * 5.6f},
                               {cx + std::cos(a) * 7.4f, cyy + std::sin(a) * 7.4f}, .9f, ink);
            }
        }, [this] { resetPan(); });

        bool on = flag("enabled");
        button(masterRect(), [this, on](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            surface(d, {0, 0, sz.width, sz.height}, sz.height / 2, surfaceCard(), 1.f, c4(on ? cAccent() : cMute(), on ? .50f : .22f));
            ccColor3B dotCol = on ? cAccent() : cMute();
            if (on) d->drawCircle({17, sz.height / 2}, 6.f, c4(dotCol, .22f), 0, {0, 0, 0, 0}, 16);
            d->drawCircle({17, sz.height / 2}, 3.f, c4(dotCol), 0, {0, 0, 0, 0}, 16);
            label(tr(on ? T::On : T::Off), FontKind::Body, 10.f, on ? cText() : cSub(),
                  {28, sz.height / 2}, {0.f, .5f}, face, sz.width - 34);
        }, [] { aa::toggleAssist(); }, 1.06f);

        button(helpRect(), [this](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            float cx = sz.width / 2, cyy = sz.height / 2, rr = sz.width / 2 - .5f;
            surface(d, {0, 0, sz.width, sz.height}, rr, surfaceInset(), 1.f, hairline(.09f));
            d->drawCircle({cx, cyy}, rr, {0, 0, 0, 0}, 1.f, hairline(.09f), 24);
            label("?", FontKind::Display, 11.f, cSub(), sz / 2, {.5f, .5f}, face);
        }, [this] { startTutorial(); });

        // A round lens close button with the soft accent rim.
        button(closeRect(), [this](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            float cx = sz.width / 2, cyy = sz.height / 2;
            ccColor3B ring = cAccentSoft();
            d->drawCircle({cx, cyy}, 14.f, c4(ring, .16f), 0, {0, 0, 0, 0}, 28);
            d->drawCircle({cx, cyy}, 12.6f, c4(cCard(), .90f), 0, {0, 0, 0, 0}, 28);
            d->drawCircle({cx, cyy}, 11.4f, {0, 0, 0, 0}, 1.3f, c4(ring, .92f), 28);
            d->drawCircle({cx - 3.2f, cyy + 3.6f}, 5.8f, {0, 0, 0, 0}, .9f, c4(ring, .40f), 20);
            d->drawSegment({cx - 3.7f, cyy - 3.7f}, {cx + 3.7f, cyy + 3.7f}, 1.1f, c4(cText()));
            d->drawSegment({cx - 3.7f, cyy + 3.7f}, {cx + 3.7f, cyy - 3.7f}, 1.1f, c4(cText()));
        }, [this] { this->close(); }, 1.04f);
    }

    void disarmSaved() {
        m_savedArm = 0.f;
        m_savedArmKey.clear();
        m_savedArmClear = false;
    }

    // The page list on the left: icon above a small label. The active tile is a single marker
    // that glides to the page you pick, so changing pages moves smoothly instead of jumping.
    void sidebar() {
        m_draw->drawSegment({SIDE_X + SIDE_W + 3.f, 18}, {SIDE_X + SIDE_W + 3.f, H - HEAD - 4.f}, .5f, hairline(.05f));
        int count = tabCount();
        float slot = sideSlot();
        float tileH = slot - 5.f;
        float cx = SIDE_X + SIDE_W / 2;
        float cy = tabCenterY(m_tab);

        auto marker = drawNode();
        roundRect(marker, {-23, -tileH / 2 - 3.f, 46, tileH + 6.f}, 14, c4(cAccent(), .09f));
        if (isGlass()) roundRect(marker, {-20.5f, -tileH / 2, 41, tileH}, 11, hairline(.11f), 1.1f, c4(cAccent(), .80f));
        else roundRect(marker, {-20.5f, -tileH / 2, 41, tileH}, 11, c4(cInset(), .88f), 1.1f, c4(cAccent(), .78f));
        marker->setPosition({cx, m_pillFrom >= 0.f ? m_pillFrom : cy});
        m_root->addChild(marker, 4);
        if (m_pillFrom >= 0.f) marker->runAction(CCEaseExponentialOut::create(CCMoveTo::create(.28f, {cx, cy})));
        m_pillFrom = -1.f;

        for (int i = 0; i < count; ++i) {
            button(sideItemRect(i), [this, i](CCDrawNode*, CCNode* face) {
                auto sz = face->getContentSize();
                bool on = i == m_tab;
                ccColor3B tone = on ? cAccent() : cMute();
                // Centre the icon and its label as one group in the tile, with one fixed gap.
                // The seventh tab (Winter) makes the slot a little shorter, so shrink the icon
                // and gap by a small amount to keep both fully inside the tile.
                float half = tabCount() >= 7 ? 8.4f : 9.2f, gap = tabCount() >= 7 ? 1.4f : 2.0f;
                constexpr float labelHalf = 4.5f;
                float top = std::max(1.f, (sz.height - (2 * half + gap + 2 * labelHalf)) / 2.f);
                float iconY = sz.height - top - half;
                float labelY = top + labelHalf;
                float dpr = std::max(1.f, CCDirector::get()->getContentScaleFactor());
                if (auto* icon = sideIconSprite(i, half, m_baseScale * dpr, c4(tone, on ? 1.f : .90f))) {
                    icon->setColor(tone);
                    icon->setPosition({sz.width / 2, iconY});
                    face->addChild(icon, 5);
                }
                label(tr(kTabIds[i]), FontKind::Body, 9.f, tone, {sz.width / 2, labelY}, {.5f, .5f}, face, sz.width - 4);
            }, [this, i] {
                if (i == m_tab) return;
                m_pillFrom = tabCenterY(m_tab);
                m_tab = i;
                m_pageEnter = true;
                m_resetArm = 0.f;
                disarmSaved();
            }, 1.f);
        }
    }

    // The theme switcher: four chips above the footer. A tap saves the choice at once and
    // rebuilds the open panel, so the look changes on the spot and survives a restart. Picking
    // Christmas carries over the glass look you already had (Frosted or Liquid).
    void themeSwitcher() {
        static constexpr aa::TextId names[aa::kThemeCount] = {T::ThemeClassic, T::ThemeFrosted, T::ThemeLiquid, T::ThemeChristmas};
        CCRect r = themeRowRect();
        label(tr(T::Theme), FontKind::Body, 9.5f, cMute(), {CX + 2, r.getMidY()}, {0.f, .5f});

        constexpr float gap = 4.f, segW = 54.f, segH = 16.f;
        constexpr float total = aa::kThemeCount * segW + (aa::kThemeCount - 1) * gap;
        float x0 = r.getMaxX() - total;
        for (int i = 0; i < aa::kThemeCount; ++i) {
            aa::Theme theme = aa::kThemeOrder[i];
            bool on = theme == g_theme;
            CCRect seg{x0 + i * (segW + gap), r.getMidY() - segH / 2, segW, segH};
            button(seg, [this, i, on](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                if (on) roundRect(d, {0, 0, sz.width, sz.height}, sz.height / 2, c4(cAccent(), .92f), 1.f, c4(cAccentSoft(), .70f));
                else roundRect(d, {0, 0, sz.width, sz.height}, sz.height / 2, ccc4f(1.f, 1.f, 1.f, .045f), 1.f, hairline(.08f));
                label(tr(names[i]), FontKind::Body, 9.f, on ? cInk() : cSub(), sz / 2, {.5f, .5f}, face, sz.width - 8);
            }, [this, theme] {
                if (theme == g_theme) return;
                if (theme == aa::Theme::Christmas) {
                    if (g_theme == aa::Theme::Frosted) saveChristmasGlass(aa::ChristmasGlass::Frosted);
                    else if (g_theme == aa::Theme::Liquid) saveChristmasGlass(aa::ChristmasGlass::Liquid);
                }
                saveTheme(theme);
                m_pageEnter = true;
            }, 1.f);
        }
    }

    // Small page label with a short gradient bar at its left, like "log / 64 events".
    void pageHeading(std::string const& text) {
        m_pageDraw->drawSegment({CX + 2.f, PAGE_HEAD - 5.f}, {CX + 2.f, PAGE_HEAD + 5.f}, 2.f, c4(cAccent(), .9f));
        label(text, FontKind::Body, 10.5f, cSub(), {CX + 9, PAGE_HEAD}, {0.f, .5f}, nullptr, CW - 120);
    }

    void liveTab() {
        auto live = aa::liveView();
        auto& log = aa::eventLog();
        pageHeading(fmt::format("{} / {}", tr(T::TabLive), log.size()));
        ghostButton({W - PAD - 52, PAGE_HEAD - 9, 52, 18}, T::Clear, [] { aa::clearLog(); });

        // status card
        CCRect card = statusCardRect();
        surface(m_pageDraw, card, 12, surfaceCard());
        ccColor3B tone = !live.enabled ? cMute() : live.active ? cGood() : cAccent();
        CCPoint dot{card.getMinX() + 16, card.getMaxY() - 16};
        if (live.active) m_pageDraw->drawCircle(dot, 7.5f, c4(cGood(), .18f), 0, {0, 0, 0, 0}, 20);
        m_pageDraw->drawCircle(dot, 3.5f, c4(tone), 0, {0, 0, 0, 0}, 16);
        label(!live.enabled ? tr(T::Off) : live.active ? tr(T::Spamming) : tr(T::Watching), FontKind::Body, 10.5f, cSub(), {dot.x + 11, dot.y}, {0.f, .5f}, nullptr, card.size.width - 42);

        m_cpsLabel = label(cpsText(live), FontKind::Display, 34.f, live.active ? cGood() : cText(), {card.getMidX(), card.getMaxY() - 46},
                           {.5f, .5f}, nullptr, card.size.width - 20);
        std::string caption = live.active ? tr(T::AssistCps) : tr(T::YourCps);
        // only when what it really sends is far from what you set (so a problem can't hide)
        if (live.active && live.sent > 0.0 && std::abs(live.sent - live.cps) > std::max(2.0, live.cps * 0.2)) caption = fmt::format(fmt::runtime(tr(T::AssistCpsSending)), live.sent);
        label(caption, FontKind::Body, 9.5f, cMute(), {card.getMidX(), card.getMaxY() - 68}, {.5f, .5f}, nullptr, card.size.width - 14);
        m_pageDraw->drawSegment({card.getMinX() + 12, card.getMaxY() - 78}, {card.getMaxX() - 12, card.getMaxY() - 78}, .5f, hairline(.08f));

        std::string a, b;
        if (!live.enabled) a = tr(T::AssistOff), b = tr(T::TapOnCorner);
        else if (live.active) a = aa::modeKeyText(g_lang, live.mode), b = live.path ? live.path : live.straight ? tr(T::FlyingStraight) : tr(T::SteadyRhythm);
        else if (live.inLevel && !live.modeOn) a = fmt::format(fmt::runtime(tr(T::ModeIsOff)), aa::modeKeyText(g_lang, live.mode)), b = tr(T::TurnItOnInModes);
        else a = fmt::format(fmt::runtime(tr(T::SpamCps)), num("trigger-cps")), b = tr(T::ToHandItOver);
        label(a, FontKind::Body, 10.5f, cText(), {card.getMidX(), card.getMaxY() - 91}, {.5f, .5f}, nullptr, card.size.width - 16);
        label(b, FontKind::Body, 9.5f, cMute(), {card.getMidX(), card.getMaxY() - 104}, {.5f, .5f}, nullptr, card.size.width - 16);

        switchRow(showCpsRect(), tr(T::CpsOnScreen), "show-cps");

        // activity feed: newest line first, the newest in green with a "> " prompt like a log
        CCRect feed = activityRect();
        surface(m_pageDraw, feed, 12, surfaceCard());
        if (log.empty()) {
            label(tr(T::NothingYet), FontKind::Body, 11.f, cSub(), {feed.getMidX(), feed.getMidY() + 6}, {.5f, .5f});
            label(tr(T::SpamShipSection), FontKind::Body, 9.5f, cMute(), {feed.getMidX(), feed.getMidY() - 9}, {.5f, .5f}, nullptr, feed.size.width - 24);
        }
        float width = feed.size.width - 36;
        float yy = feed.getMaxY() - 12;
        int row = 0;
        for (auto it = log.rbegin(); it != log.rend() && row < 6; ++it, ++row) {
            auto parts = splitLine(*it);
            bool latest = row == 0;
            bool two = !parts.second.empty();
            float need = two ? 25.f : 15.f;
            if (yy - need < feed.getMinY() + 6) break;
            if (latest) {
                std::string line = "> " + parts.first;
                label(line.c_str(), FontKind::Body, 10.5f, cGood(), {feed.getMinX() + 10, yy}, {0.f, 1.f}, nullptr, width);
            } else {
                label(parts.first, FontKind::Body, 10.5f, cSub(), {feed.getMinX() + 10, yy}, {0.f, 1.f}, nullptr, width);
            }
            if (two) label(parts.second, FontKind::Body, 9.f, cMute(), {feed.getMinX() + (latest ? 22.f : 10.f), yy - 13.f}, {0.f, 1.f}, nullptr, width - (latest ? 12.f : 0.f));
            yy -= need;
        }
        // slim scroll hint on the right edge
        float trkX = feed.getMaxX() - 6.f;
        roundRect(m_pageDraw, {trkX, feed.getMinY() + 10, 2.2f, feed.size.height - 20}, 1.1f, hairline(.06f));
        float thumbH = std::clamp((feed.size.height - 24) * 6.f / std::max(6.f, static_cast<float>(log.size())), 14.f, feed.size.height - 24);
        roundRect(m_pageDraw, {trkX, feed.getMaxY() - 10 - thumbH, 2.2f, thumbH}, 1.1f, c4(cAccent(), .9f));
    }

    // "took over at 12 cps - ship, flying straight" -> a headline and its detail
    static std::pair<std::string, std::string> splitLine(std::string const& s) {
        auto at = s.find(" - ");
        if (at == std::string::npos) return {titleCase(s), ""};
        return {titleCase(s.substr(0, at)), s.substr(at + 3)};
    }

    static std::string cpsText(aa::LiveView const& v) {
        return fmt::format("{:.0f}", v.active ? v.cps : v.yourCps);
    }

    void speedTab() {
        static Stepper const behavior[] = {
            {"trigger-cps", T::TriggerCps, 3, 30, 1, ""},
            {"hold-percent", T::Hold, 10, 90, 5, "%"},
        };
        static Stepper const byMode[] = {
            {"cps-ship", T::ModeShip, 2, 60, 1, ""},
            {"cps-wave", T::ModeWave, 2, 60, 1, ""},
            {"cps-ufo", T::ModeUfo, 2, 60, 1, ""},
            {"cps-swing", T::ModeSwing, 2, 60, 1, ""},
            {"target-cps", T::OtherModes, 2, 60, 1, ""}, // cube, ball, robot, spider
        };
        pageHeading(tr(T::TabSpeed));
        label(tr(T::Behavior), FontKind::Body, 9.f, cMute(), {CX + 4, TOP + 8}, {0.f, .5f});
        label(tr(T::CpsByMode), FontKind::Body, 9.f, cMute(), {CX + kColW + GAP + 4, TOP + 8}, {0.f, .5f});

        stepperRow(speedRow(0, 0), behavior[0]);
        stepperRow(speedRow(0, 1), behavior[1]);
        switchRow(speedRow(0, 2), tr(T::GoStraight), "go-straight");
        switchRow(speedRow(0, 3), tr(T::QuickStart), "quick-start");
        bool match = mod()->getSettingValue<std::string>("rhythm") == "match your speed";
        switchRow(speedRow(0, 4), tr(T::MatchMySpeed), match, [match] {
            mod()->setSettingValue<std::string>("rhythm", match ? "fixed" : "match your speed");
        });
        for (int i = 0; i < 5; ++i) stepperRow(speedRow(1, i), byMode[i]);
    }

    void modesTab() {
        pageHeading(tr(T::TabModes));
        auto gm = GameManager::get();
        auto c1 = gm->colorForIdx(gm->getPlayerColor());
        auto c2 = gm->colorForIdx(gm->getPlayerColor2());
        for (int i = 0; i < 8; ++i) {
            auto key = fmt::format("mode-{}", kModes[i]);
            bool on = flag(key.c_str());
            button(tileRect(i), [this, i, on, c1, c2, gm](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                if (on) surface(d, {0, 0, sz.width, sz.height}, 14, c4(cAccent(), .16f), 1.3f, c4(cAccent(), .85f));
                else surface(d, {0, 0, sz.width, sz.height}, 14, surfaceCard());
                auto type = static_cast<IconType>(i);
                auto icon = SimplePlayer::create(1);
                icon->updatePlayerFrame(gm->activeIconForType(type), type);
                icon->setColors(c1, c2); // always your own icon in your own colors, on or off
                icon->setScale(i == 5 || i == 6 ? .5f : .62f); // robot and spider are tall
                icon->setPosition({sz.width / 2, sz.height / 2 + 9});
                face->addChild(icon, 2);
                label(aa::modeText(g_lang, i), FontKind::Body, 10.5f, on ? cText() : cSub(), {sz.width / 2, 12}, {.5f, .5f}, face, sz.width - 4);
            }, [key, on] { mod()->setSettingValue<bool>(key, !on); }, 1.05f);
        }
    }

    void waveTab() {
        pageHeading(tr(T::TabWave));
        static char const* const keys[] = {"straight", "up", "down"};
        static constexpr aa::TextId names[] = {T::PathLevel, T::PathUp, T::PathDown};
        std::string path = mod()->getSettingValue<std::string>("wave-path");
        int angle = num("wave-angle");
        bool control = flag("wave-control");

        // on: your clicks steer the wave directly. off (normal): the automatic wave path below
        switchRow(controlRowRect(), tr(T::ControllableWave), "wave-control");

        for (int i = 0; i < 3; ++i) {
            bool on = !control && path == keys[i];
            button(pathTileRect(i), [this, i, on, angle](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                if (on) surface(d, {0, 0, sz.width, sz.height}, 14, c4(cAccent(), .16f), 1.3f, c4(cAccent(), .85f));
                else surface(d, {0, 0, sz.width, sz.height}, 14, surfaceCard());
                drawTrail(d, {sz.width / 2, 39}, 72.f, i == 1 ? 1 : i == 2 ? -1 : 0, static_cast<float>(angle), on ? c4(cAccentSoft()) : c4(cSub()), 28.f);
                label(tr(names[i]), FontKind::Body, 10.5f, on ? cText() : cSub(), {sz.width / 2, 11}, {.5f, .5f}, face, sz.width - 6);
            }, [i] {
                mod()->setSettingValue<std::string>("wave-path", keys[i]);
                mod()->setSettingValue<bool>("wave-control", false); // picking an automatic path means automatic
            }, 1.05f);
        }

        static Stepper const angleStep = {"wave-angle", T::AngleDegrees, 5, 35, 5, ""};
        bool angleActive = !(control || path == "straight");
        stepperRow(angleRowRect(), angleStep, angleActive);
        if (!angleActive) { // the angle only tilts the automatic Up and Down paths
            auto dim = drawNode();
            roundRect(dim, angleRowRect(), 12, c4(cBg(), .55f));
            m_page->addChild(dim, 12);
        }
    }

    // Saved levels: every level with its own profile, five per page. Delete one row with two
    // taps, or clear every saved level with two taps on Clear all. The default settings stay.
    void savedTab() {
        auto list = aa::savedLevelProfiles();
        constexpr int perPage = 5;
        int pages = std::max(1, static_cast<int>((list.size() + perPage - 1) / perPage));
        m_savedPage = std::clamp(m_savedPage, 0, pages - 1);
        bool hasAny = !list.empty();
        float midX = CX + CW / 2;
        pageHeading(fmt::format(fmt::runtime(tr(T::SavedLevels)), list.size()));

        bool armClear = m_savedArm > 0.f && m_savedArmClear;
        button({W - PAD - 72, PAGE_HEAD - 9, 72, 18}, [this, armClear, hasAny](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            if (armClear) roundRect(d, {0, 0, sz.width, sz.height}, sz.height / 2, c4(cAccent()));
            else surface(d, {0, 0, sz.width, sz.height}, sz.height / 2, surfaceCard());
            label(tr(armClear ? T::Sure : T::ClearAll), FontKind::Body, 9.5f,
                  armClear ? cInk() : hasAny ? cText() : cMute(), sz / 2, {.5f, .5f}, face, sz.width - 8);
        }, [this, hasAny] {
            if (!hasAny) return;
            if (m_savedArm > 0.f && m_savedArmClear) {
                auto count = aa::clearSavedLevelProfiles();
                disarmSaved();
                m_savedPage = 0;
                if (count > 0) aa::toast(T::NotifAllCleared, aa::ToastKind::Success, .9f);
                else aa::toast(T::NotifNothingToClear, aa::ToastKind::Info, .9f);
                return;
            }
            m_savedArm = 2.5f;
            m_savedArmKey.clear();
            m_savedArmClear = true;
            aa::toast(T::NotifTapClearAll, aa::ToastKind::Info, 1.2f);
        }, 1.04f, nullptr, hasAny);

        if (pages > 1) {
            float py = 68.f;
            label(fmt::format("{} / {}", m_savedPage + 1, pages), FontKind::Body, 9.5f, cMute(), {midX, py}, {.5f, .5f});
            for (int dir : {-1, 1}) {
                bool can = dir < 0 ? m_savedPage > 0 : m_savedPage + 1 < pages;
                CCRect r{dir < 0 ? midX - 46 : midX + 24, py - 10, 22, 20};
                button(r, [dir, can](CCDrawNode* d, CCNode* face) {
                    auto sz = face->getContentSize();
                    surface(d, {0, 0, sz.width, sz.height}, 8, surfaceCard(), 1.f, hairline(.08f));
                    ccColor4F ink = c4(can ? cText() : cMute(), can ? .9f : .40f);
                    float cx = sz.width / 2, cy = sz.height / 2;
                    float tip = cx + (dir < 0 ? -2.f : 2.f);
                    float back = cx + (dir < 0 ? 2.f : -2.f);
                    d->drawSegment({back, cy + 4}, {tip, cy}, 1.1f, ink);
                    d->drawSegment({tip, cy}, {back, cy - 4}, 1.1f, ink);
                }, [this, dir] {
                    m_savedPage = std::max(0, m_savedPage + dir);
                    disarmSaved();
                }, 1.06f, nullptr, can);
            }
        }

        if (!hasAny) {
            label(tr(T::NoSavedLevels), FontKind::Display, 13.f, cText(), {midX, TOP - 56}, {.5f, .5f}, nullptr, CW - 20);
            label(tr(T::ChangeSettingToSave), FontKind::Body, 10.f, cMute(), {midX, TOP - 76}, {.5f, .5f}, nullptr, CW - 40);
            return;
        }

        int start = m_savedPage * perPage;
        for (int slot = 0; slot < perPage; ++slot) {
            int index = start + slot;
            if (index >= static_cast<int>(list.size())) break;
            auto const& profile = list[index];
            CCRect r = savedRowRect(slot);
            surface(m_pageDraw, r, 12, surfaceCard());
            label(profile.name.empty() ? profile.key : profile.name, FontKind::Body, 10.5f, cText(),
                  {r.getMinX() + 11, r.getMidY()}, {0.f, .5f}, nullptr, r.size.width - 130);
            CCRect del{r.getMaxX() - 50, r.getMinY() + 2.5f, 44, r.size.height - 5};
            label(fmt::format(fmt::runtime(tr(T::SavedCps)), profile.trigger), FontKind::Body, 9.f, cMute(), {del.getMinX() - 8, r.getMidY()}, {1.f, .5f},
                  nullptr, 58.f);
            bool armed = m_savedArm > 0.f && !m_savedArmClear && m_savedArmKey == profile.key;
            button(del, [this, armed](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                if (armed) roundRect(d, {0, 0, sz.width, sz.height}, sz.height / 2, c4(cAccent()));
                else surface(d, {0, 0, sz.width, sz.height}, sz.height / 2, surfaceInset());
                label(tr(armed ? T::Sure : T::Delete), FontKind::Body, 9.f, armed ? cInk() : cSub(), sz / 2,
                      {.5f, .5f}, face, sz.width - 6);
            }, [this, key = profile.key] {
                if (m_savedArm > 0.f && !m_savedArmClear && m_savedArmKey == key) {
                    bool removed = aa::deleteSavedLevelProfile(key);
                    disarmSaved();
                    if (removed) aa::toast(T::NotifSavedDeleted, aa::ToastKind::Success, .9f);
                    else aa::toast(T::NotifCouldNotDelete, aa::ToastKind::Warning, 1.2f);
                    return;
                }
                m_savedArm = 2.5f;
                m_savedArmKey = key;
                m_savedArmClear = false;
                aa::toast(T::NotifTapDelete, aa::ToastKind::Info, 1.2f);
            }, 1.05f);
        }
    }

    // Stats page: calibration and timing readings from the running assist. Each card checks its
    // ready flag first, so an empty sample shows a dash and a quiet hint instead of a misleading
    // zero. Gauges are deliberately calm (violet, no warning colours) and fit every theme.
    void statsTab() {
        auto live = aa::liveView();
        auto const& c = live.calib;
        pageHeading(tr(T::TabStats));

        auto card = [this](CCRect r, aa::TextId name, std::string const& value, bool ready) {
            surface(m_pageDraw, r, 12, surfaceCard());
            label(tr(name), FontKind::Body, 9.f, cMute(), {r.getMinX() + 10, r.getMaxY() - 11.5f}, {0.f, .5f}, nullptr, r.size.width - 110.f);
            label(value, FontKind::Display, 11.5f, ready ? cText() : cMute(), {r.getMaxX() - 10, r.getMaxY() - 11.5f}, {1.f, .5f}, nullptr, 84.f);
        };
        auto caption = [this](CCRect r, std::string const& text) {
            label(text, FontKind::Body, 8.5f, cMute(), {r.getMinX() + 10, r.getMinY() + 13.f}, {0.f, .5f}, nullptr, r.size.width - 20.f);
        };
        auto gauge = [this](CCRect r, float fill, bool fromCenter, ccColor3B tone, bool centreMark) {
            float x0 = r.getMinX() + 10.f, w = r.size.width - 20.f, y = r.getMinY() + 4.5f;
            constexpr float h = 2.2f;
            pill(m_pageDraw, x0, y, w, h, ccc4f(1.f, 1.f, 1.f, .12f));
            if (fromCenter) {
                float cx = x0 + w * .5f;
                float reach = (w * .5f - 2.f) * std::clamp(fill, -1.f, 1.f);
                if (std::abs(reach) > .5f) pill(m_pageDraw, std::min(cx, cx + reach), y, std::max(h, std::abs(reach)), h, c4(tone, .9f));
                m_pageDraw->drawSegment({cx, y - 1.4f}, {cx, y + h + 1.4f}, .8f, hairline(.28f));
            }
            else {
                float span = w * std::clamp(fill, 0.f, 1.f);
                if (span > .5f) pill(m_pageDraw, x0, y, std::max(h, span), h, c4(tone, .9f));
                if (centreMark) {
                    float cx = x0 + w * .5f;
                    m_pageDraw->drawSegment({cx, y - 1.4f}, {cx, y + h + 1.4f}, .8f, hairline(.28f));
                }
            }
        };

        // 0: tap interval and tap count.
        {
            CCRect r = statsCardRect(0);
            card(r, T::DiagTapInterval, c.timingReady ? fmt::format("{:.1f} ms", c.meanIntervalMs) : "--", c.timingReady);
            caption(r, c.timingReady ? fmt::format(fmt::runtime(tr(T::DiagTapCount)), c.taps) : tr(T::DiagNeedTaps));
        }
        // 1: consistency and jitter, with a stability bar.
        {
            CCRect r = statsCardRect(1);
            card(r, T::DiagConsistency, c.timingReady ? fmt::format("{:.0f}%", c.stability * 100.0) : "--", c.timingReady);
            caption(r, c.timingReady ? fmt::format(fmt::runtime(tr(T::DiagJitterValue)), c.jitterMs) : tr(T::DiagNeedTaps));
            gauge(r, c.timingReady ? static_cast<float>(c.stability) : 0.f, false, cAccentSoft(), false);
        }
        // 2: average hold time.
        {
            CCRect r = statsCardRect(2);
            card(r, T::DiagHoldTime, c.holdReady ? fmt::format("{:.0f} ms", c.meanHoldMs) : "--", c.holdReady);
            caption(r, c.holdReady ? tr(T::DiagHoldHint) : tr(T::DiagNeedTaps));
            gauge(r, c.holdReady ? static_cast<float>(c.meanHoldMs / 250.0) : 0.f, false, cAccent(), false);
        }
        // 3: ship drift from the target height, centred on zero.
        {
            CCRect r = statsCardRect(3);
            card(r, T::DiagShipDrift, c.driftReady ? fmt::format("{:+.1f} px", c.shipDrift) : "--", c.driftReady);
            caption(r, c.driftReady ? tr(T::DiagDriftHint) : tr(T::DiagInactive));
            gauge(r, c.driftReady ? static_cast<float>(c.shipDrift / 40.0) : 0.f, true, cAccentSoft(), false);
        }
        // 4: sent CPS against the target.
        {
            CCRect r = statsCardRect(4);
            card(r, T::DiagOutputRate, c.syncReady ? fmt::format("{:.1f}", c.sentCps) : "--", c.syncReady);
            caption(r, c.syncReady ? fmt::format(fmt::runtime(tr(T::DiagTargetCps)), c.targetCps) : tr(T::DiagInactive));
            gauge(r, c.syncReady && c.targetCps > 0.0 ? static_cast<float>(c.sentCps / c.targetCps) : 0.f, false, cAccent(), false);
        }
        // 5: controllable-wave hold share and requested slope.
        {
            CCRect r = statsCardRect(5);
            card(r, T::DiagWaveSteer, c.waveReady ? fmt::format("{:.0f}%  {:+.2f}", c.waveHold * 100.0, c.waveSlope) : "--", c.waveReady);
            caption(r, c.waveReady ? tr(T::DiagWaveHint) : tr(T::DiagInactive));
            gauge(r, c.waveReady ? static_cast<float>(c.waveHold) : 0.f, false, cAccentSoft(), true);
        }
        // 6: average hand-back delay.
        {
            CCRect r = statsCardRect(6);
            card(r, T::DiagHandBack, c.handBackReady ? fmt::format("{:.0f} ms", c.handBackMs) : "--", c.handBackReady);
            caption(r, c.handBackReady ? tr(T::DiagHandBackHint) : tr(T::DiagInactive));
            gauge(r, c.handBackReady ? static_cast<float>(c.handBackMs / 250.0) : 0.f, false, cAccent(), false);
        }
        // 7: short explanation of the dashes and the update timing.
        {
            CCRect r = statsCardRect(7);
            surface(m_pageDraw, r, 12, surfaceCard());
            label(tr(T::DiagTipsTitle), FontKind::Display, 9.5f, cAccentSoft(), {r.getMinX() + 10, r.getMaxY() - 11.5f}, {0.f, .5f}, nullptr, r.size.width - 20.f);
            label(tr(T::DiagTipPlay), FontKind::Body, 8.5f, cSub(), {r.getMinX() + 10, r.getMinY() + 15.5f}, {0.f, .5f}, nullptr, r.size.width - 20.f);
            label(tr(T::DiagTipDashes), FontKind::Body, 8.5f, cMute(), {r.getMinX() + 10, r.getMinY() + 6.f}, {0.f, .5f}, nullptr, r.size.width - 20.f);
        }
    }

    void winterTab() {
        pageHeading(tr(T::TabWinter));
        auto s = loadSnowSettings();
        // Row 0: snowfall and snow motion.
        switchRow(winterHalfRect(0, 0), tr(T::Snowfall), s.enabled, [on = s.enabled] { mod()->setSavedValue<bool>("snow-enabled", !on); });
        switchRow(winterHalfRect(0, 1), tr(T::SnowMotion), s.animate, [on = s.animate] { mod()->setSavedValue<bool>("snow-motion", !on); });

        // Row 1: intensity presets.
        int preset = 0;
        for (int i = 0; i < aa::snow::kSnowPresetCount; ++i) {
            if (aa::snow::kSnowPresetOrder[i] == s.preset) preset = i;
        }
        static constexpr aa::TextId presetNames[aa::snow::kSnowPresetCount] = {T::SnowGentle, T::SnowClassic, T::SnowHeavy, T::SnowBlizzard};
        segmented(winterRowRect(1), aa::snow::kSnowPresetCount, preset,
                  [](int i) { return presetNames[i]; },
                  [](int i) { mod()->setSavedValue<std::string>("snow-preset", aa::snow::snowPresetKey(aa::snow::kSnowPresetOrder[i])); }, true);

        // Row 2: the glass look under the Christmas styling.
        {
            CCRect r = winterRowRect(2);
            surface(m_pageDraw, r, r.size.height / 2, surfaceCard());
            label(tr(T::SnowGlass), FontKind::Body, 10.5f, cSub(), {r.getMinX() + 10, r.getMidY()}, {0.f, .5f});
            CCRect segs{r.getMaxX() - 4 - 148, r.getMidY() - 8, 148, 16};
            int glassLook = g_xmasGlass == aa::ChristmasGlass::Frosted ? 1 : 0;
            segmented(segs, 2, glassLook, [](int i) { return i == 0 ? T::ThemeLiquid : T::ThemeFrosted; },
                      [](int i) { saveChristmasGlass(i == 0 ? aa::ChristmasGlass::Liquid : aa::ChristmasGlass::Frosted); }, false);
        }

        // Rows 3 and 4: the snow controls, with a quiet fill bar behind the value.
        snowStepperRow(winterHalfRect(3, 0), tr(T::SnowDensity), "snow-density", s.density, 5, 100, 5);
        snowStepperRow(winterHalfRect(3, 1), tr(T::SnowOpacity), "snow-opacity", s.opacity, 20, 100, 5);
        snowStepperRow(winterHalfRect(4, 0), tr(T::SnowSpeed), "snow-speed", s.speed, 25, 200, 10);
        snowStepperRow(winterHalfRect(4, 1), tr(T::SnowSize), "snow-size", s.size, 50, 160, 5);

        // Row 5: wind, and the animation quality.
        snowStepperRow(winterHalfRect(5, 0), tr(T::SnowWind), "snow-wind", s.wind, 0, 100, 5);
        {
            CCRect r = winterHalfRect(5, 1);
            surface(m_pageDraw, r, r.size.height / 2, surfaceCard());
            CCRect inner{r.getMinX() + 2, r.getMinY() + 2, r.size.width - 4, r.size.height - 4};
            segmented(inner, aa::snow::kQualityCount, s.quality,
                      [](int i) { return i == 0 ? T::QualityLow : i == 1 ? T::QualityMedium : T::QualityHigh; },
                      [](int i) { mod()->setSavedValue<std::string>("snow-quality", aa::snow::qualityKey(i)); }, false);
        }

        // Row 6: lights and decorations.
        bool lights = snowLights(), decor = snowDecor();
        switchRow(winterHalfRect(6, 0), tr(T::SnowLights), lights, [lights] { mod()->setSavedValue<bool>("snow-lights", !lights); });
        switchRow(winterHalfRect(6, 1), tr(T::SnowDecor), decor, [decor] { mod()->setSavedValue<bool>("snow-decor", !decor); });
    }

    // A segmented control inside `r`: one solid accent pill marks the active choice.
    void segmented(CCRect r, int count, int active, std::function<aa::TextId(int)> name, std::function<void(int)> pick, bool track) {
        if (count <= 0) return;
        if (track) surface(m_pageDraw, r, r.size.height / 2, surfaceCard());
        float inset = track ? 2.f : 0.f;
        constexpr float gap = 3.f;
        float segW = (r.size.width - 2 * inset - gap * (count - 1)) / count;
        for (int i = 0; i < count; ++i) {
            CCRect seg{r.getMinX() + inset + i * (segW + gap), r.getMinY() + inset, segW, r.size.height - 2 * inset};
            bool on = i == active;
            button(seg, [this, on, i, name](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                if (on) roundRect(d, {0, 0, sz.width, sz.height}, sz.height / 2, c4(cAccent(), .92f), 1.f, c4(cAccentSoft(), .6f));
                label(tr(name(i)), FontKind::Body, 9.f, on ? cInk() : cSub(), sz / 2, {.5f, .5f}, face, sz.width - 4);
            }, [pick, i] { pick(i); }, 1.f);
        }
    }

    // A - value + capsule row whose value lives in the mod's saved values (the snow settings).
    void snowStepperRow(CCRect r, char const* name, char const* key, int value, int min, int max, int step) {
        m_noDrag.push_back(r);
        surface(m_pageDraw, r, r.size.height / 2, surfaceCard());
        label(name, FontKind::Body, 9.5f, cSub(), {r.getMinX() + 10, r.getMidY()}, {0.f, .5f}, nullptr, r.size.width - 104);
        CCRect cap{r.getMaxX() - 86, r.getMinY() + 1, 82, r.size.height - 2};
        surface(m_pageDraw, cap, cap.size.height / 2, surfaceInset(), 1.f, hairline(.09f));
        valueSlider(m_pageDraw, cap, (value - min) / static_cast<float>(std::max(1, max - min)), cAccent(), cAccentSoft());
        label(fmt::format("{}", value), FontKind::Body, 9.5f, cText(), {cap.getMidX(), cap.getMidY() + 2.4f}, {.5f, .5f}, nullptr, 30.f);
        for (int dir : {-1, 1}) {
            CCRect b{dir < 0 ? cap.getMinX() : cap.getMaxX() - 26, r.getMinY(), 26, r.size.height}; // the whole row height, easier to hit
            bool can = dir < 0 ? value > min : value < max;
            button(b, [dir, can](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                ccColor4F ink = c4(can ? cText() : cMute(), can ? .92f : .45f);
                float cx = sz.width / 2, cy = sz.height / 2 + 2.4f;
                d->drawSegment({cx - 3.5f, cy}, {cx + 3.5f, cy}, 1.f, ink);
                if (dir > 0) d->drawSegment({cx, cy - 3.5f}, {cx, cy + 3.5f}, 1.f, ink);
            }, [key, value, dir, min, max, step, can] {
                if (!can) return;
                mod()->setSavedValue<double>(key, static_cast<double>(std::clamp(value + dir * step, min, max)));
            }, 1.12f, nullptr, can);
        }
    }

    void footer() {
        m_draw->drawSegment({CX, FOOT}, {W - PAD, FOOT}, .5f, hairline(.07f));
        aa::TextId hints[] = {
            isMobile() ? T::HintMobile : T::HintPc,
            T::HintSpeed,
            T::HintModes,
            T::HintWave,
            T::HintSaved,
            T::HintStats,
            T::HintWinter,
        };
        std::string hint = tr(hints[m_tab]);
        if (m_tab == 3) { // the Wave page says which way it is set to steer
            hint = tr(mod()->getSettingValue<bool>("wave-control") ? T::HintWaveControl : T::HintWaveAuto);
        }
        if (m_tab == 0 && aa::liveView().active) {
            hint = tr(T::HintActive);
        }
        bool levelButtons = m_tab == 0 && aa::levelProfileAvailable();
        if (levelButtons) {
            hint = tr(T::HintSavedForLevel);
        }
        else if (m_tab == 0) {
            auto version = runningVersion();
            if (!version.empty()) {
                if (version[0] == 'v' || version[0] == 'V') version.erase(0, 1);
                hint += "  v" + version;
            }
        }
        float right = (m_tab == 1 ? resetRect().getMinX() : levelButtons ? levelSaveRect().getMinX() : settingsRect().getMinX()) - 10;
        label(hint, FontKind::Body, 9.5f, cMute(), {CX + 1, 13.5f}, {0.f, .5f}, nullptr, right - CX);
        if (m_tab == 1) {
            ghostButton(resetRect(), T::Recommended, [] {
                for (auto key : kPresetKeys) {
                    if (auto setting = mod()->getSetting(key)) setting->reset();
                }
                aa::toast(T::NotifRecommendedApplied, aa::ToastKind::Success, .8f);
            });
        }
        if (levelButtons) {
            ghostButton(levelSaveRect(), T::Save, [] {
                if (aa::saveLevelProfileNow()) aa::toast(T::NotifLevelSaved, aa::ToastKind::Success, .8f);
                else aa::toast(T::NotifCouldNotSave, aa::ToastKind::Warning, 1.2f);
            });
            ghostButton(levelResetRect(), tr(m_resetArm > 0.f ? T::Sure : T::ResetLevel), [this] {
                if (m_resetArm <= 0.f) {
                    m_resetArm = 2.5f;
                    aa::toast(T::NotifTapReset, aa::ToastKind::Info, 1.2f);
                    return;
                }
                m_resetArm = 0.f;
                if (aa::resetLevelProfileToDefault()) aa::toast(T::NotifLevelReset, aa::ToastKind::Success, .8f);
                else aa::toast(T::NotifCouldNotReset, aa::ToastKind::Warning, 1.2f);
            });
        }
        ghostButton(settingsRect(), T::AllSettings, [] { openSettingsPopup(mod()); });
    }

    // ---- tutorial ----

    void startTutorial() {
        goToStep(0);
    }

    void finishTutorial() {
        m_tut = -1;
        mod()->setSavedValue<bool>("tutorial-done", true);
        mod()->setSettingValue<bool>("replay-tutorial", false);
    }

    void goToStep(int step) {
        auto const& steps = tutorialSteps();
        if (step >= static_cast<int>(steps.size())) return finishTutorial();
        if (steps[step].tab != m_tab) {
            m_pillFrom = tabCenterY(m_tab);
            m_tab = steps[step].tab;
        }
        m_tut = step;
        m_tutTime = 0.f;
        auto t = steps[step].target;
        m_spotGoal = t.size.width > 0 ? grow(t, 4) : CCRect{W / 2, H / 2, 0, 0};
        m_dirty = true;
    }

    // the card goes below, above, right or left of the spotlight, whichever fits first
    static CCPoint cardOrigin(CCRect t, CCSize c) {
        float m = 6, gap = 6;
        CCPoint middle{(W - c.width) / 2, (H - c.height) / 2};
        if (t.size.width <= 0) return middle;
        float x = std::clamp(t.getMidX() - c.width / 2, m, W - m - c.width);
        float y = std::clamp(t.getMidY() - c.height / 2, m, H - m - c.height);
        if (t.getMinY() - gap - c.height >= 2) return {x, t.getMinY() - gap - c.height};
        if (t.getMaxY() + gap + c.height <= H - 2) return {x, t.getMaxY() + gap};
        if (t.getMaxX() + gap + c.width <= W - m) return {t.getMaxX() + gap, y};
        if (t.getMinX() - gap - c.width >= m) return {t.getMinX() - gap - c.width, y};
        return middle;
    }

    void tutorial() {
        m_menu->setEnabled(false); // only the card's buttons work during the tour
        if (m_pageMenu) m_pageMenu->setEnabled(false);
        auto const& steps = tutorialSteps();
        auto const& step = steps[m_tut];
        auto layer = CCNode::create();
        m_root->addChild(layer, 50);
        m_tutShade = drawNode();
        layer->addChild(m_tutShade);

        // the Bibata cursor points at the lit control; it is hidden on the steps with no target
        m_tutCursor = nullptr;
        m_tutTrailCount = 0;
        m_tutBlurGate = 0.f;
        if (auto cursor = CCSprite::create("cursor.png"_spr)) {
            if (auto texture = cursor->getTexture()) texture->setAntiAliasTexParameters();
            auto size = cursor->getContentSize();
            // the arrow tip in cursor.png is at pixel (28, 8) from its top-left corner
            float w = std::max(1.f, size.width), h = std::max(1.f, size.height);
            cursor->setAnchorPoint({28.f / w, (h - 8.f) / h});
            cursor->setScale(30.f / w);
            cursor->setVisible(false);
            // Fading copies follow the pointer at the same anchor and size. They sit above the
            // tutorial card (z 5), with the real pointer on top of them.
            for (int i = 0; i < kTutBlurCopies; ++i) {
                auto ghost = CCSprite::create("cursor.png"_spr);
                if (!ghost) continue;
                if (auto texture = ghost->getTexture()) texture->setAntiAliasTexParameters();
                ghost->setAnchorPoint(cursor->getAnchorPoint());
                ghost->setScale(cursor->getScale());
                ghost->setVisible(false);
                layer->addChild(ghost, 6);
                m_tutBlur[i] = ghost;
            }
            layer->addChild(cursor, 7); // above the card (z 5) and its blur copies (z 6)
            m_tutCursor = cursor;
        }

        CCSize cs{206, 92};
        auto origin = cardOrigin(grow(step.target, step.target.size.width > 0 ? 4 : 0), cs);
        m_tutCard = {origin.x, origin.y, cs.width, cs.height};
        auto card = CCNode::create();
        card->setContentSize(cs);
        card->setAnchorPoint({.5f, .5f});
        card->setPosition(origin + cs / 2);
        layer->addChild(card, 5);

        auto glow = drawNode();
        card->addChild(glow, -2);
        roundRect(glow, grow({0, 0, cs.width, cs.height}, 3), 14, c4(cAccent(), isGlass() ? .22f : .14f));
        auto d = drawNode();
        card->addChild(d, 0);
        surface(d, {0, 0, cs.width, cs.height}, 11,
                isGlass() ? (isChristmasTheme() ? ccc4f(.035f, .08f, .06f, .84f) : ccc4f(.03f, .028f, .045f, .82f)) : c4(cCard()), 1.25f, c4(cAccent(), .9f));
        auto rim = drawNode();
        card->addChild(rim, 1);
        if (isGlass()) roundRect(rim, {1, cs.height - 14, cs.width - 2, 13}, {10, 10, 0, 0}, hairline(.055f)); // the same lit edge, in miniature
        label(tr(step.title), FontKind::Display, 13.f, cText(), {14, cs.height - 16}, {0.f, .5f}, card, cs.width - 28);
        label(tr(isMobile() && step.mobileText != T::None ? step.mobileText : step.text), FontKind::Body, 10.5f, cSub(), {14, cs.height - 28}, {0.f, 1.f}, card,
              cs.width - 28);

        int count = static_cast<int>(steps.size());
        label(fmt::format("{} / {}", m_tut + 1, count), FontKind::Body, 10.f, cMute(), {14, 16}, {0.f, .5f}, card);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        card->addChild(menu, 10);
        bool last = m_tut == count - 1;
        button({cs.width - 14 - 46, 6, 46, 20}, [this, last](CCDrawNode* bd, CCNode* face) {
            auto sz = face->getContentSize();
            roundRect(bd, {0, 0, sz.width, sz.height}, sz.height / 2, c4(cAccent()));
            label(tr(last ? T::TutDone : T::TutNext), FontKind::Display, 10.f, cInk(), sz / 2, {.5f, .5f}, face, sz.width - 4);
        }, [this] { goToStep(m_tut + 1); }, 1.08f, menu);
        if (!last) {
            button({cs.width - 14 - 46 - 6 - 38, 6, 38, 20}, [this](CCDrawNode* bd, CCNode* face) {
                auto sz = face->getContentSize();
                surface(bd, {0, 0, sz.width, sz.height}, sz.height / 2, surfaceInset());
                label(tr(T::TutSkip), FontKind::Body, 10.5f, cSub(), sz / 2, {.5f, .5f}, face, sz.width - 4);
            }, [this] { finishTutorial(); }, 1.08f, menu);
        }

        card->setScale(.92f);
        card->runAction(CCEaseBackOut::create(CCScaleTo::create(.28f, 1.f)));
        tutorialFrame(0.f);
    }

    // a shade with a hole that glides to the target
    void tutorialFrame(float dt) {
        if (!m_tutShade) return;
        m_tutTime += dt;
        float k = 1.f - std::exp(-dt * 12.f);
        m_spot.origin = m_spot.origin + (m_spotGoal.origin - m_spot.origin) * k;
        m_spot.size = CCSize{m_spot.size.width + (m_spotGoal.size.width - m_spot.size.width) * k,
                             m_spot.size.height + (m_spotGoal.size.height - m_spot.size.height) * k};

        auto shade = ccc4f(0, 0, 0, .6f);
        auto s = m_spot;
        m_tutShade->clear();
        if (s.size.width < 2 || s.size.height < 2) {
            roundRect(m_tutShade, {0, 0, W, H}, 14, shade);
        }
        else {
            roundRect(m_tutShade, {0, s.getMaxY(), W, H - s.getMaxY()}, {14, 14, 0, 0}, shade);
            roundRect(m_tutShade, {0, 0, W, s.getMinY()}, {0, 0, 14, 14}, shade);
            roundRect(m_tutShade, {0, s.getMinY(), s.getMinX(), s.size.height}, 0, shade);
            roundRect(m_tutShade, {s.getMaxX(), s.getMinY(), W - s.getMaxX(), s.size.height}, 0, shade);
            float pulse = .5f + .5f * std::sin(m_tutTime * 4.f);
            roundRect(m_tutShade, grow(s, 4), 10, {0, 0, 0, 0}, 1.f, c4(cAccent(), .12f + .18f * pulse));
            roundRect(m_tutShade, grow(s, 1.5f), 8, {0, 0, 0, 0}, 1.5f, c4(cAccent()));
        }
        placeTutorialCursor(s, dt);
    }

    // Put the Bibata arrow at a corner of the lit control. The sprite is mirrored to match
    // the corner, so its tip always points at the control. The arrow sits above the tutorial
    // card and picks the corner with the least overlap with the card.
    void placeTutorialCursor(CCRect const& s, float dt) {
        if (!m_tutCursor) return;
        bool hasTarget = m_spotGoal.size.width >= 2.f && m_spotGoal.size.height >= 2.f;
        bool point = hasTarget && s.size.width >= 2.f && s.size.height >= 2.f;
        m_tutCursor->setVisible(point);
        if (!point) {
            for (auto* ghost : m_tutBlur) if (ghost) ghost->setVisible(false);
            m_tutTrailCount = 0;
            m_tutBlurGate = 0.f;
            return;
        }

        constexpr float gap = 5.f, edge = 2.f;
        // arrow body around its tip, in panel units for a 30-unit-wide pointer
        constexpr float right = 20.f, left = 3.f, down = 27.f, up = 1.f;
        static constexpr bool kFlipX[4] = {false, true, false, true};
        static constexpr bool kFlipY[4] = {false, false, true, true};

        auto bodyOf = [&](CCPoint tip, bool fx, bool fy) {
            float x0 = fx ? tip.x - right : tip.x - left;
            float x1 = fx ? tip.x + left : tip.x + right;
            float y0 = fy ? tip.y - up : tip.y - down;
            float y1 = fy ? tip.y + down : tip.y + up;
            return CCRect{x0, y0, x1 - x0, y1 - y0};
        };
        auto fitX = [&](CCPoint& tip, bool fx, bool fy) {
            auto b = bodyOf(tip, fx, fy);
            if (b.getMinX() < edge) tip.x += edge - b.getMinX();
            else if (b.getMaxX() > W - edge) tip.x -= b.getMaxX() - (W - edge);
        };
        auto overlap = [](CCRect a, CCRect b) {
            float w = std::min(a.getMaxX(), b.getMaxX()) - std::max(a.getMinX(), b.getMinX());
            float h = std::min(a.getMaxY(), b.getMaxY()) - std::max(a.getMinY(), b.getMinY());
            return (w > 0.f && h > 0.f) ? w * h : 0.f;
        };
        auto cornerTip = [&](CCRect const& r, int corner) {
            if (corner == 0) return CCPoint{r.getMaxX() + gap, r.getMinY() - gap}; // below right
            if (corner == 1) return CCPoint{r.getMinX() - gap, r.getMinY() - gap}; // below left
            if (corner == 2) return CCPoint{r.getMaxX() + gap, r.getMaxY() + gap}; // above right
            return CCPoint{r.getMinX() - gap, r.getMaxY() + gap};                   // above left
        };

        // Choose the corner from the settled spotlight so the choice does not flicker
        // while the spotlight glides between steps.
        int best = 0;
        float bestScore = 1e30f;
        for (int i = 0; i < 4; ++i) {
            bool fx = kFlipX[i], fy = kFlipY[i];
            CCPoint tip = cornerTip(m_spotGoal, i);
            fitX(tip, fx, fy);
            auto b = bodyOf(tip, fx, fy);
            if (b.getMinY() < edge || b.getMaxY() > H - edge || b.getMinX() < edge - .5f || b.getMaxX() > W - edge + .5f) continue;
            float score = overlap(b, m_tutCard) * 4.f + overlap(b, m_spotGoal) * 1.5f + i * .01f;
            if (score < bestScore) {
                bestScore = score;
                best = i;
            }
        }

        bool fx = kFlipX[best], fy = kFlipY[best];
        CCPoint tip = cornerTip(s, best);
        fitX(tip, fx, fy);
        // Keep the arrow inside the card vertically too while the spotlight glides.
        auto b = bodyOf(tip, fx, fy);
        if (b.getMinY() < edge) tip.y += edge - b.getMinY();
        if (b.getMaxY() > H - edge) tip.y -= b.getMaxY() - (H - edge);
        float scale = 30.f / std::max(1.f, m_tutCursor->getContentSize().width);
        m_tutCursor->setScaleX(fx ? -scale : scale);
        m_tutCursor->setScaleY(fy ? -scale : scale);
        float bob = std::sin(m_tutTime * 5.f);
        CCPoint at{tip.x + bob * 1.2f, tip.y + bob * 1.6f};
        m_tutCursor->setPosition(at);
        updateTutorialBlur(at, scale, fx, fy, dt);
    }

    // Record the pointer's path and place the fading copies on it. The copies are evenly
    // spaced in time behind the pointer, so the blur stays smooth at any frame rate.
    void updateTutorialBlur(CCPoint pos, float scale, bool fx, bool fy, float dt) {
        float span = std::clamp(dt, 0.f, .05f);
        if (m_tutTrailCount > 0 && m_tutTime <= m_tutTrail[m_tutTrailCount - 1].time + 1e-5f) {
            m_tutTrail[m_tutTrailCount - 1].pos = pos;
        } else {
            if (m_tutTrailCount == kTutBlurHistory) {
                for (int i = 1; i < kTutBlurHistory; ++i) m_tutTrail[i - 1] = m_tutTrail[i];
                --m_tutTrailCount;
            }
            m_tutTrail[m_tutTrailCount].time = m_tutTime;
            m_tutTrail[m_tutTrailCount].pos = pos;
            ++m_tutTrailCount;
        }
        int drop = 0;
        while (drop + 1 < m_tutTrailCount && m_tutTrail[drop + 1].time < m_tutTime - kTutBlurWindow - .02f) ++drop;
        if (drop > 0) {
            for (int i = drop; i < m_tutTrailCount; ++i) m_tutTrail[i - drop] = m_tutTrail[i];
            m_tutTrailCount -= drop;
        }

        // Only blur while the pointer really travels; the gentle bob at rest must stay sharp.
        float target = 0.f;
        if (m_tutTrailCount >= 2) {
            float past = m_tutTime - m_tutTrail[0].time;
            if (past > .001f) {
                float dx = pos.x - m_tutTrail[0].pos.x, dy = pos.y - m_tutTrail[0].pos.y;
                float speed = std::sqrt(dx * dx + dy * dy) / past;
                target = std::clamp((speed - 22.f) / 120.f, 0.f, 1.f);
            }
        }
        if (span > .0001f) m_tutBlurGate += (target - m_tutBlurGate) * (1.f - std::exp(-span * 24.f));

        auto posAt = [&](float when) {
            if (when <= m_tutTrail[0].time) return m_tutTrail[0].pos;
            if (when >= m_tutTrail[m_tutTrailCount - 1].time) return m_tutTrail[m_tutTrailCount - 1].pos;
            for (int i = 1; i < m_tutTrailCount; ++i) {
                if (m_tutTrail[i].time < when) continue;
                auto const& a = m_tutTrail[i - 1];
                auto const& b = m_tutTrail[i];
                float f = (when - a.time) / std::max(1e-5f, b.time - a.time);
                return a.pos + (b.pos - a.pos) * f;
            }
            return m_tutTrail[m_tutTrailCount - 1].pos;
        };

        for (int i = 0; i < kTutBlurCopies; ++i) {
            auto* ghost = m_tutBlur[i];
            if (!ghost) continue;
            float age = kTutBlurWindow * (i + 1.f) / (kTutBlurCopies + 1.f);
            ghost->setScaleX(fx ? -scale : scale);
            ghost->setScaleY(fy ? -scale : scale);
            ghost->setPosition(posAt(m_tutTime - age));
            float fade = 1.f - (i + 1.f) / (kTutBlurCopies + 1.f);
            float alpha = m_tutBlurGate * .46f * std::pow(fade, 1.6f);
            int opacity = static_cast<int>(std::clamp(alpha, 0.f, 1.f) * 255.f + .5f);
            ghost->setOpacity(static_cast<unsigned char>(opacity));
            ghost->setVisible(opacity > 0);
        }
    }

    static bool sameRect(CCRect const& a, CCRect const& b) {
        return std::abs(a.origin.x - b.origin.x) < .01f && std::abs(a.origin.y - b.origin.y) < .01f &&
               std::abs(a.size.width - b.size.width) < .01f && std::abs(a.size.height - b.size.height) < .01f;
    }

    // A soft jiggle on the control that was just clicked or tapped: a quick dip, a clear
    // overshoot and a side-to-side tilt that rocks a few times before it settles. It works in
    // every theme and stays on the control even though the panel rebuilds its menu right after
    // the tap.
    void stepJiggle(float dt) {
        if (m_jiggleTime < 0.f) return;
        constexpr float life = .80f, decay = 6.2f, speed = 19.f;
        m_jiggleTime += std::max(0.f, dt);
        if (m_jiggleTime >= life) {
            if (m_jiggleFace) {
                m_jiggleFace->setScale(1.f);
                m_jiggleFace->setRotation(0.f);
                m_jiggleFace = nullptr;
            }
            m_jiggleTime = -1.f;
            return;
        }
        if (!m_jiggleFace) return;
        // Small controls bounce more than wide rows, so a whole switch row does not wobble hard.
        float big = std::max({m_jiggleRect.size.width, m_jiggleRect.size.height, 1.f});
        float fit = std::clamp(90.f / big, .5f, 1.f);
        float wave = std::exp(-m_jiggleTime * decay) * std::sin(m_jiggleTime * speed);
        m_jiggleFace->setScale(1.f - .19f * fit * wave);
        m_jiggleFace->setRotation(5.5f * fit * m_jiggleDir * wave);
    }

    void update(float dt) override {
        // Closing: shrink smoothly, then let the popup go.
        if (m_closeAnim) {
            m_closeTime += std::min(std::max(dt, 0.f), .05f);
            float k = std::clamp(m_closeTime / .14f, 0.f, 1.f);
            if (m_anim) m_anim->setScale(1.f - .10f * k * k);
            if (k >= 1.f) {
                m_closeAnim = false;
                Popup::onClose(nullptr);
            }
            return;
        }
        // A rotated phone or a resized desktop window gets the panel laid out again.
        {
            auto win = CCDirector::get()->getWinSize();
            if (std::abs(win.width - m_builtFor.width) > 1.f || std::abs(win.height - m_builtFor.height) > 1.f) m_dirty = true;
        }

        if (m_resetArm > 0.f) {
            m_resetArm -= dt;
            if (m_resetArm <= 0.f) {
                m_resetArm = 0.f;
                m_dirty = true;
            }
        }
        if (m_savedArm > 0.f) {
            m_savedArm -= dt;
            if (m_savedArm <= 0.f) {
                disarmSaved();
                m_dirty = true;
            }
        }
        m_profileCheck -= dt;
        if (m_profileCheck <= 0.f) {
            m_profileCheck = aa::kProfileSaveInterval;
            if (aa::levelProfileAvailable()) aa::flushLevelProfile();
            else aa::refreshDefaultProfile();
        }

        // Glass only: the cursor lifts the card a little, and a tap squashes it. This is real time
        // integration, not a fixed action, so two fast taps add up. Hover exists on desktop only;
        // on a phone the spring simply rests at 1.
        if (isGlass()) {
            float step = std::min(std::max(dt, 0.f), .05f);
#ifdef GEODE_IS_DESKTOP
            if (m_root) {
                auto mouse = geode::cocos::getMousePos();
                aa::glass::pointer(mouse);
                CCPoint local = m_root->convertToNodeSpace(mouse);
                m_hoverTarget = local.x >= 0.f && local.x <= W && local.y >= 0.f && local.y <= H ? 1.012f : 1.f;
            }
#endif
            aa::glass::step(dt);
            m_glassRetry -= dt;
            if (m_glassRetry <= 0.f) {
                // The scene scan walks the pause layer, so do it twice a second, not every frame.
                m_glassRetry = .5f;
                if (!anotherPopupOpen()) {
                    if (!m_glassSession) {
                        m_glassSession = true;
                        aa::glass::beginSession(this);
                    }
                    else if (aa::glass::stale()) aa::glass::beginSession(this); // scene, size or GL objects changed
                    else if (!aa::glass::ready()) aa::glass::request(this);
                }
            }
            m_springV += ((m_hoverTarget - m_spring) * 260.f - m_springV * 26.f) * step;
            m_spring = std::clamp(m_spring + m_springV * step, .90f, 1.06f);
            applyCardSpring();
        }
        // Christmas: step the snow and the lights while the panel is open. The pointer (mouse
        // hover on desktop, the last touch on a phone) only nudges nearby flakes; it never
        // changes what a tap does. The snow stops as soon as the panel is removed from the scene.
        if (isChristmasTheme() && m_snow && m_snow->getParent() == m_root) {
            bool pointerOn = false;
            CCPoint pointer{0.f, 0.f};
            if (m_snowPointerHold > 0.f) {
                m_snowPointerHold -= dt;
                pointerOn = true;
                pointer = m_snowPointer;
            }
#ifdef GEODE_IS_DESKTOP
            if (!pointerOn && m_root) {
                CCPoint mouse = geode::cocos::getMousePos();
                pointer = m_root->convertToNodeSpace(mouse);
                pointerOn = pointer.x >= 0.f && pointer.x <= W && pointer.y >= 0.f && pointer.y <= H;
            }
#endif
            m_snow->setPointer(pointer, pointerOn);
            m_snow->step(dt);
            if (m_decor) m_decor->step(dt);

            // Automatic quality scaling: a device that stays clearly below 26 fps while the
            // panel is open loses one snow quality step (never more than the setting allows).
            float span = std::min(std::max(dt, 0.f), .2f);
            m_snowFrame = m_snowFrame <= 0.f ? span : m_snowFrame + (span - m_snowFrame) * .06f;
            if (m_snowFrame > 1.f / 26.f) {
                m_snowSlow += span;
                if (m_snowSlow > 2.5f && m_snowAutoCap > 0) {
                    --m_snowAutoCap;
                    m_snowSlow = 0.f;
                    auto snow = loadSnowSettings();
                    snow.quality = std::min(snow.quality, m_snowAutoCap);
                    m_snow->apply(snow);
                    geode::log::info("Christmas snow: slow frames, snow quality capped to {}", aa::snow::qualityKey(m_snowAutoCap));
                }
            } else {
                m_snowSlow = std::max(0.f, m_snowSlow - span * .5f);
            }
        }
        stepPan(dt);
        if (m_tut >= 0) tutorialFrame(dt);
        m_clock += dt;
        if (!m_dirty && m_clock >= .1f) {
            m_clock = 0.f;
            if (aa::currentLanguage() != g_lang) m_dirty = true; // the Language setting changed
            else if (m_tab == 0) {
                auto live = aa::liveView();
                if (live.active != m_seenActive || live.enabled != m_seenEnabled || aa::eventCount() != m_seenLog) m_dirty = true;
                else if (m_cpsLabel) m_cpsLabel->setString(cpsText(live).c_str());
            }
            else if (m_tab == 5) {
                auto live = aa::liveView();
                if (!(live.calib == m_seenCalib)) m_dirty = true; // readings changed while Stats is open
            }
        }
        if (m_dirty) {
            m_dirty = false;
            build();
        }
        stepJiggle(dt);
    }
};

} // namespace

void aa::togglePanel() {
    if (AAPanel::s_open) return AAPanel::s_open->close();
    if (auto pl = PlayLayer::get(); pl && !pl->m_isPaused) pl->pauseGame(false); // don't fly blind behind the panel
    if (auto panel = AAPanel::create()) panel->show();
}

bool aa::panelOpen() {
    return AAPanel::s_open != nullptr;
}
