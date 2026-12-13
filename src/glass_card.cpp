// GPU Liquid Glass for the Alt Flow panel.
//
// The pipeline is modelled on the one used by afterflow:
//   1. grab the paused scene into an off-screen render texture (the panel is hidden meanwhile),
//   2. run a 13-tap separable blur twice (horizontal, then vertical) through two render textures,
//   3. draw one superellipse card whose shader bends the blurred picture at the rim, tints it and
//      adds the lit inner edge.
//
// Everything stays in GPU memory. No pixels are read back and nothing is written to disk.
// All calls are Cocos2d-x 2.x APIs that Geode exports on both GD 2.2081 (Geode 5) and 2.2091
// (Geode 6); no version-specific address or private field is used.

#include "glass_card.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/CCDirector.h>
#include <Geode/cocos/misc_nodes/CCRenderTexture.h>
#if __has_include(<Geode/cocos/platform/CCEGLView.h>)
#include <Geode/cocos/platform/CCEGLView.h>
#define AA_HAS_EGL_VIEW 1
#else
#define AA_HAS_EGL_VIEW 0
#endif
#include <Geode/cocos/shaders/CCGLProgram.h>
#include <Geode/cocos/shaders/ccGLStateCache.h>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/cocos/textures/CCTexture2D.h>

#include <algorithm>
#include <cmath>

using namespace cocos2d;

namespace {

// Space between the card edge and the shader quad, in points. It gives the refraction at the rim
// real pixels to read instead of clamping at the card edge.
constexpr float kPad = 28.f;

// Cocos2d-x 2.x feeds these straight to glShaderSource, so they must be GLSL ES 1.00 and GLSL
// 1.20 at the same time: no #version line, attribute/varying, texture2D, and the built-in
// CC_MVPMatrix that CCGLProgram sets. Precision and derivatives are guarded for GLES.
char const* kVertexShader = R"GLSL(
#ifdef GL_ES
precision highp float;
varying highp vec2 v_texCoord;
#else
varying vec2 v_texCoord;
#endif

attribute vec4 a_position;
attribute vec2 a_texCoord;
uniform mat4 CC_MVPMatrix;

void main() {
    gl_Position = CC_MVPMatrix * a_position;
    v_texCoord = a_texCoord;
}
)GLSL";

// Full-screen blur source. 13 taps, mirrored: one centre plus six pairs. The weights are a
// Gaussian with sigma 3, normalised. u_blurStep is one texel of the source, times the radius.
char const* kBlurShader = R"GLSL(
#ifdef GL_ES
precision highp float;
varying highp vec2 v_texCoord;
#else
varying vec2 v_texCoord;
#endif

uniform sampler2D CC_Texture0;
uniform vec2 u_blurStep;

void main() {
    vec3 c = texture2D(CC_Texture0, v_texCoord).rgb * 0.13702;
    c += (texture2D(CC_Texture0, v_texCoord + u_blurStep * 1.0).rgb +
          texture2D(CC_Texture0, v_texCoord - u_blurStep * 1.0).rgb) * 0.12965;
    c += (texture2D(CC_Texture0, v_texCoord + u_blurStep * 2.0).rgb +
          texture2D(CC_Texture0, v_texCoord - u_blurStep * 2.0).rgb) * 0.10972;
    c += (texture2D(CC_Texture0, v_texCoord + u_blurStep * 3.0).rgb +
          texture2D(CC_Texture0, v_texCoord - u_blurStep * 3.0).rgb) * 0.08311;
    c += (texture2D(CC_Texture0, v_texCoord + u_blurStep * 4.0).rgb +
          texture2D(CC_Texture0, v_texCoord - u_blurStep * 4.0).rgb) * 0.05633;
    c += (texture2D(CC_Texture0, v_texCoord + u_blurStep * 5.0).rgb +
          texture2D(CC_Texture0, v_texCoord - u_blurStep * 5.0).rgb) * 0.03418;
    c += (texture2D(CC_Texture0, v_texCoord + u_blurStep * 6.0).rgb +
          texture2D(CC_Texture0, v_texCoord - u_blurStep * 6.0).rgb) * 0.01854;
    gl_FragColor = vec4(c, 1.0);
}
)GLSL";

// The card. A rounded box with quarter-superellipse corners (n = 4) keeps the row layout inside
// the card while still giving the squircle silhouette. fwidth gives a one-pixel edge on any
// screen density. The picture is pulled along the SDF normal near the rim, so the game behind
// bends like thick glass instead of just fading.
char const* kGlassShader = R"GLSL(
#ifdef GL_ES
#extension GL_OES_standard_derivatives : enable
precision highp float;
varying highp vec2 v_texCoord;
#else
varying vec2 v_texCoord;
#endif

uniform sampler2D CC_Texture0;
uniform vec2 u_screen;   // screen size in points
uniform vec2 u_quad;     // the card plus its padding, in points
uniform vec2 u_card;     // the card itself, in points
uniform vec2 u_uvMin;    // the screen rectangle this quad covers, in UV
uniform vec2 u_uvSize;
uniform float u_radius;  // corner radius in points

float squircle(vec2 p, vec2 halfSize, float radius) {
    vec2 q = abs(p) - halfSize + radius;
    if (q.x <= 0.0 || q.y <= 0.0) {
        return max(q.x, q.y) - radius;
    }
    const float n = 4.0;
    vec2 t = q / radius;
    float k = pow(pow(t.x, n) + pow(t.y, n), 1.0 / n);
    return (k - 1.0) * radius;
}

void main() {
    vec2 halfCard = u_card * 0.5;
    vec2 p = (v_texCoord - 0.5) * u_quad;
    float d = squircle(p, halfCard, u_radius);

    float aa = max(fwidth(d), 0.001);
    float inside = 1.0 - smoothstep(-aa, aa, d);
    if (inside <= 0.001) discard;

    // SDF normal, by central differences (four extra SDF reads per fragment).
    float e = 0.75;
    float dx = squircle(p + vec2(e, 0.0), halfCard, u_radius) -
               squircle(p - vec2(e, 0.0), halfCard, u_radius);
    float dy = squircle(p + vec2(0.0, e), halfCard, u_radius) -
               squircle(p - vec2(0.0, e), halfCard, u_radius);
    vec2 normal = normalize(vec2(dx, dy) + vec2(1e-5));

    // Thick glass: the bend is strongest at the edge and falls off exponentially inward.
    float depth = max(-d, 0.0);
    float bend = 11.0 * exp(-depth / 9.0);

    vec2 baseUv = u_uvMin + v_texCoord * u_uvSize;
    vec2 uv = baseUv + normal * (bend / u_screen);
    uv = clamp(uv, u_uvMin, u_uvMin + u_uvSize);
    // The quad's own UVs run bottom-to-top (v = 0 at the bottom). That matches a render
    // texture's raw row 0 (the bottom of the scene), so the grab is upright without a flip.
    vec3 col = texture2D(CC_Texture0, uv).rgb;

    // A violet tint, deeper at the bottom, keeps the text readable on bright levels without
    // hiding the level.
    float up = clamp(p.y / halfCard.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 tint = mix(vec3(0.042, 0.037, 0.066), vec3(0.071, 0.063, 0.111), up);
    col = mix(col, tint, 0.62);

    // Crisp inner rim, then a narrow top light. normal.z gives the rounded edge its falloff.
    vec3 n3 = vec3(normal, 0.55);
    vec3 lightDir = normalize(vec3(-0.30, 0.62, 0.72));
    float spec = pow(max(dot(n3, lightDir), 0.0), 3.0);
    float rim = (1.0 - smoothstep(0.0, 1.6, depth)) * inside;
    col += vec3(0.86, 0.88, 1.0) * rim * (0.10 + 0.30 * spec);

    float bevel = 1.0 - smoothstep(0.0, 10.0, depth);
    float top = pow(max(dot(normal, normalize(vec2(-0.35, 0.94))), 0.0), 5.0);
    col += vec3(1.0, 0.98, 0.95) * bevel * top * 0.24;

    // One wide, very soft reflection. This is a surface cue, not a glow.
    float band = clamp((v_texCoord.x + v_texCoord.y - 0.70) * 3.0, 0.0, 1.0) *
                 clamp((1.55 - v_texCoord.x - v_texCoord.y) * 3.0, 0.0, 1.0);
    col += vec3(1.0) * band * 0.025;

    gl_FragColor = vec4(col, inside);
}
)GLSL";

CCGLProgram* makeProgram(char const* fragment) {
    auto program = new CCGLProgram();
    if (!program->initWithVertexShaderByteArray(kVertexShader, fragment)) {
        char const* why = program->fragmentShaderLog();
        geode::log::warn("Liquid Glass: shader did not compile{}", why && *why ? fmt::format(": {}", why) : "");
        program->release();
        return nullptr;
    }
    program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
    program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
    if (!program->link()) {
        char const* why = program->fragmentShaderLog();
        geode::log::warn("Liquid Glass: shader did not link{}", why && *why ? fmt::format(": {}", why) : "");
        program->release();
        return nullptr;
    }
    program->updateUniforms();
    return program;
}

} // namespace

namespace aa {

GlassCard* GlassCard::create(CCNode* hideForCapture, float cardWidth, float cardHeight, float cornerRadius) {
    auto card = new GlassCard();
    if (card->init(hideForCapture, cardWidth, cardHeight, cornerRadius)) {
        card->autorelease();
        return card;
    }
    delete card;
    return nullptr;
}

bool GlassCard::init(CCNode* hideForCapture, float cardWidth, float cardHeight, float cornerRadius) {
    if (!CCNode::init()) return false;

    m_screen = CCDirector::get()->getWinSize();
    m_cardW = cardWidth;
    m_cardH = cardHeight;
    m_radius = cornerRadius;
    if (m_screen.width < 16.f || m_screen.height < 16.f) return false;

    setContentSize({m_cardW + 2.f * kPad, m_cardH + 2.f * kPad});
    setAnchorPoint({0.5f, 0.5f});

    if (!compileShaders()) return false;
    if (!prepare(hideForCapture)) return false;

    m_ready = true;
    return true;
}

bool GlassCard::compileShaders() {
    m_blurProgram = makeProgram(kBlurShader);
    if (!m_blurProgram) return false;
    m_glassProgram = makeProgram(kGlassShader);
    if (!m_glassProgram) return false;

    m_uScreen = m_glassProgram->getUniformLocationForName("u_screen");
    m_uQuad = m_glassProgram->getUniformLocationForName("u_quad");
    m_uCard = m_glassProgram->getUniformLocationForName("u_card");
    m_uRadius = m_glassProgram->getUniformLocationForName("u_radius");
    m_uUvMin = m_glassProgram->getUniformLocationForName("u_uvMin");
    m_uUvSize = m_glassProgram->getUniformLocationForName("u_uvSize");
    m_uBlurStep = m_blurProgram->getUniformLocationForName("u_blurStep");
    return m_uScreen >= 0 && m_uQuad >= 0 && m_uCard >= 0 && m_uRadius >= 0 && m_uUvMin >= 0 &&
           m_uUvSize >= 0 && m_uBlurStep >= 0;
}

bool GlassCard::prepare(CCNode* hideForCapture) {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return false;

    // The capture does not need full resolution: the card only shows a blurred version of it.
    // getFrameSize() is the real framebuffer; getWinSize() is in points. The ratio tells us how
    // many pixels a point is worth, so the grab is sharp on a phone without exploding in memory
    // on a desktop. UVs stay normalised, so they line up at any aspect ratio.
    CCSize win = m_screen;
    // getWinSizeInPixels() is the framebuffer size on every Geode. On Geode 6 the GL view is also
    // available and asks the driver directly, which covers a game that renders below the window
    // resolution. Both are pixels, so the point scale is the same.
    CCSize frame = CCDirector::get()->getWinSizeInPixels();
#if AA_HAS_EGL_VIEW
    if (auto view = CCDirector::get()->getOpenGLView()) frame = view->getFrameSize();
#endif
    float density = 1.f;
    if (frame.width > 1.f && frame.height > 1.f) {
        density = std::min(frame.width / win.width, frame.height / win.height);
    }
    if (!(density > 0.f)) density = 1.f;

    float factor = std::clamp(density * 0.5f, 0.5f, 2.f);
    // Plan in capture pixels, then divide by the content scale because CCRenderTexture::create
    // multiplies its arguments by it. Without this the 1024 px cap would become 2048-3072 px on
    // a retina screen, and the two render textures would use several times the intended memory.
    float pixelsW = win.width * factor;
    float pixelsH = win.height * factor;
    float cap = std::min(1.f, 1024.f / std::max(pixelsW, pixelsH));
    float contentScale = std::max(1.f, CCDirector::get()->getContentScaleFactor());
    int w = std::max(16, static_cast<int>(std::lround(pixelsW * cap / contentScale)));
    int h = std::max(16, static_cast<int>(std::lround(pixelsH * cap / contentScale)));

    auto grab = CCRenderTexture::create(w, h);
    auto tmp = CCRenderTexture::create(w, h);
    if (!grab || !tmp) return false;
    grab->getSprite()->getTexture()->setAntiAliasTexParameters();
    tmp->getSprite()->getTexture()->setAntiAliasTexParameters();

    // Hide the panel: the scene grab must not contain the card or the panel would capture itself.
    bool wasVisible = hideForCapture ? hideForCapture->isVisible() : false;
    if (hideForCapture) hideForCapture->setVisible(false);
    grab->beginWithClear(0.f, 0.f, 0.f, 1.f);
    scene->visit();
    grab->end();
    if (hideForCapture) hideForCapture->setVisible(wasVisible);

    if (!blurPass(tmp, grab, 1.f, 0.f)) return false; // horizontal
    if (!blurPass(grab, tmp, 0.f, 1.f)) return false; // vertical, back into the one we keep

    auto texture = grab->getSprite()->getTexture();
    if (!texture) return false;
    ccTexParams params{GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE};
    texture->setTexParameters(&params);

    m_backdrop = grab;
    m_backdrop->retain();
    m_texture = texture;
    return true;
}

bool GlassCard::blurPass(CCRenderTexture* dst, CCRenderTexture* src, float dirX, float dirY) {
    if (!m_blurProgram || !dst || !src) return false;
    auto sprite = src->getSprite();
    auto texture = sprite ? sprite->getTexture() : nullptr;
    if (!sprite || !texture) return false;

    CCSize from = sprite->getContentSize();
    CCSize to = dst->getSprite()->getContentSize();
    if (from.width < 1.f || from.height < 1.f) return false;

    sprite->setAnchorPoint({0.f, 0.f});
    sprite->setPosition({0.f, 0.f});
    sprite->setScaleX(to.width / from.width);
    sprite->setScaleY(to.height / from.height);
    sprite->setShaderProgram(m_blurProgram);

    // Keep the blur the same size on screen at every resolution. The 13 taps cover +/- 6 steps,
    // so one step is a sixth of the wanted 14-point radius, measured in capture pixels.
    float axisPixels = dirX != 0.f ? static_cast<float>(texture->getPixelsWide()) : static_cast<float>(texture->getPixelsHigh());
    float axisPoints = dirX != 0.f ? m_screen.width : m_screen.height;
    float pixelsPerPoint = axisPixels / std::max(1.f, axisPoints);
    float step = std::clamp((14.f / 6.f) * pixelsPerPoint, .5f, 16.f);

    m_blurProgram->use();
    m_blurProgram->setUniformLocationWith2f(
        m_uBlurStep,
        dirX * step / std::max(1u, texture->getPixelsWide()),
        dirY * step / std::max(1u, texture->getPixelsHigh()));

    dst->beginWithClear(0.f, 0.f, 0.f, 1.f);
    sprite->visit();
    dst->end();
    return true;
}

void GlassCard::draw() {
    if (!m_ready || !m_texture || !m_glassProgram) return;

    // The quad's place on the screen, after every parent scale (the opening and press springs).
    CCPoint worldMin = convertToWorldSpace({-getContentSize().width * 0.5f, -getContentSize().height * 0.5f});
    CCPoint worldMax = convertToWorldSpace({getContentSize().width * 0.5f, getContentSize().height * 0.5f});
    if (m_screen.width < 1.f || m_screen.height < 1.f) return;
    CCPoint uvMin{worldMin.x / m_screen.width, worldMin.y / m_screen.height};
    CCPoint uvSize{(worldMax.x - worldMin.x) / m_screen.width, (worldMax.y - worldMin.y) / m_screen.height};
    if (uvSize.x <= 0.f || uvSize.y <= 0.f) return;

    ccGLBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_glassProgram->use();
    m_glassProgram->setUniformsForBuiltins();
    m_glassProgram->setUniformLocationWith2f(m_uScreen, m_screen.width, m_screen.height);
    m_glassProgram->setUniformLocationWith2f(m_uQuad, getContentSize().width, getContentSize().height);
    m_glassProgram->setUniformLocationWith2f(m_uCard, m_cardW, m_cardH);
    m_glassProgram->setUniformLocationWith2f(m_uUvMin, uvMin.x, uvMin.y);
    m_glassProgram->setUniformLocationWith2f(m_uUvSize, uvSize.x, uvSize.y);
    m_glassProgram->setUniformLocationWith1f(m_uRadius, m_radius);

    ccGLBindTexture2D(m_texture->getName());
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_TexCoords);

    float hw = getContentSize().width * 0.5f, hh = getContentSize().height * 0.5f;
    GLfloat verts[8] = {-hw, -hh, hw, -hh, -hw, hh, hw, hh};
    GLfloat uvs[8] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};

    glVertexAttribPointer(kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glVertexAttribPointer(kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, 0, uvs);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void GlassCard::releaseAll() {
    // Our custom draw binds this texture through the GL state cache. Clear the cache entry before
    // the texture goes away, so a later node that happens to reuse the same GL name still binds.
    ccGLBindTexture2D(0);
    CC_SAFE_RELEASE_NULL(m_backdrop);
    CC_SAFE_RELEASE_NULL(m_blurProgram);
    CC_SAFE_RELEASE_NULL(m_glassProgram);
    m_texture = nullptr;
    m_ready = false;
}

GlassCard::~GlassCard() {
    releaseAll();
}

} // namespace aa
