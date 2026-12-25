#pragma once

// Reusable GPU glass for any CCDrawNode: Liquid Glass and Frosted Glass.
//
// Both looks share the pipeline (adapted from Afterflow's glass pipeline and
// OverShifted/LiquidGlass):
//   1. one capture of the scene behind the panel (the panel is hidden meanwhile),
//   2. two rounds of horizontal + vertical 13-tap separable Gaussian blur,
//   3. every surface draws through the glass shader, sampling that blurred backdrop.
//
// Liquid Glass refracts the backdrop through a superellipse lens at its rim, with the edge
// glow and the crisp inner rim. Frosted Glass samples the blurred backdrop without
// refraction and adds a soft milky wash, a top sheen, fine grain and a coloured rim.
// GlassStyle picks the look at draw time; switching it reuses the same capture and programs.
// The Christmas theme reuses all of this in either look, with the Christmas sheen turned on.
//
// A LiquidGlassPanel is the glass layer of one CCDrawNode. It is inserted in the same parent
// directly under the node, with the node's transform, so its rectangles are in the node's own
// coordinates, it moves with the node, and the node's own drawing stays on top. The backdrop
// and the shader programs are shared by every panel in the mod.

#include <Geode/cocos/base_nodes/CCNode.h>
#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/include/ccTypes.h>

#include <cstddef>
#include <vector>

namespace aa {

// One surface in the local space of its host draw node.
struct LiquidGlassShape {
    cocos2d::CCRect rect;
    float radius = 0.f;
    cocos2d::ccColor4F fill{1.f, 1.f, 1.f, 1.f};   // rgb = tint, a = how much of the tint
    cocos2d::ccColor4F border{1.f, 1.f, 1.f, 0.f};
    float floor = 0.f; // 0 = raw backdrop, 1 = the panel surface colour
};

// How glass surfaces are drawn.
enum class GlassStyle { Liquid, Frosted };

namespace glass {

// Pick the glass look. The capture and blur are shared, so switching styles needs no new
// capture. Liquid is the default.
void setStyle(GlassStyle style);
GlassStyle style();

// Christmas styling over the same glass: a champagne-gold sheen and a faint icy tint in the
// lens shader. It adds no pass and no program; the Christmas colours come from the shapes.
void setChristmas(bool on);
bool christmas();

// True when both programs exist and a blurred backdrop is ready to sample.
bool ready();

// True when both programs compiled, even if the capture is still on its way.
bool programsReady();

bool hasBackdrop();
bool stale();              // the scene or the window changed after the capture
unsigned int generation(); // goes up when a new backdrop is ready

// Ask for the shaders and a fresh capture. Compilation and the capture always run on a
// main-thread tick, never inside a constructor, a layout or a draw.
void request(cocos2d::CCNode* hideForCapture);

// Start a panel session: drop the previous capture and ask for a new one.
void beginSession(cocos2d::CCNode* hideForCapture);

// The panel closed: free the backdrop but keep the compiled programs.
void endSession();

// The GL context went away (scene change, app resume): all handles are suspect.
void invalidate();

// Point the edge light, and feed the press spring. `down` starts a press at that point.
void pointer(cocos2d::CCPoint screenPoint, bool down = false);
void step(float dt);

// The panel surface colour, used when a small control frosts the panel instead of the game.
void setSurfaceColor(cocos2d::ccColor3B colour);

} // namespace glass

class LiquidGlassPanel : public cocos2d::CCNode {
public:
    // Returns the glass layer of `host`, creating and attaching it when needed. The layer
    // is a sibling placed directly under the host, so the host's own drawing (switch knobs,
    // wave trails, dots, the rim) stays on top of the glass. Attach it after the host has
    // been added to its parent; the layer copies the host's transform at that moment.
    static LiquidGlassPanel* attach(cocos2d::CCDrawNode* host);
    static LiquidGlassPanel* find(cocos2d::CCDrawNode* host);
    static void clear(cocos2d::CCDrawNode* host);

    void add(LiquidGlassShape const& shape);
    void add(cocos2d::CCRect const& rect, float radius, cocos2d::ccColor4F fill,
             cocos2d::ccColor4F border = {1.f, 1.f, 1.f, 0.f}, float floor = -1.f);

    void clearShapes() {
        m_shapes.clear();
        m_flatDirty = false;
        if (m_flatNode) {
            m_flatNode->setVisible(false);
            m_flatNode->clear();
        }
    }
    std::size_t shapeCount() const { return m_shapes.size(); }

    void draw() override;
    ~LiquidGlassPanel() override;

private:
    bool init() override;
    void rebuildFlat();

    cocos2d::CCDrawNode* m_host = nullptr;      // only compared, never dereferenced
    cocos2d::CCDrawNode* m_flatNode = nullptr;  // hidden until the shaders are ready
    std::vector<LiquidGlassShape> m_shapes;
    bool m_flatDirty = false;                   // geometry must be rebuilt before the next fallback draw
    cocos2d::ccColor3B m_flatSurface{0, 0, 0};  // panel colour used by the cached fallback geometry
};

} // namespace aa
