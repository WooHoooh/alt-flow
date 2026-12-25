// Checks for the Christmas snowfall simulation (src/SnowParticle.hpp, src/SnowParticle.cpp).
//
//     c++ -std=c++20 tests/christmas_test.cpp -o christmas_test && ./christmas_test
//     prints: christmas_test: ok

#include "../src/SnowParticle.cpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string_view>

namespace {

using namespace aa::snow;

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("christmas_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kFrame60 = 1.f / 60.f;
constexpr float kFrame30 = 1.f / 30.f;
constexpr float kWidth = 396.f;
constexpr float kHeight = 304.f;

bool finite(float v) {
    return std::isfinite(v);
}

bool same(float a, float b) {
    return a == b;
}

bool near(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

bool particleSame(SnowParticle const& a, SnowParticle const& b) {
    return same(a.x, b.x) && same(a.y, b.y) && same(a.vx, b.vx) && same(a.vy, b.vy) &&
           same(a.size, b.size) && same(a.rotation, b.rotation) &&
           same(a.rotationSpeed, b.rotationSpeed) && same(a.opacity, b.opacity) &&
           same(a.life, b.life) && same(a.depth, b.depth) && a.kind == b.kind &&
           a.active == b.active && same(a.baseSize, b.baseSize) && same(a.baseFall, b.baseFall) &&
           same(a.baseOpacity, b.baseOpacity) && same(a.windFactor, b.windFactor) &&
           same(a.velocityScale, b.velocityScale) && same(a.phase, b.phase) &&
           same(a.swayAmp, b.swayAmp) && same(a.swayFreq, b.swayFreq) &&
           same(a.twinklePhase, b.twinklePhase) && same(a.pushX, b.pushX) && same(a.pushY, b.pushY);
}

bool systemSame(SnowSystem const& a, SnowSystem const& b, bool compareParticles = true) {
    if (a.seed() != b.seed() || a.count() != b.count() || a.targetCount() != b.targetCount() ||
        !same(a.targetCountF(), b.targetCountF()) || !same(a.windNow(), b.windNow()) ||
        !same(a.windStrength(), b.windStrength()) || !same(a.time(), b.time())) {
        return false;
    }
    if (!compareParticles) return true;
    for (int i = 0; i < a.count(); ++i) {
        if (!particleSame(a.particles()[i], b.particles()[i])) return false;
    }
    return true;
}

int expectedTarget(SnowSettings s) {
    s = clampSnowSettings(s);
    if (!s.enabled) return 0;
    const double raw = static_cast<double>(qualityBaseCount(s.quality)) *
                       static_cast<double>(snowPresetValues(s.preset).count) *
                       (static_cast<double>(s.density) / 100.0);
    long rounded = std::lround(raw);
    if (rounded < 0) return 0;
    if (rounded > SnowSystem::kMaxParticles) return SnowSystem::kMaxParticles;
    return static_cast<int>(rounded);
}

void run(SnowSystem& s, float seconds, float frame = kFrame60) {
    const int steps = static_cast<int>(std::lround(seconds / frame));
    for (int i = 0; i < steps; ++i) s.update(frame);
}

void testPresetKeys() {
    check(kSnowPresetCount == 4, "there are four snow presets");
    for (int i = 0; i < kSnowPresetCount; ++i) {
        for (int j = i + 1; j < kSnowPresetCount; ++j) {
            check(kSnowPresetOrder[i] != kSnowPresetOrder[j], "no preset is listed twice");
        }
        SnowPreset p = kSnowPresetOrder[i];
        check(snowPresetFromKey(snowPresetKey(p)) == p, "every preset key reads back to the same preset");
        check(snowPresetKey(p)[0] != '\0', "every preset has a key");
    }
    check(std::string_view(snowPresetKey(SnowPreset::Gentle)) == "gentle", "Gentle is stored as gentle");
    check(std::string_view(snowPresetKey(SnowPreset::Classic)) == "classic", "Classic is stored as classic");
    check(std::string_view(snowPresetKey(SnowPreset::Heavy)) == "heavy", "Heavy is stored as heavy");
    check(std::string_view(snowPresetKey(SnowPreset::Blizzard)) == "blizzard", "Blizzard is stored as blizzard");
    check(snowPresetFromKey("") == SnowPreset::Classic, "an empty preset falls back to Classic");
    check(snowPresetFromKey("unknown") == SnowPreset::Classic, "an unknown preset falls back to Classic");
    check(snowPresetFromKey("Gentle") == SnowPreset::Classic, "preset keys are matched exactly");
    check(snowPresetFromKey(" blizzard") == SnowPreset::Classic, "a preset key with a leading space falls back");
    check(snowPresetFromKey(kSnowDefaultPreset) == SnowPreset::Classic, "the default preset key is Classic");
    check(std::string_view(kSnowDefaultPreset) == "classic", "the default preset key is classic");

    const SnowPresetValues g = snowPresetValues(SnowPreset::Gentle);
    const SnowPresetValues c = snowPresetValues(SnowPreset::Classic);
    const SnowPresetValues h = snowPresetValues(SnowPreset::Heavy);
    const SnowPresetValues b = snowPresetValues(SnowPreset::Blizzard);
    check(same(g.count, 0.40f) && same(g.fall, 0.72f) && same(g.wind, 0.55f), "Gentle multipliers match");
    check(same(c.count, 0.75f) && same(c.fall, 1.00f) && same(c.wind, 1.00f), "Classic multipliers match");
    check(same(h.count, 1.00f) && same(h.fall, 1.18f) && same(h.wind, 1.35f), "Heavy multipliers match");
    check(same(b.count, 1.25f) && same(b.fall, 1.50f) && same(b.wind, 2.10f), "Blizzard multipliers match");
}

void testQuality() {
    check(kQualityCount == 3, "there are three quality levels");
    check(kDefaultQuality == 2, "high quality is the default");
    check(std::string_view(qualityKey(0)) == "low", "quality 0 is low");
    check(std::string_view(qualityKey(1)) == "medium", "quality 1 is medium");
    check(std::string_view(qualityKey(2)) == "high", "quality 2 is high");
    check(std::string_view(qualityKey(-7)) == "low", "a quality below range clamps to low");
    check(std::string_view(qualityKey(99)) == "high", "a quality above range clamps to high");
    check(qualityFromKey("low") == 0, "low reads back as 0");
    check(qualityFromKey("medium") == 1, "medium reads back as 1");
    check(qualityFromKey("high") == 2, "high reads back as 2");
    check(qualityFromKey("") == kDefaultQuality, "an empty quality falls back to default");
    check(qualityFromKey("HIGH") == kDefaultQuality, "quality keys are matched exactly");
    check(qualityBaseCount(0) == 80, "low quality base count is 80");
    check(qualityBaseCount(1) == 150, "medium quality base count is 150");
    check(qualityBaseCount(2) == 260, "high quality base count is 260");
    check(qualityBaseCount(-3) == 80, "a base count below range clamps to low");
    check(qualityBaseCount(42) == 260, "a base count above range clamps to high");
}

void testClampSettings() {
    SnowSettings s;
    check(s.enabled && s.preset == SnowPreset::Classic && s.density == 70 && s.speed == 100 &&
              s.wind == 60 && s.size == 100 && s.opacity == 100 && s.quality == kDefaultQuality &&
              s.animate,
          "the default snow settings are as documented");

    SnowSettings low;
    low.density = -50;
    low.speed = 1;
    low.wind = -9;
    low.size = 2;
    low.opacity = 0;
    low.quality = -4;
    low.preset = static_cast<SnowPreset>(42);
    low.enabled = false;
    low.animate = false;
    low = clampSnowSettings(low);
    check(low.density == 5, "density clamps to at least 5");
    check(low.speed == 25, "speed clamps to at least 25");
    check(low.wind == 0, "wind clamps to at least 0");
    check(low.size == 50, "size clamps to at least 50");
    check(low.opacity == 20, "opacity clamps to at least 20");
    check(low.quality == 0, "quality clamps to low");
    check(low.preset == SnowPreset::Classic, "an invalid preset falls back to Classic");
    check(!low.enabled && !low.animate, "the switches are kept");

    SnowSettings high;
    high.density = 999;
    high.speed = 999;
    high.wind = 999;
    high.size = 999;
    high.opacity = 999;
    high.quality = 99;
    high.preset = SnowPreset::Blizzard;
    high = clampSnowSettings(high);
    check(high.density == 100, "density clamps to 100");
    check(high.speed == 200, "speed clamps to 200");
    check(high.wind == 100, "wind clamps to 100");
    check(high.size == 160, "size clamps to 160");
    check(high.opacity == 100, "opacity clamps to 100");
    check(high.quality == 2, "quality clamps to high");
    check(high.preset == SnowPreset::Blizzard, "a valid preset is kept");

    SnowSettings mid;
    mid.density = 40;
    mid.speed = 80;
    mid.wind = 30;
    mid.size = 120;
    mid.opacity = 75;
    mid.quality = 1;
    mid.preset = SnowPreset::Gentle;
    SnowSettings same = clampSnowSettings(mid);
    check(same.density == 40 && same.speed == 80 && same.wind == 30 && same.size == 120 &&
              same.opacity == 75 && same.quality == 1 && same.preset == SnowPreset::Gentle,
          "in-range settings are left alone");
}

void testTargetCount() {
    SnowSystem s;
    check(s.targetCount() == expectedTarget(SnowSettings{}), "a fresh system uses the default target");
    check(s.targetCount() == 137, "Classic, high quality and 70% density give 137 flakes");
    check(s.count() == 137, "a fresh system starts populated to its target");
    check(near(s.targetCountF(), 137.f, .001f), "the eased target starts at the target");

    struct Case {
        SnowPreset preset;
        int quality;
        int density;
        int want;
        char const* name;
    };
    Case const cases[] = {
        {SnowPreset::Gentle, 2, 70, 73, "Gentle, high, 70% gives 73"},
        {SnowPreset::Classic, 2, 70, 137, "Classic, high, 70% gives 137"},
        {SnowPreset::Heavy, 2, 70, 182, "Heavy, high, 70% gives 182"},
        {SnowPreset::Blizzard, 2, 70, 227, "Blizzard, high, 70% gives 227"},
        {SnowPreset::Blizzard, 2, 100, 325, "Blizzard, high, 100% gives 325"},
        {SnowPreset::Classic, 0, 100, 60, "Classic, low, 100% gives 60"},
        {SnowPreset::Classic, 1, 100, 113, "Classic, medium, 100% gives 113"},
        {SnowPreset::Classic, 2, 5, 10, "Classic, high, 5% gives 10"},
    };
    for (auto const& c : cases) {
        SnowSettings cfg;
        cfg.preset = c.preset;
        cfg.quality = c.quality;
        cfg.density = c.density;
        s.configure(cfg);
        check(s.targetCount() == c.want, c.name);
        check(s.targetCount() == expectedTarget(cfg), "target count follows the documented formula");
        check(s.count() == 137, "configure does not reset or respawn particles");
    }

    SnowSettings off;
    off.enabled = false;
    s.configure(off);
    check(s.targetCount() == 0, "disabled snow has a target of zero");

    SnowSettings huge;
    huge.preset = SnowPreset::Blizzard;
    huge.quality = 2;
    huge.density = 100;
    s.configure(huge);
    check(s.targetCount() <= SnowSystem::kMaxParticles, "the target never exceeds the pool");
}

void testDeterminism() {
    SnowSettings cfg;
    cfg.preset = SnowPreset::Heavy;
    cfg.density = 80;

    SnowSystem a;
    SnowSystem b;
    a.setArea(kWidth, kHeight);
    b.setArea(kWidth, kHeight);
    a.configure(cfg);
    b.configure(cfg);
    a.reset();
    b.reset();
    check(systemSame(a, b), "two systems with the same settings and reset match exactly");

    // Snapshot after reset, then run, then reset again and check the state came back.
    const int resetCount = a.count();
    SnowParticle first = a.particles()[0];
    const std::uint32_t resetSeed = a.seed();

    for (auto* s : {&a, &b}) {
        s->setPointer(120.f, 150.f, true);
        run(*s, 2.f, kFrame60);
    }
    check(systemSame(a, b), "two systems given the same updates stay identical");
    check(!particleSame(first, a.particles()[0]), "particles moved while simulating");

    a.reset();
    b.reset();
    check(systemSame(a, b), "reset after a run matches between two systems");
    check(a.seed() == resetSeed, "reset restores the PRNG state");
    check(a.count() == resetCount, "reset restores the particle count");
    check(particleSame(first, a.particles()[0]), "reset restores the first particle exactly");
    check(same(a.time(), 0.f), "reset puts the clock back to zero");
}

void testKindsAndRanges() {
    SnowSettings cfg;
    cfg.preset = SnowPreset::Blizzard;
    cfg.density = 100;
    cfg.quality = 2;
    cfg.wind = 100;
    SnowSystem s;
    s.configure(cfg);
    s.reset();
    check(s.count() == expectedTarget(cfg), "the pool is filled to the target on reset");

    struct Ranges {
        float depthLo, depthHi, sizeLo, sizeHi, fallLo, fallHi, swayLo, swayHi, opacityLo, opacityHi, rotLo, rotHi;
    };
    const Ranges ranges[kSnowKindCount] = {
        {0.00f, 0.30f, 0.9f, 1.7f, 16.f, 28.f, 4.f, 8.f, 0.30f, 0.55f, 0.f, 0.f},
        {0.30f, 0.65f, 2.0f, 3.3f, 28.f, 44.f, 6.f, 12.f, 0.50f, 0.78f, 0.15f, 0.45f},
        {0.65f, 1.00f, 3.6f, 5.6f, 44.f, 68.f, 8.f, 15.f, 0.55f, 0.82f, 0.12f, 0.38f},
        {0.25f, 0.80f, 3.2f, 5.0f, 22.f, 36.f, 5.f, 10.f, 0.68f, 0.90f, 0.35f, 0.95f},
        {0.15f, 0.55f, 3.2f, 5.8f, 18.f, 30.f, 4.f, 8.f, 0.50f, 0.80f, 0.10f, 0.30f},
    };

    bool seen[kSnowKindCount] = {};
    const float eps = 0.001f;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        check(p.active, "every pooled particle is active");
        check(p.kind < kSnowKindCount, "every particle kind is valid");
        if (p.kind >= kSnowKindCount) continue;
        seen[p.kind] = true;
        const Ranges& r = ranges[p.kind];
        check(finite(p.x) && finite(p.y) && finite(p.vx) && finite(p.vy) && finite(p.size) &&
                  finite(p.rotation) && finite(p.rotationSpeed) && finite(p.opacity) && finite(p.life),
              "every particle field is finite");
        check(p.depth >= r.depthLo - eps && p.depth <= r.depthHi + eps, "depth stays in the kind range");
        check(p.baseSize >= r.sizeLo - eps && p.baseSize <= r.sizeHi + eps, "base size stays in the kind range");
        check(p.baseFall >= r.fallLo - eps && p.baseFall <= r.fallHi + eps, "base fall stays in the kind range");
        check(p.swayAmp >= r.swayLo - eps && p.swayAmp <= r.swayHi + eps, "sway amplitude stays in the kind range");
        check(p.baseOpacity >= r.opacityLo - eps && p.baseOpacity <= r.opacityHi + eps, "base opacity stays in the kind range");
        const float spin = std::fabs(p.rotationSpeed);
        check(spin >= r.rotLo - eps && spin <= r.rotHi + eps, "rotation speed stays in the kind range");
        check(p.windFactor >= 0.85f - eps && p.windFactor <= 1.25f + eps, "wind response stays in its range");
        check(p.velocityScale >= 0.9f - eps && p.velocityScale <= 1.1f + eps, "speed scale stays in its range");
        check(p.swayFreq >= 1.1f - eps && p.swayFreq <= 2.2f + eps, "sway frequency stays in its range");
        check(p.rotation >= 0.f && p.rotation < kTwoPi + eps, "rotation starts in [0, 2pi)");
        check(p.opacity > 0.f && p.opacity <= 1.f, "pre-aged particles are visible");
        check(p.size > 0.f, "particles have a positive size");
        check(p.life >= SnowSystem::kFadeInSeconds, "reset pre-ages particles past the fade-in");
        check(p.vy <= 0.f, "a fresh particle falls or rests, never rises");
        if (p.kind == static_cast<int>(SnowKind::Tiny)) check(p.rotationSpeed == 0.f, "Tiny flakes do not spin");
    }
    for (int k = 0; k < kSnowKindCount; ++k) check(seen[k], "every snowflake kind appears in a full blizzard");

    // Still sane after a long run with every slider pushed.
    SnowSettings hot;
    hot.preset = SnowPreset::Blizzard;
    hot.density = 100;
    hot.speed = 200;
    hot.size = 160;
    hot.opacity = 100;
    hot.wind = 100;
    s.configure(hot);
    s.setPointer(200.f, 150.f, true);
    run(s, 6.f, kFrame60);
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        check(finite(p.x) && finite(p.y) && finite(p.vx) && finite(p.vy) && finite(p.size) &&
                  finite(p.rotation) && finite(p.rotationSpeed) && finite(p.opacity) && finite(p.life),
              "fields stay finite after a hot run");
        check(p.opacity >= 0.f && p.opacity <= 1.f, "opacity stays in [0, 1]");
        check(p.rotation >= 0.f && p.rotation < kTwoPi + eps, "rotation stays wrapped in [0, 2pi)");
        check(p.size <= 5.8f * 1.6f + eps && p.size >= 0.9f * 1.6f - eps, "size includes the size setting");
    }
}

void testCountAndDeltaIndependence() {
    SnowSettings cfg;
    cfg.preset = SnowPreset::Gentle;
    cfg.density = 35;
    cfg.speed = 90;
    cfg.quality = 2;
    const int want = expectedTarget(cfg);

    SnowSystem s60;
    s60.configure(cfg);
    run(s60, 3.f, kFrame60);
    check(s60.count() == want, "the pool reaches the target at 60 fps");
    check(near(s60.targetCountF(), static_cast<float>(want), .001f), "the eased count settles on the target");

    SnowSystem s30;
    s30.configure(cfg);
    run(s30, 3.f, kFrame30);
    check(s30.count() == want, "the pool reaches the target at 30 fps");
    check(s60.count() == s30.count(), "the count does not depend on frame rate");

    // Positions differ a little between frame rates, but stay in the same area.
    for (int i = 0; i < s60.count(); ++i) {
        SnowParticle const& a = s60.particles()[i];
        SnowParticle const& b = s30.particles()[i];
        check(finite(a.x) && finite(a.y) && finite(b.x) && finite(b.y), "positions are finite at both frame rates");
        check(a.x > -40.f && a.x < kWidth + 40.f && a.y > -40.f && a.y < kHeight + 100.f,
              "60 fps particles stay around the snow area");
        check(b.x > -40.f && b.x < kWidth + 40.f && b.y > -40.f && b.y < kHeight + 100.f,
              "30 fps particles stay around the snow area");
    }

    // Disabled snow fades out of the pool, and comes back when enabled again.
    SnowSettings off = cfg;
    off.enabled = false;
    s60.configure(off);
    check(s60.count() == want, "disabling snow does not clear the pool at once");
    run(s60, 3.f, kFrame60);
    check(s60.count() == 0, "disabled snow eases down to zero particles");
    check(s60.targetCount() == 0 && near(s60.targetCountF(), 0.f, .001f), "the disabled target is zero");
    s60.configure(cfg);
    run(s60, 3.f, kFrame60);
    check(s60.count() == want, "enabling snow again brings the flakes back");

    // Gentle -> Blizzard: gradual activation, existing particles keep going.
    SnowSystem t;
    SnowSettings gentle;
    gentle.preset = SnowPreset::Gentle;
    gentle.density = 70;
    t.configure(gentle);
    t.reset();
    run(t, 2.f, kFrame60);
    const int gentleCount = t.count();
    SnowParticle before[10];
    for (int i = 0; i < 10; ++i) before[i] = t.particles()[i];
    const int beforeCount = t.count();

    SnowSettings blizzard = gentle;
    blizzard.preset = SnowPreset::Blizzard;
    t.configure(blizzard);
    check(t.count() == beforeCount, "switching preset does not reset particles inside configure");
    t.update(kFrame60);
    check(t.count() > beforeCount, "the pool starts growing on the first frame after a heavier preset");
    check(t.count() <= beforeCount + 4, "the pool grows gradually, not all at once");
    check(t.count() < t.targetCount(), "the pool has not jumped to the new target in one frame");
    check(t.targetCountF() < static_cast<float>(t.targetCount()), "the eased count trails the target");
    for (int i = 0; i < 10; ++i) {
        SnowParticle const& p = t.particles()[i];
        check(near(p.x, before[i].x, 8.f) && near(p.y, before[i].y, 8.f),
              "existing particles keep their place across a preset change");
        check(p.kind == before[i].kind && same(p.baseFall, before[i].baseFall) &&
                  same(p.depth, before[i].depth) && same(p.baseSize, before[i].baseSize),
              "existing particles keep their kind and base properties across a preset change");
    }
    run(t, 2.5f, kFrame60);
    check(t.count() == expectedTarget(blizzard), "the pool reaches the Blizzard target after a few seconds");
    check(t.count() > gentleCount, "Blizzard has more flakes than Gentle");
}

void testRecyclingBounds() {
    SnowSettings cfg;
    cfg.preset = SnowPreset::Blizzard;
    cfg.density = 100;
    cfg.speed = 200;
    cfg.wind = 100;
    cfg.size = 160;
    cfg.opacity = 100;
    SnowSystem s;
    s.configure(cfg);
    s.reset();
    const int target = expectedTarget(cfg);
    run(s, 3.f, kFrame60);
    check(s.count() == target, "the blizzard pool reaches its full target");

    float minY = 1e9f, maxY = -1e9f, minX = 1e9f, maxX = -1e9f;
    bool okFinite = true, okBounds = true;
    for (int frame = 0; frame < 1800; ++frame) { // 30 seconds at 60 fps
        s.update(kFrame60);
        for (int i = 0; i < s.count(); ++i) {
            SnowParticle const& p = s.particles()[i];
            if (!finite(p.x) || !finite(p.y) || !finite(p.vx) || !finite(p.vy) || !finite(p.opacity) || !finite(p.rotation)) {
                okFinite = false;
            }
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
            if (p.x < -40.f || p.x > kWidth + 40.f || p.y < -40.f || p.y > kHeight + 100.f) okBounds = false;
        }
        if (frame % 120 == 0) check(s.count() == target, "the active count stays steady while recycling");
    }
    check(okFinite, "no particle becomes NaN or infinite over 30 seconds");
    check(okBounds, "recycled particles stay around the snow area and never drift away");
    check(minY < 5.f, "particles do fall towards the bottom and exit");
    check(maxY > kHeight, "recycled particles re-enter above the area");
    check(minX < 5.f || maxX > kWidth - 5.f, "wind moves flakes across the area");
}

void testWind() {
    SnowSystem s;
    s.configure(SnowSettings{});
    run(s, 60.f, kFrame60);
    // Sampled again while walking the minute: check sign changes and smoothness.
    SnowSystem w;
    run(w, 0.f);
    float lo = 1e9f, hi = -1e9f, maxStep = 0.f, prev = w.windNow();
    SnowSystem r;
    r.reset();
    for (int frame = 0; frame < 3600; ++frame) {
        r.update(kFrame60);
        const float now = r.windNow();
        lo = std::min(lo, now);
        hi = std::max(hi, now);
        maxStep = std::max(maxStep, std::fabs(now - prev));
        prev = now;
    }
    check(lo < -0.1f, "the wind blows to one side at some point in a minute");
    check(hi > 0.1f, "the wind reverses to the other side in a minute");
    check(lo >= -1.05f && hi <= 1.05f, "wind stays around -1..1");
    check(maxStep < 0.05f, "wind changes smoothly from frame to frame");
    check(near(r.windStrength(), 26.f * 0.6f, 0.05f), "wind strength settles at 26 pt/s times the wind setting");
    check(near(r.time(), 60.f, 0.01f), "the clock tracks simulated time");

    SnowSettings calm;
    calm.wind = 0;
    SnowSystem c;
    c.configure(calm);
    run(c, 4.f, kFrame60);
    check(c.windStrength() < 0.1f, "zero wind strength turns the wind off");
    check(near(c.time(), 4.f, 0.01f), "the wind setting does not stop the clock");
}

void testPointer() {
    SnowSettings cfg;
    cfg.wind = 0;
    cfg.density = 100;
    cfg.speed = 60;
    cfg.preset = SnowPreset::Classic;

    SnowSystem a, b, c;
    for (auto* s : {&a, &b, &c}) {
        s->configure(cfg);
        s->reset();
        run(*s, 0.5f, kFrame60);
    }

    // Pick a particle that sits comfortably away from the edges.
    int nearIdx = -1;
    for (int i = 0; i < b.count(); ++i) {
        SnowParticle const& p = b.particles()[i];
        if (p.x > 120.f && p.x < 280.f && p.y > 110.f && p.y < 225.f) {
            nearIdx = i;
            break;
        }
    }
    check(nearIdx >= 0, "a particle was found for the pointer test");
    if (nearIdx < 0) return;
    const float px = b.particles()[nearIdx].x - 12.f; // pointer left of the particle
    const float py = b.particles()[nearIdx].y - 4.f;
    b.setPointer(px, py, true);
    c.setPointer(-5000.f, -5000.f, true); // active pointer far away

    int farIdx = -1;
    for (int i = 0; i < b.count(); ++i) {
        SnowParticle const& p = b.particles()[i];
        const float dx = p.x - px, dy = p.y - py;
        if (i != nearIdx && dx * dx + dy * dy > 80.f * 80.f) {
            farIdx = i;
            break;
        }
    }
    check(farIdx >= 0, "a particle was found far from the pointer");
    if (farIdx < 0) return;
    for (int i = 0; i < 15; ++i) {
        a.update(kFrame60);
        b.update(kFrame60);
        c.update(kFrame60);
    }
    const SnowParticle& an = a.particles()[nearIdx];
    const SnowParticle& bn = b.particles()[nearIdx];
    check(bn.x > an.x + 0.4f, "a particle right of the pointer is pushed to the right");
    check(bn.pushX >= 0.f && bn.pushX <= SnowSystem::kPointerMaxPush + 0.01f, "the pointer push stays bounded");
    check(systemSame(a, c), "a pointer far from the snow changes nothing");

    SnowParticle const& af = a.particles()[farIdx];
    SnowParticle const& bf = b.particles()[farIdx];
    check(near(bf.x, af.x, 1e-4f) && near(bf.y, af.y, 1e-4f), "a particle far from the pointer is not moved");

    // Leaving the pointer: the extra velocity decays to nothing.
    b.setPointer(0.f, 0.f, false);
    for (int i = 0; i < 60; ++i) {
        a.update(kFrame60);
        b.update(kFrame60);
    }
    check(near(b.particles()[nearIdx].vx, a.particles()[nearIdx].vx, 0.05f),
          "the pointer push decays away after the pointer leaves");
    check(near(b.particles()[nearIdx].pushX, 0.f, 0.01f) && near(b.particles()[nearIdx].pushY, 0.f, 0.01f),
          "the stored pointer push ends at zero");
}

void testAnimateFreeze() {
    SnowSystem s;
    SnowSettings cfg;
    cfg.density = 80;
    s.configure(cfg);
    s.reset();
    run(s, 1.f, kFrame60);
    const int beforeCount = s.count();
    const float beforeTime = s.time();
    SnowParticle snapshot[8];
    for (int i = 0; i < 8; ++i) snapshot[i] = s.particles()[i];

    SnowSettings frozen = cfg;
    frozen.animate = false;
    s.configure(frozen);
    s.setPointer(snapshot[0].x + 4.f, snapshot[0].y, true); // a pointer nearby must not push frozen snow
    run(s, 1.f, kFrame60);
    check(s.count() == beforeCount, "freezing motion keeps the particle count");
    check(same(s.time(), beforeTime), "freezing motion stops the clock");
    for (int i = 0; i < 8; ++i) {
        SnowParticle const& p = s.particles()[i];
        check(same(p.x, snapshot[i].x) && same(p.y, snapshot[i].y), "frozen snow keeps its position");
        check(same(p.rotation, snapshot[i].rotation), "frozen snow keeps its rotation");
        check(same(p.opacity, snapshot[i].opacity), "frozen snow keeps its opacity");
        check(p.pushX == 0.f && p.pushY == 0.f, "frozen snow stores no pointer push");
    }

    // The pool still follows the switches while frozen.
    SnowSettings off = frozen;
    off.enabled = false;
    s.configure(off);
    run(s, 3.f, kFrame60);
    check(s.count() == 0, "disabling snow removes the flakes even while frozen");

    s.configure(frozen);
    run(s, 3.f, kFrame60);
    check(s.count() == expectedTarget(frozen), "enabling snow while frozen restores the pool");
    bool inside = true, visible = true;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        if (p.x < 0.f || p.x > kWidth || p.y < 0.f || p.y > kHeight) inside = false;
        if (p.opacity <= 0.f || !finite(p.opacity)) visible = false;
    }
    check(inside, "flakes spawned while frozen appear inside the area");
    check(visible, "flakes spawned while frozen are visible at once");

    float yBefore[4];
    for (int i = 0; i < 4; ++i) yBefore[i] = s.particles()[i].y;
    SnowSettings moving = frozen;
    moving.animate = true;
    s.configure(moving);
    run(s, 0.5f, kFrame60);
    bool moved = false;
    for (int i = 0; i < 4; ++i) {
        if (s.particles()[i].y < yBefore[i] - 0.5f) moved = true;
    }
    check(moved, "motion resumes when animation is turned back on");
}

void testDeltaTime() {
    SnowSystem a, b;
    a.configure(SnowSettings{});
    b.configure(SnowSettings{});
    a.reset();
    b.reset();
    run(a, 0.5f, kFrame60);
    run(b, 0.5f, kFrame60);
    const float timeBefore = b.time();
    const float xBefore = b.particles()[0].x;
    const float yBefore = b.particles()[0].y;
    b.update(0.f);
    b.update(-0.5f);
    b.update(std::numeric_limits<float>::quiet_NaN());
    check(systemSame(a, b), "zero, negative and NaN dt are no-ops");
    check(same(b.time(), timeBefore), "a no-op dt does not move the clock");
    check(same(b.particles()[0].x, xBefore) && same(b.particles()[0].y, yBefore), "a no-op dt does not move particles");

    // A huge dt is clamped to 0.05 s, so nothing teleports.
    struct Record {
        float x, y;
    } before[SnowSystem::kMaxParticles];
    const int n = b.count();
    for (int i = 0; i < n; ++i) before[i] = {b.particles()[i].x, b.particles()[i].y};
    b.update(1e6f);
    check(near(b.time(), timeBefore + 0.05f, 1e-4f), "a huge dt is clamped to 0.05 s");
    bool smallStep = true, allFinite = true;
    for (int i = 0; i < n; ++i) {
        SnowParticle const& p = b.particles()[i];
        if (!finite(p.x) || !finite(p.y)) allFinite = false;
        if (std::fabs(p.x - before[i].x) > 12.f || std::fabs(p.y - before[i].y) > 12.f) smallStep = false;
    }
    check(smallStep, "a huge dt moves each particle by one clamped step only");
    check(allFinite, "a huge dt leaves every field finite");

    const float tinyTime = b.time();
    b.update(1e-6f);
    check(near(b.time(), tinyTime + 1e-6f, 1e-7f), "a tiny positive dt still advances the clock");
    bool ok = true;
    for (int i = 0; i < n; ++i) ok = ok && finite(b.particles()[i].x) && finite(b.particles()[i].y);
    check(ok, "a tiny dt leaves every position finite");
}

void testArea() {
    SnowSystem s;
    s.configure(SnowSettings{});
    s.reset();
    SnowParticle first = s.particles()[0];
    s.setArea(792.f, 608.f);
    SnowParticle scaled = s.particles()[0];
    check(near(scaled.x, first.x * 2.f, 1e-3f) && near(scaled.y, first.y * 2.f, 1e-3f),
          "setArea scales particle positions with the area");
    bool inside = true;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        if (p.x < 0.f || p.x > 792.f || p.y < 0.f || p.y > 608.f) inside = false;
    }
    check(inside, "scaled particles stay inside the new area");
    run(s, 1.5f, kFrame60);
    bool ok = true;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        if (!finite(p.x) || !finite(p.y) || p.x < -40.f || p.x > 792.f + 40.f || p.y < -40.f ||
            p.y > 608.f + 120.f) {
            ok = false;
        }
    }
    check(ok, "snow keeps falling cleanly in the larger area");

    s.setArea(10.f, 10.f);
    inside = true;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        if (p.x < 0.f || p.x > 32.f || p.y < 0.f || p.y > 32.f) inside = false;
    }
    check(inside, "a tiny area clamps to 32 points and keeps particles inside");
    run(s, 1.f, kFrame60);
    ok = true;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        if (!finite(p.x) || !finite(p.y) || p.x < -40.f || p.x > 32.f + 40.f || p.y < -40.f ||
            p.y > 32.f + 60.f) {
            ok = false;
        }
    }
    check(ok, "snow stays finite in a tiny area after clamping");

    s.setArea(std::numeric_limits<float>::quiet_NaN(), 200.f);
    run(s, 0.5f, kFrame60);
    ok = true;
    for (int i = 0; i < s.count(); ++i) {
        SnowParticle const& p = s.particles()[i];
        if (!finite(p.x) || !finite(p.y)) ok = false;
    }
    check(ok, "a NaN width falls back to a safe minimum without making particles non-finite");
}

} // namespace

int main() {
    testPresetKeys();
    testQuality();
    testClampSettings();
    testTargetCount();
    testDeterminism();
    testKindsAndRanges();
    testCountAndDeltaIndependence();
    testRecyclingBounds();
    testWind();
    testPointer();
    testAnimateFreeze();
    testDeltaTime();
    testArea();

    if (g_failed) {
        std::printf("christmas_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("christmas_test: ok\n");
    return 0;
}
