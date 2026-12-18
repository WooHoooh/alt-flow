// Spatial UI drawing and typography helpers. See SpatialUI.hpp for the contract.

#include "SpatialUI.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace cocos2d;
using namespace geode::prelude;

namespace aa::spatial {
namespace {

// Build the outline of a rounded rectangle in counter-clockwise order. The caller supplies room
// for at least 4 * 11 points. Returns the number of points written.
int roundedOutline(CCRect const& rect, float radius, CCPoint* points) {
    float x = rect.getMinX();
    float y = rect.getMinY();
    float w = rect.size.width;
    float h = rect.size.height;
    float r = std::clamp(radius, 0.f, std::min(w, h) * 0.5f);

    if (r <= 0.01f) {
        points[0] = CCPoint(x, y);
        points[1] = CCPoint(x + w, y);
        points[2] = CCPoint(x + w, y + h);
        points[3] = CCPoint(x, y + h);
        return 4;
    }

    int seg = r >= 12.f ? 10 : 8;
    CCPoint centres[4] = {
        {x + w - r, y + h - r}, // top-right
        {x + r, y + h - r},     // top-left
        {x + r, y + r},         // bottom-left
        {x + w - r, y + r},     // bottom-right
    };
    constexpr float halfTurn = kPi * 0.5f;
    int count = 0;
    for (int c = 0; c < 4; ++c) {
        float base = c * halfTurn;
        for (int i = 0; i <= seg; ++i) {
            if (c > 0 && i == 0) continue; // the last point of the previous arc is the same
            float a = base + (static_cast<float>(i) / static_cast<float>(seg)) * halfTurn;
            points[count++] = CCPoint(
                centres[c].x + std::cos(a) * r,
                centres[c].y + std::sin(a) * r
            );
        }
    }
    return count;
}

ccColor4F blendColor(ccColor3B from, ccColor3B to, float t, float alpha) {
    return ccc4f(
        lerp(from.r / 255.f, to.r / 255.f, t),
        lerp(from.g / 255.f, to.g / 255.f, t),
        lerp(from.b / 255.f, to.b / 255.f, t),
        clamp01(alpha)
    );
}

char const* customFontFile(FontKind kind) {
    // Geode copies every resources.files entry to resources/<mod id>/ by basename, so the
    // packaged font sits next to its PNG and `_spr` resolves to that installed path.
    return kind == FontKind::Display ? "afterflow-display.fnt"_spr
                                     : "afterflow-body.fnt"_spr;
}

char const* customPageFile(FontKind kind) {
    return kind == FontKind::Display ? "afterflow-display.png"_spr
                                     : "afterflow-body.png"_spr;
}

char const* fallbackFontFile(FontKind kind) {
    return kind == FontKind::Display ? "bigFont.fnt" : "chatFont.fnt";
}

// Cocos 2.2's CCLabelBMFont can assert or double-free the label when a .fnt file, or the PNG
// page named inside it, is missing. Check both files before handing the custom font to Cocos.
bool customFontInstalled(FontKind kind) {
    return geode::cocos::fileExistsInSearchPaths(customFontFile(kind)) &&
           geode::cocos::fileExistsInSearchPaths(customPageFile(kind));
}

struct FontCache {
    bool ready = false;
    bool custom = false;
    bool fallback = false; // GD's own font file exists and can be used
    float lineHeight = 0.f;
};

FontCache& cacheFor(FontKind kind) {
    static FontCache caches[2];
    return caches[kind == FontKind::Display ? 0 : 1];
}

void ensureFont(FontKind kind) {
    FontCache& cache = cacheFor(kind);
    if (cache.ready) return;
    cache.ready = true;
    cache.fallback = geode::cocos::fileExistsInSearchPaths(fallbackFontFile(kind));

    if (customFontInstalled(kind)) {
        if (auto* probe = CCLabelBMFont::create("Ag", customFontFile(kind))) {
            float h = probe->getContentSize().height;
            if (h > 1.f) {
                cache.custom = true;
                cache.lineHeight = h;
                return;
            }
        }
    }
    cache.custom = false;
    float fallbackHeight = kind == FontKind::Display ? 40.f : 30.f;
    if (cache.fallback) {
        if (auto* probe = CCLabelBMFont::create("Ag", fallbackFontFile(kind))) {
            float h = probe->getContentSize().height;
            if (h > 1.f) fallbackHeight = h;
        }
    }
    cache.lineHeight = fallbackHeight;
}

} // namespace

// ---- rounded shapes ----

void roundRect(CCDrawNode* d, CCRect const& rect, float radius, ccColor4F fill, float border,
               ccColor4F edge) {
    if (!d) return;
    if (!(rect.size.width > 0.f) || !(rect.size.height > 0.f)) return;
    CCPoint points[4 * 11];
    int count = roundedOutline(rect, radius, points);
    bool hasBorder = border > 0.f && edge.a > 0.0001f;
    d->drawPolygon(points, static_cast<unsigned int>(count), fill,
                   hasBorder ? border : 0.f, hasBorder ? edge : fill);
}

void glow(CCDrawNode* d, CCRect const& rect, float radius, ccColor3B tint, float strength) {
    if (!d || strength <= 0.f) return;
    if (!(rect.size.width > 0.f) || !(rect.size.height > 0.f)) return;
    float s = std::clamp(strength, 0.f, 1.5f);
    // Outer (widest, faintest) first, then the tighter layers, so the glow is brightest near the
    // shape and fades outward. Only three extra flat draws, never a blur pass.
    static constexpr float kSpread[3] = {3.75f, 2.5f, 1.25f};
    static constexpr float kAlpha[3] = {0.030f, 0.052f, 0.080f};
    for (int i = 0; i < 3; ++i) {
        float spread = kSpread[i];
        CCRect layer(rect.getMinX() - spread, rect.getMinY() - spread,
                     rect.size.width + spread * 2.f, rect.size.height + spread * 2.f);
        roundRect(d, layer, radius + spread, color(tint, kAlpha[i] * s));
    }
}

// ---- controls ----

void drawSwitch(CCDrawNode* d, CCRect const& track, float progress, bool enabled) {
    if (!d) return;
    d->clear();
    float w = track.size.width;
    float h = track.size.height;
    if (!(w > 0.f) || !(h > 0.f)) return;

    float p = clamp01(progress);
    float e = easeOutCubic(p);
    float r = h * 0.5f;

    ccColor3B off = colorTrackOff();
    ccColor3B on = colorAccent();
    if (enabled) {
        glow(d, track, r, on, e * 0.95f);
    }

    ccColor4F fill;
    float borderAlpha = 0.12f;
    if (enabled) {
        fill = blendColor(off, on, e, lerp(0.80f, 0.94f, e));
        borderAlpha = lerp(0.12f, 0.30f, e);
    } else {
        fill = color(off, 0.45f);
        borderAlpha = 0.06f;
    }
    roundRect(d, track, r, fill, 1.f, white(borderAlpha));

    // A faint top sheen makes the active track read as glass rather than flat paint.
    if (enabled && e > 0.02f) {
        float inset = std::min(w * 0.22f, h * 0.7f);
        float sheenW = std::max(0.f, w - inset * 2.f);
        float sheenH = std::max(1.f, h * 0.09f);
        if (sheenW > 1.f) {
            roundRect(d, CCRect(track.getMinX() + inset, track.getMinY() + h * 0.68f, sheenW, sheenH),
                      sheenH * 0.5f, white(0.20f * e));
        }
    }

    // Thumb: its centre travels between the two pill end centres.
    float thumbR = std::max(1.f, h * 0.5f - 2.5f);
    float left = track.getMinX() + r;
    float right = track.getMaxX() - r;
    float cx = sliderThumbX(left, right, e);
    float cy = track.getMidY();

    d->drawCircle(CCPoint(cx, cy - 0.3f), thumbR + 1.f,
                  ccc4f(0.f, 0.f, 0.f, enabled ? 0.22f : 0.12f), 0, {0.f, 0.f, 0.f, 0.f}, 24);
    ccColor4F thumbFill = enabled ? blendColor(hex(0xCBD5E1), hex(kColorText), e, 1.f)
                                  : color(colorSlate(), 0.85f);
    d->drawCircle(CCPoint(cx, cy), thumbR, thumbFill, 0, {0.f, 0.f, 0.f, 0.f}, 24);
    d->drawCircle(CCPoint(cx - thumbR * 0.28f, cy + thumbR * 0.28f), std::max(0.6f, thumbR * 0.26f),
                  ccc4f(1.f, 1.f, 1.f, enabled ? 0.36f : 0.14f), 0, {0.f, 0.f, 0.f, 0.f}, 12);
}

void drawSlider(CCDrawNode* d, CCRect const& track, float progress, bool enabled, float thumbRadius) {
    if (!d) return;
    d->clear();
    float w = track.size.width;
    if (!(w > 0.f) || !(track.size.height > 0.f)) return;

    float p = clamp01(progress);
    float cy = track.getMidY();
    float x = track.getMinX();
    float maxX = track.getMaxX();
    float barH = std::min(4.f, std::max(1.5f, track.size.height));
    float maxThumb = std::max(2.f, std::min(w * 0.5f, 12.f));
    float thumbR = std::clamp(thumbRadius, 2.f, maxThumb);
    float left = x + std::min(thumbR, w * 0.5f);
    float right = maxX - std::min(thumbR, w * 0.5f);
    if (right < left) right = left;
    float cx = sliderThumbX(left, right, p);

    // Track background.
    CCRect bar(x, cy - barH * 0.5f, w, barH);
    ccColor4F base = enabled ? color(colorMuted(), 0.24f) : color(colorMuted(), 0.14f);
    roundRect(d, bar, barH * 0.5f, base, 0.8f, white(enabled ? 0.10f : 0.05f));

    // Accent fill from the left end to the thumb centre. At rest it hides behind the thumb.
    float fillW = cx - x;
    if (fillW > 0.5f) {
        CCRect fillBar(x, cy - barH * 0.5f, fillW, barH);
        if (enabled && p > 0.002f) {
            glow(d, fillBar, barH * 0.5f, colorAccent(), p * 0.85f);
        }
        ccColor4F fill = enabled ? color(colorAccent(), 0.95f) : color(colorSlate(), 0.55f);
        roundRect(d, fillBar, std::min(barH * 0.5f, fillW * 0.5f), fill);
    }

    // Thumb glow, shadow, body and ring.
    CCRect thumbBox(cx - thumbR, cy - thumbR, thumbR * 2.f, thumbR * 2.f);
    if (enabled) {
        glow(d, thumbBox, thumbR, colorAccent(), 0.45f + 0.45f * p);
    }
    d->drawCircle(CCPoint(cx, cy - 0.4f), thumbR + 1.2f, ccc4f(0.f, 0.f, 0.f, 0.28f),
                  0, {0.f, 0.f, 0.f, 0.f}, 24);
    ccColor3B ring = enabled ? colorAccentBright() : colorSlate();
    ccColor4F thumbFill = enabled ? color(colorText(), 1.f) : color(colorMuted(), 0.85f);
    d->drawCircle(CCPoint(cx, cy), thumbR, thumbFill, enabled ? 1.6f : 1.1f,
                  color(ring, enabled ? 0.95f : 0.45f), 28);
}

// ---- icons ----

void drawResetIcon(CCDrawNode* d, CCSize const& size, ccColor3B tint, float alpha) {
    if (!d) return;
    float s = std::min(size.width, size.height);
    if (!(s > 0.f)) return;
    CCPoint c(size.width * 0.5f, size.height * 0.5f);
    ccColor4F ink = color(tint, alpha);
    float ring = s * 0.205f;
    d->drawCircle(c, ring, {0.f, 0.f, 0.f, 0.f}, std::max(1.f, s * 0.046f), ink, 24);
    d->drawCircle(c, std::max(1.f, s * 0.055f), ink, 0, {0.f, 0.f, 0.f, 0.f}, 12);
    for (int i = 0; i < 4; ++i) {
        float a = i * kPi * 0.5f;
        CCPoint from(c.x + std::cos(a) * (ring + s * 0.055f), c.y + std::sin(a) * (ring + s * 0.055f));
        CCPoint to(c.x + std::cos(a) * (ring + s * 0.130f), c.y + std::sin(a) * (ring + s * 0.130f));
        d->drawSegment(from, to, std::max(0.75f, s * 0.038f), ink);
    }
}

void drawCloseIcon(CCDrawNode* d, CCSize const& size, ccColor3B tint, float alpha) {
    if (!d) return;
    float s = std::min(size.width, size.height);
    if (!(s > 0.f)) return;
    CCPoint c(size.width * 0.5f, size.height * 0.5f);
    float arm = s * 0.15f;
    float thickness = std::max(0.8f, s * 0.040f);
    ccColor4F ink = color(tint, alpha);
    d->drawSegment(CCPoint(c.x - arm, c.y - arm), CCPoint(c.x + arm, c.y + arm), thickness, ink);
    d->drawSegment(CCPoint(c.x - arm, c.y + arm), CCPoint(c.x + arm, c.y - arm), thickness, ink);
}

void drawHelpGlyph(CCDrawNode* d, CCSize const& size, ccColor3B tint, float alpha) {
    if (!d) return;
    float s = std::min(size.width, size.height);
    if (!(s > 0.f)) return;
    float cx = size.width * 0.5f;
    float cy = size.height * 0.5f;
    ccColor4F ink = color(tint, alpha);
    float thickness = std::max(0.8f, s * 0.042f);

    // The hook: an arc from the left, over the top and down to the right, then the stem.
    CCPoint arcCentre(cx, cy + s * 0.10f);
    float radius = s * 0.19f;
    constexpr int kSegments = 10;
    CCPoint previous(0.f, 0.f);
    for (int i = 0; i <= kSegments; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kSegments);
        float angle = (205.f + (-40.f - 205.f) * t) * kPi / 180.f;
        CCPoint point(arcCentre.x + std::cos(angle) * radius, arcCentre.y + std::sin(angle) * radius);
        if (i > 0) d->drawSegment(previous, point, thickness, ink);
        previous = point;
    }
    CCPoint bend(cx + s * 0.07f, cy - s * 0.06f);
    CCPoint stem(cx, cy - s * 0.14f);
    d->drawSegment(previous, bend, thickness, ink);
    d->drawSegment(bend, stem, thickness, ink);
    d->drawCircle(CCPoint(cx, cy - s * 0.285f), std::max(1.f, s * 0.055f), ink, 0, {0.f, 0.f, 0.f, 0.f}, 14);
}

void drawCheck(CCDrawNode* d, CCSize const& size, ccColor3B tint, float alpha) {
    if (!d) return;
    float s = std::min(size.width, size.height);
    if (!(s > 0.f)) return;
    float cx = size.width * 0.5f;
    float cy = size.height * 0.5f;
    float thickness = std::max(0.9f, s * 0.050f);
    ccColor4F ink = color(tint, alpha);
    CCPoint a(cx - s * 0.24f, cy - s * 0.01f);
    CCPoint b(cx - s * 0.07f, cy - s * 0.17f);
    CCPoint c(cx + s * 0.26f, cy + s * 0.17f);
    d->drawSegment(a, b, thickness, ink);
    d->drawSegment(b, c, thickness, ink);
}

// ---- typography ----

float fontLineHeight(FontKind kind) {
    ensureFont(kind);
    return cacheFor(kind).lineHeight;
}

CCLabelBMFont* createLabel(std::string const& text, FontKind kind, float fontSize, ccColor3B colour,
                           float maxWidth) {
    ensureFont(kind);
    FontCache& cache = cacheFor(kind);

    CCLabelBMFont* label = nullptr;
    if (cache.custom) {
        label = CCLabelBMFont::create(text.c_str(), customFontFile(kind));
        if (!label) {
            // The font was checked at startup but failed now. Switch to the checked GD fallback
            // for this and later labels instead of asking Cocos to parse a missing file again.
            cache.custom = false;
            if (cache.fallback) {
                if (auto* probe = CCLabelBMFont::create("Ag", fallbackFontFile(kind))) {
                    float h = probe->getContentSize().height;
                    if (h > 1.f) cache.lineHeight = h;
                }
            }
        }
    }
    if (!label && cache.fallback) {
        label = CCLabelBMFont::create(text.c_str(), fallbackFontFile(kind));
    }
    if (!label) return nullptr;

    float size = std::max(1.f, fontSize);
    float scale = std::max(0.01f, size * 1.45f / std::max(1.f, cache.lineHeight));
    label->setScale(scale);
    label->setColor(colour);
    if (maxWidth > 0.5f) {
        limitNodeWidth(label, maxWidth, label->getScale(), 0.02f);
    }
    return label;
}

} // namespace aa::spatial
