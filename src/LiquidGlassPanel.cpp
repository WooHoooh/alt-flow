// GPU glass for the Alt Flow panel: Liquid Glass and Frosted Glass, modelled on Afterflow's
// glass::Batch (community fork 38z8, PR #35), with the lens maths adapted from
// OverShifted/LiquidGlass (MIT; see THIRD_PARTY_NOTICES.md). The shader sources live in
// GlassShaders.hpp.
//
// Pipeline:
//   1. capture the scene with the panel hidden into a render texture,
//   2. blur it with two rounds of horizontal + vertical separable Gaussian passes,
//   3. draw every surface with the glass shader. Liquid Glass refracts the backdrop at the rim
//      through a superellipse lens with the edge light and the inner rim; Frosted Glass samples
//      the blurred backdrop without refraction and adds a milky wash, top sheen, fine grain
//      and a coloured rim.
//
// Everything stays in GPU memory. Nothing is read back and nothing is written to disk.
// Shaders compile through the game's CCGLProgram so a compile or link failure ends up in the
// Geode log with the driver's message. Programs compile on a main-thread tick, never in a
// constructor or a draw, and a flat surface is drawn until the backdrop is ready.

#include "LiquidGlassPanel.hpp"
#include "GlassShaders.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/CCDirector.h>
#include <Geode/cocos/draw_nodes/CCDrawingPrimitives.h>
#include <Geode/cocos/kazmath/include/kazmath/kazmath.h>
#include <Geode/cocos/misc_nodes/CCRenderTexture.h>
#include <Geode/cocos/platform/CCGL.h>
#include <Geode/cocos/shaders/CCGLProgram.h>
#include <Geode/cocos/shaders/ccGLStateCache.h>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/cocos/textures/CCTexture2D.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>

using namespace cocos2d;
using namespace geode::prelude;

namespace aa {
namespace {

using namespace glass_shaders;

// A 13-tap kernel (six mirrored pairs and the centre) over 8 points, twice. The taps are in
// points, not physical pixels, so the frost looks the same on a 1x desktop and a 3x phone.
constexpr float kBlurRadius = 8.f;
constexpr int kBlurRounds = 2;

// A small, roughly square control (a switch, a round icon button, a pill) frosts to the panel
// colour so its label stays readable. A row, a tab bar, a capsule or the card is a wide strip
// and stays clear glass, showing the blurred game. Tinting, press squash and hover all use this
// one rule, so they cannot drift apart.
bool compactSurface(CCRect const& rect) {
    float minSide = std::min(rect.size.width, rect.size.height);
    float maxSide = std::max(rect.size.width, rect.size.height);
    return minSide <= 40.f && maxSide <= 56.f;
}

CCGLProgram* g_lensProgram = nullptr;
CCGLProgram* g_blurProgram = nullptr;
GLint g_blurStep = -1;

struct LensUniforms {
    GLint pixel = -1;
    GLint uvPerLocal = -1;
    GLint adapt = -1;
    GLint light = -1;
    GLint floorRG = -1;
    GLint floorB = -1;
    GLint origin = -1;
    GLint size = -1;
    GLint radius = -1;
    GLint tintRG = -1;
    GLint tintBA = -1;
    GLint look = -1;
    GLint floor = -1;
    GLint frost = -1;
    GLint borderRG = -1;
    GLint borderBA = -1;
    GLint christmas = -1;
} g_lens;
bool g_programsFailed = false;
bool g_programsRequested = false;
std::chrono::steady_clock::time_point g_lastProgramFailure{};

// A capture is a full-screen read plus four blur passes, so a device that ran out of memory
// must not be asked for another one twice a second. The wait doubles up to about 11 seconds.
int g_captureFailures = 0;
std::chrono::steady_clock::time_point g_lastCaptureFailure{};

bool captureBackoff() {
    if (g_captureFailures <= 0) {
        return false;
    }
    auto delay = std::chrono::milliseconds(700) * (1 << std::min(g_captureFailures - 1, 4));
    return std::chrono::steady_clock::now() - g_lastCaptureFailure < delay;
}

bool g_wantsCapture = false;
bool g_captureQueued = false;
CCNode* g_captureHost = nullptr;

CCRenderTexture* g_backdrop = nullptr; // retained, blurred capture
CCTexture2D* g_backdropTexture = nullptr;
CCNode* g_captureScene = nullptr;
CCSize g_captureSize{0.f, 0.f};
unsigned int g_generation = 0;

ccColor3B g_surfaceColor{27, 24, 41};

// The look picked by the panel's theme switcher; read when each shape is drawn.
GlassStyle g_style = GlassStyle::Liquid;

// True while the Christmas theme is active: the lens shader adds its gold sheen and icy tint.
bool g_christmas = false;

CCPoint g_pointer{-1e6f, -1e6f};
float g_lightX = 0.f;
float g_lightY = 1.f;
float g_light = 0.5f;

CCPoint g_pressPoint{-1e6f, -1e6f};
float g_press = 0.f;
float g_pressVelocity = 0.f;
float g_pressTarget = 0.f;

// Cocos owns the shader compilation path. On Windows the raw GL 2.0 shader entry points are
// not exported to mods, while CCGLProgram goes through the game's own loader. The shader source
// is the same GLSL on every platform; only the wrapper differs.
CCGLProgram* buildProgram(char const* vertex, char const* fragment, char const* label) {
    auto* program = new CCGLProgram();
    if (!program->initWithVertexShaderByteArray(vertex, fragment)) {
        geode::log::error("Liquid Glass: {} program could not be created", label);
        program->release();
        return nullptr;
    }
    // Cocos 2.x logs a compile error but its init and link calls still report success in a
    // release build, so read the shader logs and GL's link status here. Without this a broken
    // shader looks ready, draws nothing, and the flat fallback never shows. The logs are
    // autoreleased strings; copy them so they stay valid through link().
    char const* vertexLog = program->vertexShaderLog();
    char const* fragmentLog = program->fragmentShaderLog();
    std::string vertexMessage = vertexLog ? vertexLog : "";
    std::string fragmentMessage = fragmentLog ? fragmentLog : "";
    program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
    program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
    bool linked = program->link();
    GLint linkStatus = GL_FALSE;
    if (program->getProgram()) {
        glGetProgramiv(program->getProgram(), GL_LINK_STATUS, &linkStatus);
    }
    if (!linked || linkStatus != GL_TRUE) {
        char const* programLog = program->programLog();
        geode::log::error("Liquid Glass: {} shader failed\nvertex: {}\nfragment: {}\nlink: {}",
                          label,
                          vertexMessage.empty() ? "ok" : vertexMessage,
                          fragmentMessage.empty() ? "ok" : fragmentMessage,
                          programLog && *programLog ? programLog : "failed without a log");
        program->release();
        return nullptr;
    }
    program->updateUniforms();
    return program;
}

// A GL handle can vanish when the app loses its GL context. Checking the object and one of
// our uniforms also catches the case where the old name was reused by an unrelated program.
bool programAlive(CCGLProgram* program, char const* probe) {
    if (!program) {
        return false;
    }
    GLuint name = program->getProgram();
    if (name == 0 || glIsProgram(name) != GL_TRUE) {
        return false;
    }
    return glGetUniformLocation(name, probe) >= 0;
}

bool programsAlive() {
    return programAlive(g_lensProgram, "u_size") && programAlive(g_blurProgram, "u_blurStep");
}

bool backdropAlive() {
    if (!g_backdrop || !g_backdropTexture) {
        return false;
    }
    GLuint name = g_backdropTexture->getName();
    return name != 0 && glIsTexture(name) == GL_TRUE;
}

// Drop our reference to the backdrop. Only let Cocos delete the render texture when its
// GL texture is still alive: after a context loss the old name may belong to something else.
void dropBackdrop() {
    if (g_backdrop && backdropAlive()) {
        g_backdrop->release();
    }
    g_backdrop = nullptr;
    g_backdropTexture = nullptr;
}

void releaseProgram(CCGLProgram*& program, char const* probe) {
    if (!program) {
        return;
    }
    GLuint name = program->getProgram();
    bool alive = name != 0 && glIsProgram(name) == GL_TRUE;
    // Only let Cocos delete a program that is still alive and still ours. After a context
    // loss the old name can be invalid or reused by another program; dropping our wrapper
    // without a GL delete is safer than deleting a foreign object.
    if (alive && glGetUniformLocation(name, probe) >= 0) {
        program->release();
    }
    program = nullptr;
}

void releasePrograms() {
    releaseProgram(g_blurProgram, "u_blurStep");
    releaseProgram(g_lensProgram, "u_size");
    g_lens = LensUniforms{};
    g_blurStep = -1;
}

bool ensurePrograms() {
    if (g_lensProgram && g_blurProgram && programsAlive()) {
        return true;
    }
    if (g_lensProgram || g_blurProgram) {
        // Lost or replaced GL objects: rebuild both programs from scratch.
        releasePrograms();
    }
    if (g_programsFailed) {
        return false;
    }
    g_blurProgram = buildProgram(kBlurVertex, kBlurFragment, "blur");
    g_lensProgram = buildProgram(kLensVertex, kLensFragment, "lens");
    if (!g_blurProgram || !g_lensProgram) {
        releasePrograms();
        g_programsFailed = true;
        g_lastProgramFailure = std::chrono::steady_clock::now();
        geode::log::warn("Liquid Glass: shaders failed to build, keeping the flat fallback");
        return false;
    }
    g_lens.pixel = g_lensProgram->getUniformLocationForName("u_pixel");
    g_lens.uvPerLocal = g_lensProgram->getUniformLocationForName("u_uvPerLocal");
    g_lens.adapt = g_lensProgram->getUniformLocationForName("u_adapt");
    g_lens.light = g_lensProgram->getUniformLocationForName("u_light");
    g_lens.floorRG = g_lensProgram->getUniformLocationForName("u_floorRG");
    g_lens.floorB = g_lensProgram->getUniformLocationForName("u_floorB");
    g_lens.origin = g_lensProgram->getUniformLocationForName("u_origin");
    g_lens.size = g_lensProgram->getUniformLocationForName("u_size");
    g_lens.radius = g_lensProgram->getUniformLocationForName("u_radius");
    g_lens.tintRG = g_lensProgram->getUniformLocationForName("u_tintRG");
    g_lens.tintBA = g_lensProgram->getUniformLocationForName("u_tintBA");
    g_lens.look = g_lensProgram->getUniformLocationForName("u_look");
    g_lens.floor = g_lensProgram->getUniformLocationForName("u_floor");
    g_lens.frost = g_lensProgram->getUniformLocationForName("u_frost");
    g_lens.borderRG = g_lensProgram->getUniformLocationForName("u_borderRG");
    g_lens.borderBA = g_lensProgram->getUniformLocationForName("u_borderBA");
    g_lens.christmas = g_lensProgram->getUniformLocationForName("u_christmas");
    g_blurStep = g_blurProgram->getUniformLocationForName("u_blurStep");
    return true;
}

void keepBackdrop(CCRenderTexture* texture) {
    if (texture != g_backdrop) {
        ccGLBindTexture2D(0);
        if (texture) {
            texture->retain();
        }
        dropBackdrop();
        g_backdrop = texture;
        g_backdropTexture = texture ? texture->getSprite()->getTexture() : nullptr;
    }
    ++g_generation;
}

void freeBackdrop() {
    ccGLBindTexture2D(0);
    dropBackdrop();
    g_captureScene = nullptr;
    g_captureSize = CCSize{0.f, 0.f};
    ++g_generation;
}

// One separable pass. `source` is sampled into a new texture of the given point size.
CCRenderTexture* blurPass(CCTexture2D* source, float width, float height, float dirX, float dirY) {
    if (!source || !g_blurProgram) {
        return nullptr;
    }
    auto* target = CCRenderTexture::create(static_cast<int>(width), static_cast<int>(height));
    if (!target) {
        return nullptr;
    }
    auto* texture = target->getSprite()->getTexture();
    if (!texture) {
        return nullptr;
    }
    source->setAntiAliasTexParameters();
    texture->setAntiAliasTexParameters();

    float pixels = dirX != 0.f ? static_cast<float>(texture->getPixelsWide()) : static_cast<float>(texture->getPixelsHigh());
    CCSize win = CCDirector::get()->getWinSize();
    float points = dirX != 0.f ? win.width : win.height;
    float texelsPerPoint = pixels / std::max(1.f, points);
    float step = std::max(0.5f, (kBlurRadius / 6.f) * texelsPerPoint);

    target->begin();
    g_blurProgram->use();
    g_blurProgram->setUniformLocationWith2f(g_blurStep,
                dirX * step / std::max(1.f, static_cast<float>(texture->getPixelsWide())),
                dirY * step / std::max(1.f, static_cast<float>(texture->getPixelsHigh())));
    ccGLBindTexture2D(source->getName());
    ccGLBlendFunc(GL_ONE, GL_ZERO);
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_TexCoords);
    GLfloat const quad[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    GLfloat const uvs[8] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};
    // A buffer object left bound by another node would turn these CPU pointers into offsets
    // into that buffer. Unbind it so the quad is read from memory.
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glVertexAttribPointer(kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, 0, quad);
    glVertexAttribPointer(kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, 0, uvs);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    target->end();
    ccGLBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    texture->setAntiAliasTexParameters();
    return target;
}

void captureBackdrop(CCNode* hidden) {
    auto* scene = CCDirector::get()->getRunningScene();
    if (!scene || !ensurePrograms()) {
        return;
    }
    auto fail = [](char const* why) {
        // A capture that cannot finish must not leave an older picture on screen under new
        // surfaces; the flat fallback is better than a stale one.
        freeBackdrop();
        ++g_captureFailures;
        g_lastCaptureFailure = std::chrono::steady_clock::now();
        geode::log::warn("Liquid Glass: {}", why);
    };

    // The render texture covers the whole screen. CCRenderTexture multiplies its size by the
    // content scale, so cap the point size to keep the texture under 2048 pixels on the long
    // side. Its projection still fits the whole scene into that texture, so nothing is cropped.
    auto win = CCDirector::get()->getWinSize();
    float contentScale = std::max(1.f, CCDirector::get()->getContentScaleFactor());
    float capPoints = 2048.f / contentScale;
    float fit = std::min(1.f, capPoints / std::max(1.f, std::max(win.width, win.height)));
    int width = std::max(16, static_cast<int>(std::lround(win.width * fit)));
    int height = std::max(16, static_cast<int>(std::lround(win.height * fit)));

    bool wasVisible = hidden && hidden->isVisible();
    if (hidden) {
        hidden->setVisible(false);
    }
    auto* snapshot = CCRenderTexture::create(width, height);
    if (snapshot) {
        snapshot->beginWithClear(0.08f, 0.08f, 0.10f, 1.f);
        scene->visit();
        snapshot->end();
    }
    if (hidden) {
        hidden->setVisible(wasVisible);
    }
    if (!snapshot) {
        fail("the scene capture could not allocate a render texture");
        return;
    }

    // The blur textures are half the captured size, as in Afterflow: the capture is only ever
    // seen blurred, so half resolution is enough and uses a quarter of the memory.
    float blurWidth = std::max(8.f, width * 0.5f);
    float blurHeight = std::max(8.f, height * 0.5f);
    CCRenderTexture* current = snapshot;
    for (int round = 0; round < kBlurRounds; ++round) {
        auto* horizontal = current
            ? blurPass(current->getSprite()->getTexture(), blurWidth, blurHeight, 1.f, 0.f)
            : nullptr;
        auto* vertical = horizontal
            ? blurPass(horizontal->getSprite()->getTexture(), blurWidth, blurHeight, 0.f, 1.f)
            : nullptr;
        current = vertical;
        if (!current) {
            break;
        }
    }
    if (current) {
        auto* texture = current->getSprite()->getTexture();
        if (texture) {
            ccTexParams params{GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE};
            texture->setTexParameters(&params);
        }
        keepBackdrop(current);
        g_captureScene = scene;
        g_captureSize = win;
        g_captureFailures = 0;
    } else {
        fail("the backdrop blur could not allocate a render texture");
    }
}

void buildAndCapture() {
    if (!ensurePrograms()) {
        return;
    }
    if (g_wantsCapture) {
        g_wantsCapture = false;
        captureBackdrop(g_captureHost);
    }
}

} // namespace

namespace glass {

bool programsReady() {
    return programsAlive();
}

bool hasBackdrop() {
    return backdropAlive();
}

bool stale() {
    if (g_backdrop && (!g_captureScene || !hasBackdrop())) {
        return true;
    }
    if (!g_backdrop || !g_captureScene) {
        return false;
    }
    if (CCDirector::get()->getRunningScene() != g_captureScene) {
        return true;
    }
    CCSize win = CCDirector::get()->getWinSize();
    return std::abs(win.width - g_captureSize.width) > .5f || std::abs(win.height - g_captureSize.height) > .5f;
}

bool ready() {
    if (!programsReady() || !hasBackdrop() || !g_captureScene) {
        return false;
    }
    if (CCDirector::get()->getRunningScene() != g_captureScene) {
        return false;
    }
    CCSize win = CCDirector::get()->getWinSize();
    return std::abs(win.width - g_captureSize.width) <= .5f && std::abs(win.height - g_captureSize.height) <= .5f;
}

unsigned int generation() {
    return g_generation;
}

void request(CCNode* hideForCapture) {
    g_captureHost = hideForCapture;
    g_wantsCapture = true;

    if (!programsReady()) {
        if (g_lensProgram || g_blurProgram) {
            // A live program handle became invalid (context loss or replacement). Drop the
            // old wrappers and capture together, then build again from clean state.
            releasePrograms();
            freeBackdrop();
            g_programsFailed = false;
            g_captureFailures = 0;
        }
        if (g_programsRequested) {
            return;
        }
        if (g_programsFailed && std::chrono::steady_clock::now() - g_lastProgramFailure < std::chrono::seconds(15)) {
            return;
        }
        g_programsFailed = false;
        g_programsRequested = true;
        Loader::get()->queueInMainThread([] {
            g_programsRequested = false;
            buildAndCapture();
        });
        return;
    }

    if (g_backdrop && !hasBackdrop()) {
        // The capture texture is gone even though the programs survived (for example a
        // partial context loss). Never sample a stale texture name.
        freeBackdrop();
        g_captureFailures = 0;
    }
    if (g_captureQueued || captureBackoff()) {
        return;
    }
    g_captureQueued = true;
    Loader::get()->queueInMainThread([] {
        g_captureQueued = false;
        if (!g_wantsCapture) {
            return;
        }
        g_wantsCapture = false;
        captureBackdrop(g_captureHost);
    });
}

void beginSession(CCNode* hideForCapture) {
    g_captureHost = hideForCapture;
    freeBackdrop();
    request(hideForCapture);
}

void endSession() {
    freeBackdrop();
    g_captureHost = nullptr;
    g_wantsCapture = false;
}

void invalidate() {
    releasePrograms();
    freeBackdrop();
    g_captureHost = nullptr;
    g_programsFailed = false;
    g_programsRequested = false;
    g_wantsCapture = false;
    g_captureQueued = false;
    g_captureFailures = 0;
}

void setStyle(GlassStyle newStyle) {
    g_style = newStyle;
}

GlassStyle style() {
    return g_style;
}

void setChristmas(bool on) {
    g_christmas = on;
}

bool christmas() {
    return g_christmas;
}

void setSurfaceColor(ccColor3B colour) {
    g_surfaceColor = colour;
}

void pointer(CCPoint screenPoint, bool down) {
    if (down) {
        // A press also points the light, so a tap moves it on a phone where there is no hover.
        g_pointer = screenPoint;
        g_pressPoint = screenPoint;
        g_pressTarget = 1.f;
    }
    else g_pointer = screenPoint;
}

void step(float dt) {
    float span = std::min(std::max(dt, 0.f), .05f);
    if (g_pointer.x > -1e5f) {
        CCDirector* director = CCDirector::get();
        CCSize win = director->getWinSize();
        float dx = g_pointer.x - win.width * 0.5f;
        float dy = g_pointer.y - win.height * 0.5f;
        float length = std::sqrt(dx * dx + dy * dy);
        if (length > 1.f) {
            float ease = 1.f - std::exp(-6.f * span);
            g_lightX += (dx / length - g_lightX) * ease;
            g_lightY += (dy / length - g_lightY) * ease;
            g_light = std::atan2(g_lightY, g_lightX) - 1.5707963f;
        }
    }
    // The press releases itself after a tap. Under-damped so it settles with one soft wobble.
    g_pressVelocity += ((g_pressTarget - g_press) * 420.f - g_pressVelocity * 18.f) * span;
    g_press = std::clamp(g_press + g_pressVelocity * span, 0.f, 1.2f);
    if (g_pressTarget > 0.f) {
        g_pressTarget = 0.f;
    }
    if (g_press < .001f && std::abs(g_pressVelocity) < .01f) {
        g_press = 0.f;
        g_pressVelocity = 0.f;
    }
}

} // namespace glass

LiquidGlassPanel* LiquidGlassPanel::attach(CCDrawNode* host) {
    if (!host) {
        return nullptr;
    }
    auto* parent = host->getParent();
    if (!parent) {
        return nullptr;
    }
    if (auto* existing = find(host)) {
        return existing;
    }
    auto* panel = new LiquidGlassPanel();
    if (!panel->init()) {
        delete panel;
        return nullptr;
    }
    panel->autorelease();
    panel->m_host = host;
    // The sibling shares the host's parent, so copying its transform makes the two local
    // spaces coincide. Our hosts do not move after they are built; the parents that do
    // (the panel spring, a menu item's tap scale, the tutorial card's entrance) move both.
    panel->setPosition(host->getPosition());
    panel->setScaleX(host->getScaleX());
    panel->setScaleY(host->getScaleY());
    panel->setRotation(host->getRotation());
    panel->setSkewX(host->getSkewX());
    panel->setSkewY(host->getSkewY());
    panel->setAnchorPoint(host->getAnchorPoint());
    panel->setContentSize(host->getContentSize());
    parent->addChild(panel, host->getZOrder() - 1);
    return panel;
}

LiquidGlassPanel* LiquidGlassPanel::find(CCDrawNode* host) {
    if (!host) {
        return nullptr;
    }
    auto* parent = host->getParent();
    if (!parent) {
        return nullptr;
    }
    auto* children = parent->getChildren();
    if (!children) {
        return nullptr;
    }
    for (unsigned int index = 0; index < children->count(); ++index) {
        auto* child = static_cast<CCNode*>(children->objectAtIndex(index));
        if (auto* panel = typeinfo_cast<LiquidGlassPanel*>(child); panel && panel->m_host == host) {
            return panel;
        }
    }
    return nullptr;
}

void LiquidGlassPanel::clear(CCDrawNode* host) {
    if (auto* panel = find(host)) {
        panel->clearShapes();
    }
}

bool LiquidGlassPanel::init() {
    if (!CCNode::init()) {
        return false;
    }
    // A real CCDrawNode, created by the game and driven by Cocos, paints the flat fallback.
    // The glass layer itself stays a plain CCNode so no platform has to link a draw-node vtable.
    m_flatNode = CCDrawNode::create();
    if (m_flatNode) {
        m_flatNode->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        m_flatNode->setVisible(false);
        addChild(m_flatNode, 0);
    }
    return true;
}

void LiquidGlassPanel::add(LiquidGlassShape const& shape) {
    if (shape.rect.size.width <= 0.f || shape.rect.size.height <= 0.f) {
        return;
    }
    m_shapes.push_back(shape);
    m_flatDirty = true;
}

void LiquidGlassPanel::add(CCRect const& rect, float radius, ccColor4F fill, ccColor4F border,
                           float floor) {
    if (rect.size.width <= 0.f || rect.size.height <= 0.f) {
        return;
    }
    float minSide = std::min(rect.size.width, rect.size.height);
    // Small, roughly square controls become pills. Long strips such as rows and the tabs bar
    // keep their own, tighter radius instead of turning into a pill.
    // Do not call this `small`: the Windows headers define that name as a type.
    bool compact = compactSurface(rect);
    bool pill = compact;
    LiquidGlassShape shape;
    shape.rect = rect;
    shape.radius = std::clamp(pill ? minSide * 0.5f : std::max(radius, 8.f), 1.f, minSide * 0.5f);
    shape.fill = fill;
    shape.fill.a = std::clamp(fill.a * (compact ? 1.35f : 1.08f), 0.03f, 0.94f);
    shape.border = border;
    // Small controls frost to the panel colour so their labels stay readable; rows, the tab bar
    // and the card show the blurred game through the glass.
    shape.floor = floor >= 0.f ? std::clamp(floor, 0.f, 1.f) : (compact ? 0.88f : 0.f);
    m_shapes.push_back(shape);
    m_flatDirty = true;
}

// Build the flat fallback once per set of shapes. The shader composites the panel-colour floor
// first and then the tint; do the same here so small controls get a readable frosted body while
// wide rows keep their light wash instead of turning into near-opaque white bars.
void LiquidGlassPanel::rebuildFlat() {
    m_flatDirty = false;
    m_flatSurface = g_surfaceColor;
    if (!m_flatNode) {
        return;
    }
    m_flatNode->clear();
    ccColor4F floorColor{
        g_surfaceColor.r / 255.f,
        g_surfaceColor.g / 255.f,
        g_surfaceColor.b / 255.f,
        1.f,
    };
    for (auto const& shape : m_shapes) {
        float floor = std::clamp(shape.floor, 0.f, 1.f);
        float tintA = std::clamp(shape.fill.a, 0.f, 1.f);
        ccColor4F fill;
        // Composite two translucent layers over an unknown backdrop: the floor colour at
        // `floor`, then the tint at `tintA`. The resulting alpha is their union.
        fill.a = floor + tintA * (1.f - floor);
        if (fill.a > 0.0001f) {
            float floorWeight = floor * (1.f - tintA);
            fill.r = (floorColor.r * floorWeight + shape.fill.r * tintA) / fill.a;
            fill.g = (floorColor.g * floorWeight + shape.fill.g * tintA) / fill.a;
            fill.b = (floorColor.b * floorWeight + shape.fill.b * tintA) / fill.a;
        }
        else {
            fill = {0.f, 0.f, 0.f, 0.f};
        }
        float x = shape.rect.getMinX();
        float y = shape.rect.getMinY();
        float w = shape.rect.size.width;
        float h = shape.rect.size.height;
        float r = std::clamp(shape.radius, 0.f, std::min(w, h) * .5f);
        constexpr int kSeg = 5;
        CCPoint points[4 * (kSeg + 1)];
        int count = 0;
        auto arc = [&](float cx, float cy, float from) {
            for (int i = 0; i <= kSeg; ++i) {
                float a = from + (i / static_cast<float>(kSeg)) * 1.5707963f;
                points[count++] = CCPoint(cx + std::cos(a) * r, cy + std::sin(a) * r);
            }
        };
        if (r <= .01f) {
            points[0] = CCPoint(x, y);
            points[1] = CCPoint(x + w, y);
            points[2] = CCPoint(x + w, y + h);
            points[3] = CCPoint(x, y + h);
            count = 4;
        } else {
            arc(x + w - r, y + r, -1.5707963f);
            arc(x + w - r, y + h - r, 0.f);
            arc(x + r, y + h - r, 1.5707963f);
            arc(x + r, y + r, 3.14159265f);
        }
        m_flatNode->drawPolygon(points, static_cast<unsigned int>(count), fill, 0.f, fill);
    }
}

void LiquidGlassPanel::draw() {
    if (m_shapes.empty()) {
        if (m_flatNode && m_flatNode->isVisible()) m_flatNode->setVisible(false);
        return;
    }
    if (!glass::ready()) {
        // Flat fallback until the programs and the backdrop arrive. It is cached with the
        // shapes, so a missing shader or backdrop does not rebuild geometry every frame.
        if (!m_flatNode) return;
        bool surfaceChanged = m_flatSurface.r != g_surfaceColor.r || m_flatSurface.g != g_surfaceColor.g ||
                              m_flatSurface.b != g_surfaceColor.b;
        if (m_flatDirty || surfaceChanged) {
            rebuildFlat();
        }
        if (!m_flatNode->isVisible()) m_flatNode->setVisible(true);
        return;
    }

    if (m_flatNode && m_flatNode->isVisible()) {
        m_flatNode->setVisible(false);
    }

    g_lensProgram->use();
    // Cocos fills CC_MVPMatrix from the matrices it has already applied for this node. This is the
    // same built-in path the Windows-linked glass card used, so no matrix entry point is needed.
    g_lensProgram->setUniformsForBuiltins();

    auto transform = nodeToWorldTransform();
    float worldScale = std::sqrt(transform.a * transform.a + transform.b * transform.b);
    // The content scale is the retired-safe way to get pixels per point on every platform;
    // the Windows game does not export the per-view scale accessor.
    float pixel = worldScale * std::max(1.f, CCDirector::get()->getContentScaleFactor());
    g_lensProgram->setUniformLocationWith1f(g_lens.pixel, std::max(pixel, 0.1f));

    CCSize win = CCDirector::get()->getWinSize();
    g_lensProgram->setUniformLocationWith2f(g_lens.uvPerLocal,
                worldScale / std::max(1.f, win.width), worldScale / std::max(1.f, win.height));
    // A dark panel dims the bright parts of the backdrop so light text stays readable.
    g_lensProgram->setUniformLocationWith1f(g_lens.adapt, 1.f);
    g_lensProgram->setUniformLocationWith1f(g_lens.light, g_light);
    g_lensProgram->setUniformLocationWith2f(g_lens.floorRG,
                g_surfaceColor.r / 255.f, g_surfaceColor.g / 255.f);
    g_lensProgram->setUniformLocationWith1f(g_lens.floorB, g_surfaceColor.b / 255.f);
    // One style for every surface of this panel until the theme changes.
    g_lensProgram->setUniformLocationWith1f(g_lens.frost, g_style == GlassStyle::Frosted ? 1.f : 0.f);
    g_lensProgram->setUniformLocationWith1f(g_lens.christmas, g_christmas ? 1.f : 0.f);

    ccGLBindTexture2D(g_backdropTexture->getName());
    ccGLBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position);
    // All shapes share one CPU quad attribute stream. No other GL call in this loop binds a
    // buffer, so unbind once instead of once per surface per frame.
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    CCPoint localPointer = g_pointer.x > -1e5f ? convertToNodeSpace(g_pointer) : CCPoint{-1e6f, -1e6f};
    CCPoint localPress = g_pressPoint.x > -1e5f ? convertToNodeSpace(g_pressPoint) : CCPoint{-1e6f, -1e6f};

    // Only the smallest control under the finger squashes; a row must not move with its switch.
    LiquidGlassShape const* pressed = nullptr;
    float pressedArea = 1e30f;
    for (auto const& shape : m_shapes) {
        if (!compactSurface(shape.rect) || !shape.rect.containsPoint(localPress)) continue;
        float area = shape.rect.size.width * shape.rect.size.height;
        if (area < pressedArea) {
            pressedArea = area;
            pressed = &shape;
        }
    }

    for (auto const& shape : m_shapes) {
        float x = shape.rect.getMinX();
        float y = shape.rect.getMinY();
        float w = shape.rect.size.width;
        float h = shape.rect.size.height;
        float radius = std::clamp(shape.radius, 1.f, std::min(w, h) * .5f);
        bool control = compactSurface(shape.rect);
        float lift = control ? .03f : 0.f;
        float rim = std::clamp(shape.border.a * .9f + (control ? .08f : 0.f), .05f, .4f);

        if (control && shape.rect.containsPoint(localPointer)) {
            lift += .045f;
            rim = std::min(rim + .12f, .5f);
        }
        if (&shape == pressed && g_press > .002f) {
            float grow = w * .10f * g_press;
            float squash = h * .08f * g_press;
            x -= grow * .5f;
            w += grow;
            y += squash * .5f;
            h -= squash;
            lift += .07f * g_press;
            radius = std::min(radius, std::min(w, h) * .5f);
        }

        g_lensProgram->setUniformLocationWith2f(g_lens.origin, x, y);
        g_lensProgram->setUniformLocationWith2f(g_lens.size, w, h);
        g_lensProgram->setUniformLocationWith1f(g_lens.radius, radius);
        g_lensProgram->setUniformLocationWith2f(g_lens.tintRG, shape.fill.r, shape.fill.g);
        g_lensProgram->setUniformLocationWith2f(g_lens.tintBA, shape.fill.b, shape.fill.a);
        g_lensProgram->setUniformLocationWith1f(g_lens.floor, std::clamp(shape.floor, 0.f, 1.f));
        g_lensProgram->setUniformLocationWith2f(g_lens.look, rim, lift);
        g_lensProgram->setUniformLocationWith2f(g_lens.borderRG, shape.border.r, shape.border.g);
        g_lensProgram->setUniformLocationWith2f(g_lens.borderBA, shape.border.b, shape.border.a);
        GLfloat const quad[8] = {x, y, x + w, y, x, y + h, x + w, y + h};
        // The attribute pointer is CPU memory and ARRAY_BUFFER is already unbound above.
        glVertexAttribPointer(kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, 0, quad);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
#if defined(GEODE_IS_ANDROID)
    // Only the Android loader exports g_uNumberOfDraws. The counter is a statistic, so the
    // desktop and Apple builds skip it instead of failing to link.
    CC_INCREMENT_GL_DRAWS(1);
#endif
}

LiquidGlassPanel::~LiquidGlassPanel() = default;

} // namespace aa
