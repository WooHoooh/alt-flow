// Christmas Wonderland decoration layer. See ChristmasTheme.hpp for the layer contract.

#include "ChristmasTheme.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/platform/CCGL.h>

#include <algorithm>
#include <cmath>

using namespace cocos2d;

namespace aa {
namespace {

constexpr float kPi = 3.14159265f;

ccColor3B hexColor(int rgb) {
    return ccc3((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}

ccColor4F colour(ccColor3B c, float a = 1.f) {
    return ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, a);
}

ccColor4F rgba(int rgb, float a) {
    return colour(hexColor(rgb), a);
}

// One evergreen needle stroke from `from` along `angle`.
void needle(CCDrawNode* d, CCPoint from, float angle, float length, ccColor4F col, float width = 0.7f) {
    CCPoint to{from.x + std::cos(angle) * length, from.y + std::sin(angle) * length};
    d->drawSegment(from, to, width, col);
}

// A pointer leaf as a four-point diamond from `base` along `angle`, with a light mid vein.
void leaf(CCDrawNode* d, CCPoint base, float angle, float length, float halfWidth, ccColor4F fill, ccColor4F vein) {
    CCPoint dir{std::cos(angle), std::sin(angle)};
    CCPoint side{-dir.y, dir.x};
    CCPoint mid = base + dir * (length * 0.42f);
    CCPoint pts[4] = {
        base,
        mid + side * halfWidth,
        base + dir * length,
        mid - side * halfWidth,
    };
    d->drawPolygon(pts, 4, fill, 0.f, fill);
    d->drawSegment(base + dir * (length * 0.12f), base + dir * (length * 0.84f), 0.45f, vein);
}

// A four-point sparkle star (a quilt of two thin triangles).
void star4(CCDrawNode* d, CCPoint c, float outer, float inner, ccColor4F fill) {
    CCPoint pts[8];
    for (int i = 0; i < 8; ++i) {
        float r = (i % 2 == 0) ? outer : inner;
        float a = 1.5707963f + i * (kPi / 4.f);
        pts[i] = CCPoint(c.x + std::cos(a) * r, c.y + std::sin(a) * r);
    }
    d->drawPolygon(pts, 8, fill, 0.f, fill);
}

} // namespace

ChristmasDecor* ChristmasDecor::create(CCSize area) {
    auto* decor = new ChristmasDecor();
    if (decor->init(area)) {
        decor->autorelease();
        return decor;
    }
    delete decor;
    return nullptr;
}

bool ChristmasDecor::init(CCSize area) {
    if (!CCNode::init()) return false;
    m_area = area;
    setContentSize(area);
    setAnchorPoint({0.f, 0.f});
    setPosition({0.f, 0.f});
    m_static = CCDrawNode::create();
    if (m_static) {
        m_static->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        addChild(m_static, 0);
    }
    m_glow = CCDrawNode::create();
    if (m_glow) {
        m_glow->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        addChild(m_glow, 1);
    }
    rebuildStatic();
    drawGlow();
    return true;
}

void ChristmasDecor::apply(bool lights, bool decor, bool animate) {
    bool changed = lights != m_lights || decor != m_decor;
    m_lights = lights;
    m_decor = decor;
    m_animate = animate;
    if (changed) rebuildStatic();
    drawGlow();
}

void ChristmasDecor::step(float dt) {
    if (!m_animate || (!m_lights && !m_decor)) return; // frozen or nothing to animate
    float span = std::min(std::max(dt, 0.f), .05f);
    if (span <= 0.f) return;
    m_time += span;
    drawGlow();
}

// ---- the fixed layer: garland, star, ornaments, ribbon, holly, snow rim, soft lighting ----
void ChristmasDecor::rebuildStatic() {
    m_bulbs = 0;
    m_glints = 0;
    if (!m_static) return;
    m_static->clear();
    const bool any = m_lights || m_decor;
    m_static->setVisible(any);
    if (!any) return;

    const float W = m_area.width;
    const float H = m_area.height;
    const float left = 36.f;
    const float right = W - 36.f;
    auto garlandY = [&](float t) { return H - 9.f - 3.2f * std::sin(kPi * t); };
    auto garlandAt = [&](float x) {
        float t = std::clamp((x - left) / std::max(1.f, right - left), 0.f, 1.f);
        return CCPoint{x, garlandY(t)};
    };

    if (m_lights) {
        // Soft winter lighting behind the header: warm gold high on the right, icy blue low on
        // the left. Stacked translucent rings make a gentle falloff without a texture.
        for (int i = 0; i < 5; ++i) {
            float rr = 88.f * (1.f - i * 0.17f);
            m_static->drawCircle({W - 66.f, H - 6.f}, rr, rgba(xmas::kGold, .009f), 0, {0, 0, 0, 0}, 28);
        }
        for (int i = 0; i < 4; ++i) {
            float rr = 74.f * (1.f - i * 0.19f);
            m_static->drawCircle({46.f, 24.f}, rr, rgba(xmas::kIce, .008f), 0, {0, 0, 0, 0}, 28);
        }

        // The evergreen garland along the top edge: a thin stem with small needle tufts.
        constexpr int kSteps = 26;
        CCPoint prev = garlandAt(left);
        ccColor4F stem = rgba(0x1D3F31, .92f);
        for (int i = 1; i <= kSteps; ++i) {
            float t = static_cast<float>(i) / kSteps;
            CCPoint p{left + (right - left) * t, garlandY(t)};
            m_static->drawSegment(prev, p, .85f, stem);
            prev = p;
        }
        ccColor4F pine = rgba(0x2D5B45, .85f);
        ccColor4F pineLight = rgba(0x3C6E55, .70f);
        for (int i = 0; i <= kSteps; ++i) {
            float t = static_cast<float>(i) / kSteps;
            CCPoint p{left + (right - left) * t, garlandY(t)};
            float twist = (i % 2 == 0) ? 0.f : .45f;
            needle(m_static, p, 1.05f + twist, 3.5f, pine);
            needle(m_static, p, 2.05f - twist, 3.9f, i % 3 == 0 ? pineLight : pine);
            needle(m_static, p, 0.35f - twist, 2.7f, pine);
            needle(m_static, p, 2.85f + twist, 2.9f, pine);
        }
        // A little snow resting on the garland.
        for (int i : {2, 6, 10, 15, 19, 23}) {
            float t = static_cast<float>(i) / kSteps;
            CCPoint p{left + (right - left) * t, garlandY(t) + 1.3f};
            m_static->drawCircle(p, .8f, rgba(xmas::kSnow, .42f), 0, {0, 0, 0, 0}, 8);
        }

        // Twelve warm bulbs, two of them red. Their halos pulse on the glow layer.
        ccColor3B gold = hexColor(0xFFDC94);
        ccColor3B ivory = hexColor(0xFFF2D6);
        ccColor3B red = hexColor(0xF26B5C);
        for (int i = 0; i < 12; ++i) {
            float t = (i + .5f) / 12.f;
            CCPoint p{left + (right - left) * t, garlandY(t) - 2.4f};
            ccColor3B col = (i == 5 || i == 11) ? red : (i % 3 == 1 ? ivory : gold);
            m_static->drawSegment({p.x, p.y + 2.0f}, p, .5f, rgba(xmas::kGoldSoft, .38f));
            m_static->drawCircle({p.x, p.y + 1.5f}, .7f, rgba(0x8A6E3A, .95f), 0, {0, 0, 0, 0}, 8);
            m_static->drawCircle(p, 1.55f, colour(col, .96f), 0, {0, 0, 0, 0}, 12);
            m_static->drawCircle({p.x - .35f, p.y + .35f}, .62f, rgba(0xFFFFFF, .88f), 0, {0, 0, 0, 0}, 8);
            if (m_bulbs < kMaxBulbs) m_bulb[m_bulbs++] = {p.x, p.y, i * 0.83f, col};
        }

        // The star that crowns the middle of the garland.
        CCPoint crown{W * .5f, garlandY(.5f) + 1.3f};
        m_starX = crown.x;
        m_starY = crown.y;
        star4(m_static, crown, 3.4f, .9f, rgba(xmas::kGoldSoft, .96f));
        m_static->drawCircle(crown, .85f, rgba(0xFFFFFF, .92f), 0, {0, 0, 0, 0}, 8);
    }

    if (m_decor) {
        // Two ornaments hanging from the garland in the free part of the header.
        struct Ornament {
            float x, y, radius;
            int base, light;
        };
        Ornament const ornaments[] = {
            {186.f, H - 19.7f, 3.6f, 0x9C7838, 0xD9B66C}, // champagne gold
            {210.f, H - 23.0f, 2.8f, 0x123A2C, 0x2A6A50}, // emerald
        };
        for (auto const& o : ornaments) {
            CCPoint top = garlandAt(o.x);
            m_static->drawSegment({o.x, top.y}, {o.x, o.y + o.radius * .9f}, .55f, rgba(xmas::kGoldSoft, .5f));
            m_static->drawCircle({o.x, o.y + o.radius * .98f}, o.radius * .32f, rgba(0xC9A45C, .95f), 0, {0, 0, 0, 0}, 10);
            m_static->drawCircle({o.x, o.y}, o.radius, rgba(o.base, .92f), 0, {0, 0, 0, 0}, 16);
            m_static->drawCircle({o.x - o.radius * .22f, o.y + o.radius * .22f}, o.radius * .72f, rgba(o.light, .88f), 0, {0, 0, 0, 0}, 16);
            m_static->drawCircle({o.x - o.radius * .36f, o.y + o.radius * .4f}, o.radius * .22f, rgba(0xFFFFFF, .86f), 0, {0, 0, 0, 0}, 8);
        }

        // A quiet champagne ribbon between the header and the tabs, fading at both ends.
        float ry = H - 52.f;
        float rx0 = 28.f;
        float rx1 = W - 44.f;
        float span = (rx1 - rx0) / 3.f;
        float alphas[3] = {.10f, .30f, .10f};
        for (int i = 0; i < 3; ++i) {
            m_static->drawSegment({rx0 + span * i, ry}, {rx0 + span * (i + 1), ry}, .7f, rgba(xmas::kGoldSoft, alphas[i]));
        }
        m_static->drawSegment({rx0 + 10.f, ry - 1.4f}, {rx1 - 10.f, ry - 1.4f}, .5f, rgba(xmas::kGold, .12f));

        // A small holly sprig at the ribbon's end.
        CCPoint holly{W - 30.f, ry + .6f};
        leaf(m_static, holly, .28f, 8.6f, 2.3f, rgba(0x24523E, .95f), rgba(0x4E8668, .55f));
        leaf(m_static, holly + CCPoint{1.2f, 1.2f}, 1.05f, 7.4f, 2.1f, rgba(0x2D6149, .95f), rgba(0x5A9474, .50f));
        leaf(m_static, holly + CCPoint{0.4f, -1.0f}, -.42f, 7.2f, 2.0f, rgba(0x1F4836, .92f), rgba(0x447A5D, .45f));
        m_static->drawCircle(holly + CCPoint{1.6f, .2f}, 1.35f, rgba(xmas::kRed, .95f), 0, {0, 0, 0, 0}, 10);
        m_static->drawCircle(holly + CCPoint{4.1f, 1.9f}, 1.15f, rgba(0xC9503F, .95f), 0, {0, 0, 0, 0}, 10);
        m_static->drawCircle(holly + CCPoint{1.2f, .6f}, .45f, rgba(0xFFD9C8, .75f), 0, {0, 0, 0, 0}, 6);

        // A thin snow line along the inside of the top rim.
        m_static->drawSegment({46.f, H - 2.6f}, {W * .5f, H - 2.6f}, 1.f, rgba(xmas::kSnow, .13f));
        m_static->drawSegment({W * .5f, H - 2.6f}, {W - 46.f, H - 2.6f}, 1.f, rgba(xmas::kSnow, .13f));
        for (float x : {74.f, 148.f, 232.f, 306.f}) {
            m_static->drawCircle({x, H - 3.1f}, 1.15f, rgba(xmas::kSnow, .12f), 0, {0, 0, 0, 0}, 10);
        }

        // Occasional glints: along the garland band and the side margins, clear of the controls.
        struct Spot {
            float x, y, phase, speed, size;
            bool gold;
        };
        Spot const spots[] = {
            {52.f, H - 15.f, .4f, .62f, 2.4f, true},
            {104.f, H - 6.5f, 1.9f, .48f, 2.0f, false},
            {238.f, H - 10.5f, 3.1f, .70f, 2.6f, true},
            {300.f, H - 15.5f, 4.4f, .55f, 2.2f, false},
            {338.f, H - 7.5f, 5.2f, .80f, 2.0f, true},
            {10.f, 232.f, 1.1f, .58f, 2.3f, true},
            {W - 10.f, 176.f, 2.6f, .47f, 2.1f, false},
            {10.f, 118.f, 3.8f, .66f, 2.5f, true},
            {W - 10.f, 66.f, 5.6f, .52f, 2.0f, true},
        };
        for (auto const& s : spots) {
            if (m_glints < kMaxGlints) m_glint[m_glints++] = {s.x, s.y, s.phase, s.speed, s.size, s.gold};
        }
    }
}

// ---- the animated layer: pulsing bulb halos, the crown's halo and the glints ----
void ChristmasDecor::drawGlow() {
    if (!m_glow) return;
    m_glow->clear();
    if (!m_lights && !m_decor) {
        m_glow->setVisible(false);
        return;
    }
    m_glow->setVisible(true);
    const float t = m_time;
    if (m_lights) {
        for (int i = 0; i < m_bulbs; ++i) {
            Bulb const& b = m_bulb[i];
            float pulse = .5f + .5f * std::sin(t * 1.25f + b.phase);
            float a = .050f + .085f * pulse;
            m_glow->drawCircle({b.x, b.y}, 7.2f, colour(b.color, a), 0, {0, 0, 0, 0}, 18);
            m_glow->drawCircle({b.x, b.y}, 3.6f, colour(b.color, std::min(1.f, a * 1.6f)), 0, {0, 0, 0, 0}, 14);
        }
        float starPulse = .5f + .5f * std::sin(t * .9f + .7f);
        m_glow->drawCircle({m_starX, m_starY}, 7.f, rgba(xmas::kGoldSoft, .05f + .09f * starPulse), 0, {0, 0, 0, 0}, 18);
    }
    if (m_decor) {
        for (int i = 0; i < m_glints; ++i) {
            Glint const& g = m_glint[i];
            float p = .5f + .5f * std::sin(t * g.speed + g.phase);
            float a = p * p * p * .55f; // bright only for a short moment
            if (a < .012f) continue;
            ccColor4F col = rgba(g.gold ? xmas::kGoldSoft : xmas::kSnow, a);
            float len = g.size * (.65f + .35f * p);
            m_glow->drawSegment({g.x - len, g.y}, {g.x + len, g.y}, .55f, col);
            m_glow->drawSegment({g.x, g.y - len}, {g.x, g.y + len}, .55f, col);
            ccColor4F core = rgba(g.gold ? xmas::kSnow : xmas::kIce, std::min(1.f, a * 1.7f));
            m_glow->drawCircle({g.x, g.y}, .75f, core, 0, {0, 0, 0, 0}, 8);
        }
    }
}

} // namespace aa
