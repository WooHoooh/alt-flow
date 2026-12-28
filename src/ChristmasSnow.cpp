// GPU snow renderer for the Christmas panel theme. See ChristmasSnow.hpp for the design.

#include "ChristmasSnow.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/draw_nodes/CCDrawingPrimitives.h>
#include <Geode/cocos/platform/CCGL.h>
#include <Geode/cocos/shaders/CCGLProgram.h>
#include <Geode/cocos/shaders/ccGLStateCache.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>

using namespace cocos2d;
using namespace geode::prelude;

namespace aa {
namespace {

// One quad per flake. a_position is the rotated corner in card coordinates; a_texCoord is
// the corner in -1..1 used to shape the flake; a_color is the flake colour and opacity;
// a_kind picks the shape: 0 tiny dot, 1 soft flake, 2 large flake, 3 six-arm crystal, 4 glow.
inline constexpr char const* kSnowVertex = R"GLSL(
attribute vec4 a_position;
attribute vec2 a_texCoord;
attribute vec4 a_color;
attribute float a_kind;
varying vec2 v_uv;
varying vec4 v_color;
varying float v_kind;
varying vec2 v_local;
void main() {
  gl_Position = CC_MVPMatrix * vec4(a_position.xy, 0.0, 1.0);
  v_uv = a_texCoord;
  v_color = a_color;
  v_kind = a_kind;
  v_local = a_position.xy;
}
)GLSL";

inline constexpr char const* kSnowFragment = R"GLSL(
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
#endif
varying vec2 v_uv;
varying vec4 v_color;
varying float v_kind;
varying vec2 v_local;
uniform vec2 u_area;
uniform float u_corner;
void main() {
  float r = length(v_uv);
  if (r > 1.0) discard;
  float body = 0.0;
  float core = 0.0;
  if (v_kind < 0.5) {
    // Tiny distant snow: a small soft dot.
    body = (1.0 - smoothstep(0.20, 1.0, r)) * 0.82;
  } else if (v_kind < 1.5) {
    // Soft medium flake.
    body = 1.0 - smoothstep(0.50, 1.0, r);
    core = (1.0 - smoothstep(0.0, 0.45, r)) * 0.22;
  } else if (v_kind < 2.5) {
    // Large foreground flake with a brighter middle.
    body = 1.0 - smoothstep(0.35, 1.0, r);
    core = (1.0 - smoothstep(0.0, 0.40, r)) * 0.32;
  } else if (v_kind < 3.5) {
    // Detailed six-arm crystal: spokes, a ring, side branches and a bright centre.
    float ang = atan(v_uv.y, v_uv.x + step(r, 0.0001));
    float hex = abs(cos(ang * 3.0));
    float perp = r * sqrt(max(0.0, 1.0 - hex * hex));
    float arms = (1.0 - smoothstep(0.0, 0.14 + 0.05 * r, perp)) * (1.0 - smoothstep(0.78, 1.0, r));
    float ring = (1.0 - smoothstep(0.0, 0.085, abs(r - 0.55))) * 0.45;
    float centre = 1.0 - smoothstep(0.10, 0.40, r);
    float branch = (1.0 - smoothstep(0.0, 0.11, abs(hex - 0.72))) * smoothstep(0.40, 0.54, r) * (1.0 - smoothstep(0.62, 0.80, r)) * 0.55;
    body = clamp(max(max(arms, ring * (0.35 + 0.65 * hex)), max(centre, branch)), 0.0, 1.0);
    core = centre * 0.22;
  } else {
    // Occasional glowing flake: a wide soft halo with a bright heart.
    body = pow(1.0 - smoothstep(0.0, 1.0, r), 1.6);
    core = (1.0 - smoothstep(0.0, 0.32, r)) * 0.5;
  }
  // Rounded card clip: hard outside, fading over the last few points inside the rim.
  vec2 q = abs(v_local - u_area * 0.5) - (u_area * 0.5 - vec2(u_corner));
  float sd = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - u_corner;
  float clip = 1.0 - smoothstep(-7.0, -0.6, sd);
  float a = clamp(body + core, 0.0, 1.0) * v_color.a * clip;
  if (a < 0.004) discard;
  gl_FragColor = vec4(min(v_color.rgb + core * 0.32, vec3(1.0)), a);
}
)GLSL";

// The shared snow program. Built on a main-thread update (never in a constructor or draw),
// gone when the GL context goes, rebuilt when needed. Same alive probe as the glass programs.
CCGLProgram* g_program = nullptr;
GLint g_area = -1;
GLint g_corner = -1;
bool g_failed = false;
std::chrono::steady_clock::time_point g_failedAt{};

// How far each flake kind reaches past its nominal radius, in quad half-sizes.
constexpr float kExtent[snow::kSnowKindCount] = {1.1f, 1.1f, 1.15f, 1.15f, 1.9f};

constexpr int kFloatsPerVertex = 9; // x, y, u, v, r, g, b, a, kind
constexpr int kVerticesPerFlake = 6;

CCGLProgram* buildProgram(char const* vertex, char const* fragment) {
    auto* program = new CCGLProgram();
    if (!program->initWithVertexShaderByteArray(vertex, fragment)) {
        geode::log::error("Christmas snow: shader program could not be created");
        program->release();
        return nullptr;
    }
    // Cocos 2.x reports a broken shader as ready in a release build, so check the logs and the
    // link status here, like the glass builder does. The logs are autoreleased strings; copy
    // them so they stay valid through link().
    char const* vertexLog = program->vertexShaderLog();
    char const* fragmentLog = program->fragmentShaderLog();
    std::string vertexMessage = vertexLog ? vertexLog : "";
    std::string fragmentMessage = fragmentLog ? fragmentLog : "";
    program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
    program->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
    program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
    program->addAttribute("a_kind", 3);
    bool linked = program->link();
    GLint linkStatus = GL_FALSE;
    if (program->getProgram()) {
        glGetProgramiv(program->getProgram(), GL_LINK_STATUS, &linkStatus);
    }
    if (!linked || linkStatus != GL_TRUE) {
        char const* programLog = program->programLog();
        geode::log::error("Christmas snow: shader failed\nvertex: {}\nfragment: {}\nlink: {}",
                          vertexMessage.empty() ? "ok" : vertexMessage,
                          fragmentMessage.empty() ? "ok" : fragmentMessage,
                          programLog && *programLog ? programLog : "failed without a log");
        program->release();
        return nullptr;
    }
    program->updateUniforms();
    return program;
}

bool programAlive() {
    if (!g_program) return false;
    GLuint name = g_program->getProgram();
    if (name == 0 || glIsProgram(name) != GL_TRUE) return false;
    return glGetUniformLocation(name, "u_area") >= 0;
}

void releaseProgram() {
    if (!g_program) return;
    GLuint name = g_program->getProgram();
    // Only delete a program that is still alive and still ours; after a context loss the old
    // name can belong to something else.
    if (name != 0 && glIsProgram(name) == GL_TRUE && glGetUniformLocation(name, "u_area") >= 0) {
        g_program->release();
    }
    g_program = nullptr;
    g_area = -1;
    g_corner = -1;
}

bool ensureProgram() {
    if (programAlive()) return true;
    if (g_program) releaseProgram();
    if (g_failed && std::chrono::steady_clock::now() - g_failedAt < std::chrono::seconds(15)) return false;
    g_failed = false;
    g_program = buildProgram(kSnowVertex, kSnowFragment);
    if (!g_program) {
        g_failed = true;
        g_failedAt = std::chrono::steady_clock::now();
        geode::log::warn("Christmas snow: shader failed to build, keeping the flat flakes");
        return false;
    }
    g_area = g_program->getUniformLocationForName("u_area");
    g_corner = g_program->getUniformLocationForName("u_corner");
    return true;
}

// Snow white for nearby flakes, a cooler icy blue for distant ones; glowing flakes turn warm
// gold nearer the viewer and icy blue farther back.
void flakeColour(snow::SnowParticle const& p, int kind, float& r, float& g, float& b, float& a) {
    float cool = std::clamp(1.f - p.depth * 1.1f, 0.f, 1.f) * 0.55f;
    r = 0.975f + (0.80f - 0.975f) * cool;
    g = 0.965f + (0.91f - 0.965f) * cool;
    b = 0.930f + (0.99f - 0.930f) * cool;
    if (kind == static_cast<int>(snow::SnowKind::Glow)) {
        if (p.depth > 0.34f) {
            r = 1.00f;
            g = 0.89f;
            b = 0.64f;
        } else {
            r = 0.85f;
            g = 0.94f;
            b = 1.00f;
        }
    }
    a = std::clamp(p.opacity, 0.f, 1.f);
}

} // namespace

ChristmasSnow* ChristmasSnow::create(CCSize area, float cornerRadius) {
    auto* node = new ChristmasSnow();
    if (node->init(area, cornerRadius)) {
        node->autorelease();
        return node;
    }
    delete node;
    return nullptr;
}

bool ChristmasSnow::init(CCSize area, float cornerRadius) {
    if (!CCNode::init()) return false;
    m_area = area;
    m_cornerRadius = std::max(0.f, cornerRadius);
    setContentSize(area);
    setAnchorPoint({0.f, 0.f});
    setPosition({0.f, 0.f});
    m_vertices.assign(static_cast<std::size_t>(snow::SnowSystem::kMaxParticles) * kVerticesPerFlake * kFloatsPerVertex, 0.f);
    m_sim.setArea(area.width, area.height);
    m_fallback = CCDrawNode::create();
    if (m_fallback) {
        m_fallback->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        m_fallback->setVisible(false);
        addChild(m_fallback, 0);
    }
    return true;
}

void ChristmasSnow::apply(snow::SnowSettings const& settings) {
    m_sim.configure(snow::clampSnowSettings(settings));
    m_verticesDirty = true;
}

void ChristmasSnow::setPointer(CCPoint local, bool active) {
    bool inside = active && local.x >= 0.f && local.x <= m_area.width && local.y >= 0.f && local.y <= m_area.height;
    m_sim.setPointer(local.x, local.y, inside);
}

void ChristmasSnow::step(float dt) {
    m_sim.update(dt);
    const int count = m_sim.count();
    const bool wantVisible = count > 0;
    if (isVisible() != wantVisible) setVisible(wantVisible);
    if (!wantVisible) {
        // Nothing to draw: do not probe GL or rebuild fallback geometry while snow is off.
        if (m_fallback && m_fallback->isVisible()) {
            m_fallback->clear();
            m_fallback->setVisible(false);
        }
        return;
    }
    bool ready = ensureProgram();
    if (m_fallback) {
        if (ready) {
            if (m_fallback->isVisible()) m_fallback->setVisible(false);
        } else {
            updateFallback();
        }
    }
}

// Flat dots for a device where the shader cannot build. Clipped to the card by dropping flakes
// that touch the edge; this path is only a fallback, never the normal look.
void ChristmasSnow::updateFallback() {
    if (!m_fallback) return;
    m_fallback->clear();
    int count = std::min(m_sim.count(), snow::SnowSystem::kMaxParticles);
    if (count <= 0) {
        m_fallback->setVisible(false);
        return;
    }
    snow::SnowParticle const* particles = m_sim.particles();
    for (int i = 0; i < count; ++i) {
        snow::SnowParticle const& p = particles[i];
        int kind = std::min<int>(p.kind, snow::kSnowKindCount - 1);
        float s = p.size * kExtent[kind];
        if (p.x < s || p.x > m_area.width - s || p.y < s || p.y > m_area.height - s) continue;
        float r, g, b, a;
        flakeColour(p, kind, r, g, b, a);
        float alpha = std::min(1.f, a * (kind == static_cast<int>(snow::SnowKind::Glow) ? .55f : .9f));
        m_fallback->drawCircle({p.x, p.y}, std::max(.6f, s * .8f), ccc4f(r, g, b, alpha), 0, {0, 0, 0, 0}, 8);
    }
    m_fallback->setVisible(true);
}

void ChristmasSnow::draw() {
    if (!g_program) return;
    int count = std::min(m_sim.count(), snow::SnowSystem::kMaxParticles);
    if (count <= 0) {
        m_vertexCount = 0;
        m_builtCount = 0;
        m_builtTime = m_sim.time();
        m_verticesDirty = false;
        return;
    }
    // Snow motion can be frozen, and the panel may draw a still frame many times. Rebuild the
    // vertex stream only when the simulation time, pool size or applied settings changed.
    const float simTime = m_sim.time();
    if (m_verticesDirty || count != m_builtCount || simTime != m_builtTime) {
        m_verticesDirty = false;
        m_builtCount = count;
        m_builtTime = simTime;
        float* out = m_vertices.data();
        snow::SnowParticle const* particles = m_sim.particles();
        static constexpr float kCornerX[kVerticesPerFlake] = {-1.f, 1.f, 1.f, -1.f, 1.f, -1.f};
        static constexpr float kCornerY[kVerticesPerFlake] = {-1.f, -1.f, 1.f, -1.f, 1.f, 1.f};
        int vertices = 0;
        for (int i = 0; i < count; ++i) {
            snow::SnowParticle const& p = particles[i];
            int kind = std::min<int>(p.kind, snow::kSnowKindCount - 1);
            float half = p.size * kExtent[kind];
            if (!(half > 0.01f)) continue;
            // Quick reject: a flake fully outside the card never reaches the shader.
            if (p.x + half < 0.f || p.x - half > m_area.width || p.y + half < 0.f || p.y - half > m_area.height) continue;
            float r, g, b, a;
            flakeColour(p, kind, r, g, b, a);
            if (a < 0.004f) continue;
            float c = p.rotationCos;
            float s = p.rotationSin;
            float kindF = static_cast<float>(kind);
            for (int k = 0; k < kVerticesPerFlake; ++k) {
                float lx = kCornerX[k] * half;
                float ly = kCornerY[k] * half;
                *out++ = p.x + lx * c - ly * s;
                *out++ = p.y + lx * s + ly * c;
                *out++ = kCornerX[k];
                *out++ = kCornerY[k];
                *out++ = r;
                *out++ = g;
                *out++ = b;
                *out++ = a;
                *out++ = kindF;
            }
            vertices += kVerticesPerFlake;
        }
        m_vertexCount = vertices;
    }
    if (m_vertexCount <= 0) return;

    g_program->use();
    g_program->setUniformsForBuiltins();
    g_program->setUniformLocationWith2f(g_area, m_area.width, m_area.height);
    g_program->setUniformLocationWith1f(g_corner, m_cornerRadius);
    ccGLBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color | kCCVertexAttribFlag_TexCoords);
    glEnableVertexAttribArray(3);
    // The pointers below are CPU memory, so no buffer object may be bound.
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    constexpr int kStride = kFloatsPerVertex * static_cast<int>(sizeof(float));
    float const* base = m_vertices.data();
    glVertexAttribPointer(kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, kStride, base);
    glVertexAttribPointer(kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, kStride, base + 2);
    glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, kStride, base + 4);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, kStride, base + 8);
    glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    glDisableVertexAttribArray(3);
#if defined(GEODE_IS_ANDROID)
    // Only the Android loader exports g_uNumberOfDraws; the counter is a statistic.
    CC_INCREMENT_GL_DRAWS(1);
#endif
}

} // namespace aa
