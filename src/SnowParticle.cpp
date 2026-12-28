// Snowfall simulation kernel for the AltFlow Christmas theme. Plain C++ (no Geode, no Cocos)
// so tests/christmas_test.cpp can compile it on its own. See SnowParticle.hpp for the contract.

#include "SnowParticle.hpp"

#include <algorithm>
#include <cmath>

namespace aa::snow {
namespace {

constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kBaseWind = 26.f;        // points/s at 100% wind and Classic
constexpr float kSpawnBandShare = 0.18f; // how far above the area new flakes start
constexpr float kCountRate = 110.f;      // particles per second the pool may grow or shrink
constexpr float kScaleEase = 5.f;        // 1/s exponential easing for size, speed, wind and opacity
constexpr float kPointerEase = 10.f;     // 1/s exponential easing for the pointer push
constexpr float kGlowTwinkleSpeed = 1.7f;
constexpr float kGlowTwinkleFloor = 0.75f;
constexpr float kGlowTwinkleRange = 0.25f;
constexpr float kMarginBase = 10.f;      // points past the edge before a flake is recycled
constexpr std::uint32_t kSeed = 0x5EEDF10Cu;

struct KindRanges {
    float share; // weighted share of the pool, sums to 1
    float depthLo, depthHi;
    float sizeLo, sizeHi;  // radius in points at 100% size
    float fallLo, fallHi;  // points/s at 100% speed and Classic
    float swayLo, swayHi;  // points/s
    float opacityLo, opacityHi;
    float rotLo, rotHi;    // magnitude in rad/s; 0 for no visible rotation
};

// Order matches SnowKind: Tiny, Soft, Large, Crystal, Glow.
constexpr KindRanges kKindRanges[kSnowKindCount] = {
    {0.32f, 0.00f, 0.30f, 0.9f, 1.7f, 16.f, 28.f, 4.f, 8.f, 0.30f, 0.55f, 0.f, 0.f},
    {0.30f, 0.30f, 0.65f, 2.0f, 3.3f, 28.f, 44.f, 6.f, 12.f, 0.50f, 0.78f, 0.15f, 0.45f},
    {0.14f, 0.65f, 1.00f, 3.6f, 5.6f, 44.f, 68.f, 8.f, 15.f, 0.55f, 0.82f, 0.12f, 0.38f},
    {0.14f, 0.25f, 0.80f, 3.2f, 5.0f, 22.f, 36.f, 5.f, 10.f, 0.68f, 0.90f, 0.35f, 0.95f},
    {0.10f, 0.15f, 0.55f, 3.2f, 5.8f, 18.f, 30.f, 4.f, 8.f, 0.50f, 0.80f, 0.10f, 0.30f},
};

bool validPreset(SnowPreset preset) {
    switch (preset) {
        case SnowPreset::Gentle:
        case SnowPreset::Classic:
        case SnowPreset::Heavy:
        case SnowPreset::Blizzard: return true;
        default: return false;
    }
}

} // namespace

int qualityBaseCount(int quality) {
    static constexpr int kBase[kQualityCount] = {80, 150, 260};
    if (quality < 0) quality = 0;
    if (quality >= kQualityCount) quality = kQualityCount - 1;
    return kBase[quality];
}

SnowSettings clampSnowSettings(SnowSettings settings) {
    if (!validPreset(settings.preset)) settings.preset = SnowPreset::Classic;
    settings.density = std::clamp(settings.density, 5, 100);
    settings.speed = std::clamp(settings.speed, 25, 200);
    settings.wind = std::clamp(settings.wind, 0, 100);
    settings.size = std::clamp(settings.size, 50, 160);
    settings.opacity = std::clamp(settings.opacity, 20, 100);
    settings.quality = std::clamp(settings.quality, 0, kQualityCount - 1);
    return settings;
}

SnowSystem::SnowSystem() {
    reset();
}

std::uint32_t SnowSystem::next() {
    // xorshift32: tiny, fast and the same on every platform. Never zero from a nonzero seed.
    std::uint32_t x = m_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    if (x == 0) x = kSeed;
    m_rng = x;
    return x;
}

float SnowSystem::random01() {
    return static_cast<float>(next() >> 8) * (1.f / 16777216.f); // [0, 1)
}

float SnowSystem::range(float lo, float hi) {
    return lo + (hi - lo) * random01();
}

SnowKind SnowSystem::pickKind() {
    float roll = random01();
    float acc = 0.f;
    for (int i = 0; i < kSnowKindCount; ++i) {
        acc += kKindRanges[i].share;
        if (roll < acc) return static_cast<SnowKind>(i);
    }
    return SnowKind::Glow;
}

float SnowSystem::spawnMargin(SnowParticle const& particle) const {
    return kMarginBase + particle.size * 2.f;
}

float SnowSystem::windAt(float t) const {
    // Three slow sines with unrelated periods: the wind drifts side to side, reverses, and
    // never jumps. Range is about -1..1.
    return 0.55f * std::sin(0.31f * t + 0.7f) + 0.25f * std::sin(0.83f * t + 2.1f) +
           0.20f * std::sin(0.13f * t + 4.0f);
}

int SnowSystem::targetCount() const {
    if (!m_settings.enabled) return 0;
    const SnowPresetValues values = snowPresetValues(m_settings.preset);
    const double raw = static_cast<double>(qualityBaseCount(m_settings.quality)) *
                       static_cast<double>(values.count) *
                       (static_cast<double>(m_settings.density) / 100.0);
    const long rounded = std::lround(raw);
    if (rounded < 0) return 0;
    if (rounded > kMaxParticles) return kMaxParticles;
    return static_cast<int>(rounded);
}

void SnowSystem::snapScales() {
    const SnowPresetValues values = snowPresetValues(m_settings.preset);
    m_sizeScale = m_settings.size / 100.f;
    m_opacityScale = m_settings.opacity / 100.f;
    m_presetWind = values.wind;
    m_fallScale = values.fall * (m_settings.speed / 100.f);
    m_windStrength = kBaseWind * (m_settings.wind / 100.f);
    m_wind = windAt(m_time);
}

void SnowSystem::setArea(float width, float height) {
    if (!(width >= 32.f)) width = 32.f; // also catches NaN
    if (!(height >= 32.f)) height = 32.f;
    if (width > 100000.f) width = 100000.f;
    if (height > 100000.f) height = 100000.f;
    const float sx = width / m_width;
    const float sy = height / m_height;
    m_width = width;
    m_height = height;
    for (int i = 0; i < m_live; ++i) {
        SnowParticle& p = m_particles[i];
        p.x = std::clamp(p.x * sx, 0.f, m_width);
        p.y = std::clamp(p.y * sy, 0.f, m_height);
    }
}

void SnowSystem::configure(SnowSettings const& settings) {
    m_settings = clampSnowSettings(settings);
}

void SnowSystem::setPointer(float x, float y, bool active) {
    m_pointerActive = active && std::isfinite(x) && std::isfinite(y);
    m_pointerX = m_pointerActive ? x : 0.f;
    m_pointerY = m_pointerActive ? y : 0.f;
}

void SnowSystem::spawnSlot(int index, bool anywhere, bool preAged) {
    SnowParticle& p = m_particles[index];
    p = SnowParticle{};

    const SnowKind kind = pickKind();
    const KindRanges& r = kKindRanges[static_cast<int>(kind)];
    p.kind = static_cast<std::uint8_t>(kind);
    p.depth = range(r.depthLo, r.depthHi);
    p.baseSize = range(r.sizeLo, r.sizeHi);
    p.baseFall = range(r.fallLo, r.fallHi);
    p.swayAmp = range(r.swayLo, r.swayHi);
    p.swayFreq = 1.1f + random01() * 1.1f; // 1.1..2.2 rad/s
    p.baseOpacity = range(r.opacityLo, r.opacityHi);
    p.windFactor = 0.85f + random01() * 0.4f;
    p.velocityScale = 0.9f + random01() * 0.2f;

    float spin = r.rotLo > 0.f ? range(r.rotLo, r.rotHi) : 0.f;
    if (spin > 0.f && random01() < 0.5f) spin = -spin;
    p.rotationSpeed = spin;
    p.rotation = random01() * kTwoPi;
    p.rotationCos = std::cos(p.rotation);
    p.rotationSin = std::sin(p.rotation);
    p.phase = random01() * kTwoPi;
    p.twinklePhase = random01() * kTwoPi;

    p.x = random01() * m_width;
    p.size = p.baseSize * m_sizeScale;
    if (anywhere) p.y = random01() * m_height;
    else p.y = m_height + spawnMargin(p) + random01() * kSpawnBandShare * m_height;

    p.life = preAged ? kFadeInSeconds + random01() * 2.5f : 0.f;
    p.active = true;

    // Start with the same velocity and opacity the next update would give this particle, so a
    // frozen system (animate off) shows it correctly at once.
    const float fade = std::clamp(p.life / kFadeInSeconds, 0.f, 1.f);
    const float twinkle = kind == SnowKind::Glow
        ? kGlowTwinkleFloor + kGlowTwinkleRange * std::sin(p.twinklePhase + m_time * kGlowTwinkleSpeed)
        : 1.f;
    p.opacity = std::clamp(p.baseOpacity * fade * m_opacityScale * twinkle, 0.f, 1.f);
    const float fall = std::max(0.f, p.baseFall * m_fallScale * p.velocityScale);
    p.vx = m_wind * m_windStrength * m_presetWind * p.windFactor + p.swayAmp * std::sin(p.phase + m_time * p.swayFreq);
    p.vy = -fall;
}

void SnowSystem::respawnAtTop(SnowParticle& p) {
    // Same slot, kind and depth: only where it enters, how it spins and how it fades in change.
    p.x = random01() * m_width;
    p.size = p.baseSize * m_sizeScale;
    p.y = m_height + spawnMargin(p) + random01() * kSpawnBandShare * m_height;
    p.life = 0.f;
    p.rotation = random01() * kTwoPi;
    p.rotationCos = std::cos(p.rotation);
    p.rotationSin = std::sin(p.rotation);
    p.phase = random01() * kTwoPi;
    p.twinklePhase = random01() * kTwoPi;
    p.pushX = 0.f;
    p.pushY = 0.f;
    p.opacity = 0.f;
}

void SnowSystem::reset() {
    m_rng = kSeed;
    m_time = 0.f;
    m_wind = windAt(0.f);
    m_pointerActive = false;
    m_pointerX = 0.f;
    m_pointerY = 0.f;
    for (auto& p : m_particles) p = SnowParticle{};
    m_live = 0;
    snapScales();
    const int n = std::clamp(targetCount(), 0, kMaxParticles);
    for (int i = 0; i < n; ++i) spawnSlot(i, true, true);
    m_live = n;
    m_targetF = static_cast<float>(n);
}

void SnowSystem::update(float dt) {
    if (!(dt > 0.f)) return; // zero, negative or NaN: no-op
    if (dt > 0.05f) dt = 0.05f;

    const bool animate = m_settings.animate;
    if (animate) {
        m_time += dt;
        m_wind = windAt(m_time);
        const float k = 1.f - std::exp(-kScaleEase * dt);
        const SnowPresetValues values = snowPresetValues(m_settings.preset);
        m_sizeScale += (m_settings.size / 100.f - m_sizeScale) * k;
        m_opacityScale += (m_settings.opacity / 100.f - m_opacityScale) * k;
        m_presetWind += (values.wind - m_presetWind) * k;
        m_fallScale += (values.fall * (m_settings.speed / 100.f) - m_fallScale) * k;
        m_windStrength += (kBaseWind * (m_settings.wind / 100.f) - m_windStrength) * k;
    }

    // The pool follows the eased target whether or not the snow is animating, so turning snow
    // off or on still works while motion is frozen.
    const float target = static_cast<float>(targetCount());
    const float step = kCountRate * dt;
    if (m_targetF < target) m_targetF = std::min(target, m_targetF + step);
    else if (m_targetF > target) m_targetF = std::max(target, m_targetF - step);
    int desired = static_cast<int>(m_targetF + 0.5f);
    desired = std::clamp(desired, 0, kMaxParticles);
    while (m_live < desired) {
        // Frozen snow cannot fall into view, so new flakes start already inside the area,
        // fully faded in.
        spawnSlot(m_live, !animate, !animate);
        ++m_live;
    }
    while (m_live > desired) {
        --m_live;
        m_particles[m_live] = SnowParticle{};
    }

    if (!animate) {
        // Motion frozen: positions, rotation, opacity and the clock stay as they are; the
        // pointer stops pushing. Only the pool size above follows the settings.
        for (int i = 0; i < m_live; ++i) {
            m_particles[i].pushX = 0.f;
            m_particles[i].pushY = 0.f;
        }
        return;
    }

    const float pushBlend = 1.f - std::exp(-kPointerEase * dt);
    const float radiusSq = kPointerRadius * kPointerRadius;
    for (int i = 0; i < m_live; ++i) {
        SnowParticle& p = m_particles[i];
        p.life += dt;

        // Pointer push: a bounded velocity that eases toward "away from the pointer" inside the
        // radius and toward zero outside it, so it decays when the pointer leaves and cannot
        // build up.
        // With no pointer and no leftover push, the eased value stays exactly zero. Skip
        // the per-particle vector math in that common case.
        if (m_pointerActive || p.pushX != 0.f || p.pushY != 0.f) {
            float targetX = 0.f;
            float targetY = 0.f;
            if (m_pointerActive) {
                const float dx = p.x - m_pointerX;
                const float dy = p.y - m_pointerY;
                const float d2 = dx * dx + dy * dy;
                if (d2 < radiusSq && d2 > 1e-6f) {
                    const float d = std::sqrt(d2);
                    const float push = kPointerMaxPush * (1.f - d / kPointerRadius);
                    targetX = dx / d * push;
                    targetY = dy / d * push;
                }
            }
            p.pushX += (targetX - p.pushX) * pushBlend;
            p.pushY += (targetY - p.pushY) * pushBlend;
        }

        const SnowKind kind = static_cast<SnowKind>(p.kind);
        const float fall = std::max(0.f, p.baseFall * m_fallScale * p.velocityScale);
        const float sway = p.swayAmp * std::sin(p.phase + m_time * p.swayFreq);
        p.vx = m_wind * m_windStrength * m_presetWind * p.windFactor + sway + p.pushX;
        p.vy = -fall + p.pushY;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        if (p.rotationSpeed != 0.f) {
            p.rotation += p.rotationSpeed * dt;
            if (p.rotation >= kTwoPi) p.rotation -= kTwoPi;
            else if (p.rotation < 0.f) p.rotation += kTwoPi;
            p.rotationCos = std::cos(p.rotation);
            p.rotationSin = std::sin(p.rotation);
        }

        p.size = p.baseSize * m_sizeScale;
        const float fade = std::clamp(p.life / kFadeInSeconds, 0.f, 1.f);
        const float twinkle = kind == SnowKind::Glow
            ? kGlowTwinkleFloor + kGlowTwinkleRange * std::sin(p.twinklePhase + m_time * kGlowTwinkleSpeed)
            : 1.f;
        p.opacity = std::clamp(p.baseOpacity * fade * m_opacityScale * twinkle, 0.f, 1.f);

        const float margin = spawnMargin(p);
        if (p.y < -margin || p.x < -margin || p.x > m_width + margin) {
            respawnAtTop(p);
        }
    }
}

} // namespace aa::snow
