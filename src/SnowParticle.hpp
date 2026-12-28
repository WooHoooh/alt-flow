#pragma once

// Deterministic snowfall simulation for the Christmas panel theme (no Geode, no Cocos).
//
// SnowSystem owns a fixed pool of particles and moves them with delta time. The renderer
// reads particles()[0..count()) every frame and draws them; nothing here allocates after
// construction. All units are points in the snow area, with the origin at the bottom-left
// and y pointing up (the same space as the AltFlow card).

#include <cstdint>
#include <string_view>

namespace aa::snow {

enum class SnowPreset { Gentle, Classic, Heavy, Blizzard };

inline constexpr int kSnowPresetCount = 4;

inline constexpr SnowPreset kSnowPresetOrder[kSnowPresetCount] = {
    SnowPreset::Gentle, SnowPreset::Classic, SnowPreset::Heavy, SnowPreset::Blizzard,
};

inline constexpr char const* kSnowDefaultPreset = "classic";

// Stable keys written to saved values. Exact, lowercase, like theme_logic.hpp.
constexpr char const* snowPresetKey(SnowPreset preset) {
    switch (preset) {
        case SnowPreset::Gentle: return "gentle";
        case SnowPreset::Heavy: return "heavy";
        case SnowPreset::Blizzard: return "blizzard";
        case SnowPreset::Classic:
        default: return "classic";
    }
}

constexpr SnowPreset snowPresetFromKey(std::string_view key) {
    if (key == "gentle") return SnowPreset::Gentle;
    if (key == "heavy") return SnowPreset::Heavy;
    if (key == "blizzard") return SnowPreset::Blizzard;
    return SnowPreset::Classic;
}

// Multipliers of one intensity preset: particle count, falling speed and wind.
struct SnowPresetValues {
    float count;
    float fall;
    float wind;
};

constexpr SnowPresetValues snowPresetValues(SnowPreset preset) {
    switch (preset) {
        case SnowPreset::Gentle: return {0.40f, 0.72f, 0.55f};
        case SnowPreset::Heavy: return {1.00f, 1.18f, 1.35f};
        case SnowPreset::Blizzard: return {1.25f, 1.50f, 2.10f};
        case SnowPreset::Classic:
        default: return {0.75f, 1.00f, 1.00f};
    }
}

enum class SnowKind { Tiny, Soft, Large, Crystal, Glow };
inline constexpr int kSnowKindCount = 5;

inline constexpr int kQualityCount = 3; // 0 low, 1 medium, 2 high
inline constexpr int kDefaultQuality = 2;
inline constexpr char const* kQualityKeys[kQualityCount] = {"low", "medium", "high"};

constexpr char const* qualityKey(int quality) {
    return kQualityKeys[quality <= 0 ? 0 : (quality >= kQualityCount ? kQualityCount - 1 : quality)];
}

constexpr int qualityFromKey(std::string_view key) {
    for (int i = 0; i < kQualityCount; ++i) {
        if (key == kQualityKeys[i]) return i;
    }
    return kDefaultQuality;
}

// Largest particle count at 100% density: low 80, medium 150, high 260.
int qualityBaseCount(int quality);

struct SnowSettings {
    bool enabled = true;
    SnowPreset preset = SnowPreset::Classic;
    int density = 70;    // 5..100 (%)
    int speed = 100;     // 25..200 (%)
    int wind = 60;       // 0..100 (%)
    int size = 100;      // 50..160 (%)
    int opacity = 100;   // 20..100 (%)
    int quality = kDefaultQuality;
    bool animate = true;
};

// Clamp every field into its range; an unknown preset or quality falls back to a valid one.
SnowSettings clampSnowSettings(SnowSettings settings);

struct SnowParticle {
    // Read by the renderer.
    float x = 0.f;              // points, origin bottom-left of the snow area
    float y = 0.f;              // points; y up
    float vx = 0.f;             // points/s
    float vy = 0.f;             // points/s; negative falls
    float size = 1.f;           // radius (half-size) in points, includes the size setting and depth
    float rotation = 0.f;       // radians, [0, 2pi)
    float rotationSpeed = 0.f;  // radians/s
    float opacity = 0.f;        // 0..1, kind base * fade-in * global opacity * twinkle
    float life = 0.f;           // seconds since this slot was spawned or recycled
    float depth = 0.f;          // 0 far .. 1 near
    std::uint8_t kind = 0;      // static_cast<std::uint8_t>(SnowKind)
    bool active = false;

    // Simulation internals. Kept stable across setting changes so nothing re-randomizes.
    float baseSize = 1.f;       // radius at 100% size
    float baseFall = 0.f;       // falling speed in points/s at 100% speed and Classic
    float baseOpacity = 0.7f;   // opacity before fade-in, global opacity and twinkle
    float windFactor = 1.f;     // per-particle wind response, 0.85..1.25
    float velocityScale = 1.f;  // per-particle speed scale, 0.9..1.1
    float phase = 0.f;          // sway phase
    float swayAmp = 0.f;        // sway speed in points/s
    float swayFreq = 1.5f;      // sway angular speed, rad/s
    float twinklePhase = 0.f;   // glow twinkle phase
    float pushX = 0.f;          // decaying pointer push velocity, points/s
    float pushY = 0.f;
    float rotationCos = 1.f;    // cached cos(rotation) for the renderer
    float rotationSin = 0.f;    // cached sin(rotation) for the renderer
};

// Deterministic snowfall simulation over a fixed pool.
//
// Target count = round(qualityBaseCount(quality) * presetValues(preset).count * density / 100),
// clamped to [0, kMaxParticles], and 0 while disabled. The live pool follows that target
// smoothly (about 110 particles a second) so preset changes never reset or teleport particles.
// When settings.animate is false, motion, rotation, opacity and the clock freeze; only the pool
// size follows the settings, and newly spawned particles appear spread over the area so they
// are visible without falling.
class SnowSystem {
public:
    static constexpr int kMaxParticles = 400;
    static constexpr float kPointerRadius = 34.f;  // points
    static constexpr float kPointerMaxPush = 38.f; // points/s
    static constexpr float kFadeInSeconds = 0.6f;

    SnowSystem(); // default area 396 x 304, default settings, deterministic seed, already populated

    void setArea(float width, float height);         // clamps to >= 32; rescales and clamps particle positions
    void configure(SnowSettings const& settings);    // stores clamped settings; transitions happen in update()
    void setPointer(float x, float y, bool active);  // pointer in area points; active = false means none
    void update(float dt);                           // dt clamped to [0, 0.05]; dt <= 0 is a no-op

    // Clears everything, re-seeds the PRNG and the clock, snaps the eased scales to the current
    // settings, and spawns targetCount() particles spread over the whole area (pre-aged so they
    // are visible at once). Calling it twice with the same settings gives the same state.
    void reset();

    SnowParticle const* particles() const { return m_particles; }
    int count() const { return m_live; }              // active particles now
    int targetCount() const;                          // whole-number target for the current settings
    float targetCountF() const { return m_targetF; }  // eased float count used for spawning
    float windNow() const { return m_wind; }          // smooth wind direction, about -1..1
    float windStrength() const { return m_windStrength; } // wind speed scale, points/s at 100% wind and Classic
    float time() const { return m_time; }             // simulation time in seconds
    std::uint32_t seed() const { return m_rng; }      // PRNG state

private:
    std::uint32_t next();
    float random01();
    float range(float lo, float hi);
    SnowKind pickKind();
    float spawnMargin(SnowParticle const& particle) const;
    void spawnSlot(int index, bool anywhere, bool preAged);
    void respawnAtTop(SnowParticle& particle);
    void snapScales();
    float windAt(float t) const;

    SnowSettings m_settings;
    SnowParticle m_particles[kMaxParticles];
    int m_live = 0;
    float m_width = 396.f;
    float m_height = 304.f;
    float m_time = 0.f;
    float m_targetF = 0.f;
    float m_wind = 0.f;
    float m_sizeScale = 1.f;
    float m_opacityScale = 1.f;
    float m_fallScale = 1.f;
    float m_presetWind = 1.f;
    float m_windStrength = 26.f * 0.6f;
    float m_pointerX = 0.f;
    float m_pointerY = 0.f;
    bool m_pointerActive = false;
    std::uint32_t m_rng = 0x5EEDF10Cu;
};

} // namespace aa::snow
