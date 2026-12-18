// Alt Flow control panel: the Spatial Glass UI. A deep-navy glass window with a floating pill
// tab bar, dark feature cards, teal accents, animated toggles, sliders and Poppins typography.
// Opened from the pause menu (or F5 on PC), it works the same with a mouse or a finger. Three
// themes are picked inside the panel: Classic (flat deep-navy card), Frosted Glass (GPU blur of
// the paused game) and Liquid Glass (the same blur, bent gently through a lens at the rim).
// Gameplay settings, per-level profiles, the tutorial and panel placement behave as before.

#include "shared.hpp"
#include "LiquidGlassPanel.hpp"
#include "SpatialUI.hpp"
#include "theme_logic.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/Popup.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace geode::prelude;
using namespace aa;

namespace {

// ---- layout, in panel units (the card is scaled to fit the screen) ----
constexpr float W = 440.f, H = 388.f, PAD = 20.f, kPanelRadius = 20.f;
constexpr float HEAD = 56.f, FOOT = 42.f;
constexpr float NAV_Y = H - HEAD - 8.f - 38.f; // 286: floating pill nav bar
constexpr float SUB_Y = NAV_Y - 8.f - 26.f;    // 252: page heading + theme pill
constexpr float TOP = 242.f, BOTTOM = 48.f;    // content area
constexpr float kColGap = 10.f;
constexpr float kSpeedCardW = (W - 2.f * PAD - kColGap) / 2.f;
constexpr float kGripX = 154.f;                // the drag dots in the header
constexpr float kThemePillH = 28.f;            // taller than the old 26 so the three taps are easier
constexpr float kThumbRadius = 6.f;

// The build that is running. A phone cannot tell a new mod file from an old one any other way,
// so the Live page shows this in the footer when it has no level profile to show.
template <class T>
std::string versionOf(T const& mod) {
    if constexpr (requires { mod.getVersion().toVString(); }) return mod.getVersion().toVString();
    else if constexpr (requires { mod.getVersion().toString(); }) return mod.getVersion().toString();
    else return "";
}

std::string runningVersion() { return versionOf(*Mod::get()); }

constexpr char const* kModes[] = {"cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"};
constexpr char const* kModeNames[] = {"Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"};
constexpr char const* kTabs[] = {"Live", "Speed", "Modes", "Wave"};
constexpr char const* kThemeNames[aa::kThemeCount] = {"Classic", "Frosted", "Liquid"};
constexpr char const* kPageHeadings[] = {"Live overview", "Speed and timing", "Supported modes", "Wave control"};

struct Stepper {
    char const* key;
    char const* name;
    int min, max, step;
    char const* unit;
};

// ---- themes: Classic is the flat deep-navy card; Frosted and Liquid run the GPU glass engine ----
// The choice is saved in the mod's saved values (not Geode settings), so it comes back after a
// restart. It stays global: it describes the panel, not how a level is played.
aa::Theme g_theme = aa::Theme::Liquid;

bool isGlass() { return aa::isGlassTheme(g_theme); }
bool isFrosted() { return g_theme == aa::Theme::Frosted; }

void loadSavedTheme() {
    g_theme = aa::themeFromSaved(Mod::get()->getSavedValue<std::string>("theme", "liquid"));
}

void saveTheme(aa::Theme theme) {
    g_theme = theme;
    Mod::get()->setSavedValue<std::string>("theme", aa::themeKey(theme));
}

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

std::string titleCase(std::string s) {
    if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}

// ---- spatial palette and surfaces ----
// Inner cards are lightweight flat fills over the panel glass, never extra glass passes.
ccColor4F cardFill(float extra = 0.f) {
    return spatial::color(spatial::colorCard(), (isGlass() ? .55f : .74f) + extra);
}

ccColor4F cardEdge() {
    return spatial::white(isGlass() ? .085f : .11f);
}

void drawCard(CCDrawNode* d, CCRect const& r, float radius = 14.f) {
    spatial::roundRect(d, r, radius, cardFill(), 1.f, cardEdge());
}

// ---- shapes for the tutorial shade (per-corner radii) ----
// Corner radii in order top-right, top-left, bottom-left, bottom-right.
void roundRectCorners(CCDrawNode* d, CCRect r, std::array<float, 4> rad, ccColor4F fill,
                      float border = 0.f, ccColor4F edge = {0.f, 0.f, 0.f, 0.f}) {
    if (!d || r.size.width <= 0.f || r.size.height <= 0.f) return;
    for (auto& x : rad) x = std::min({x, r.size.width / 2.f, r.size.height / 2.f});
    CCPoint corners[4] = {
        {r.getMaxX() - rad[0], r.getMaxY() - rad[0]}, {r.getMinX() + rad[1], r.getMaxY() - rad[1]},
        {r.getMinX() + rad[2], r.getMinY() + rad[2]}, {r.getMaxX() - rad[3], r.getMinY() + rad[3]},
    };
    constexpr int seg = 8;
    CCPoint pts[4 * (seg + 1)];
    int n = 0;
    for (int c = 0; c < 4; ++c) {
        if (rad[c] <= 0.f) {
            pts[n++] = corners[c];
            continue;
        }
        for (int i = 0; i <= seg; ++i) {
            float a = (c + i / static_cast<float>(seg)) * 1.5707963f;
            pts[n++] = corners[c] + CCPoint{std::cos(a), std::sin(a)} * rad[c];
        }
    }
    d->drawPolygon(pts, static_cast<unsigned>(n), fill, border > 0.f ? border : 0.f,
                   border > 0.f ? edge : fill);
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
    CCPoint mid{x / 2.f, (lo + hi) / 2.f};
    for (int i = 0; i < 2 * cycles; ++i) {
        d->drawSegment(center + (pts[i] - mid) * fit, center + (pts[i + 1] - mid) * fit, .9f, color);
    }
    d->drawCircle(center + (pts[2 * cycles] - mid) * fit, 2.2f, color, 0, {0.f, 0.f, 0.f, 0.f}, 10);
}

CCRect grow(CCRect r, float by) {
    return {r.origin.x - by, r.origin.y - by, r.size.width + 2.f * by, r.size.height + 2.f * by};
}

CCRect join(CCRect a, CCRect b) {
    float x0 = std::min(a.getMinX(), b.getMinX()), y0 = std::min(a.getMinY(), b.getMinY());
    return {x0, y0, std::max(a.getMaxX(), b.getMaxX()) - x0, std::max(a.getMaxY(), b.getMaxY()) - y0};
}

// ---- where things sit, shared by the drawing and the tutorial spotlight ----
CCRect masterRect() { return {212.f, H - HEAD / 2.f - 16.f, 94.f, 32.f}; }
CCRect helpRect() { return {356.f, H - HEAD / 2.f - 14.f, 28.f, 28.f}; }
CCRect closeRect() { return {392.f, H - HEAD / 2.f - 14.f, 28.f, 28.f}; }
CCRect resetPosRect() { return {320.f, H - HEAD / 2.f - 14.f, 28.f, 28.f}; }
CCRect gripRect() { return {kGripX - 9.f, H - HEAD / 2.f - 10.f, 22.f, 20.f}; }
CCRect tabsRect() { return {PAD, NAV_Y, W - 2.f * PAD, 38.f}; }
float tabSlot() { return (tabsRect().size.width - 8.f) / 4.f; }
float tabCenterX(int tab) { return tabsRect().getMinX() + 4.f + tabSlot() * (tab + .5f); }
CCRect themePillRect() { return {W - PAD - 208.f, SUB_Y, 208.f, kThemePillH}; }
CCRect statusCardRect() { return {PAD, BOTTOM, 160.f, TOP - BOTTOM}; }
CCRect showCpsRect() {
    auto c = statusCardRect();
    return {c.getMinX() + 8.f, c.getMinY() + 8.f, c.size.width - 16.f, 34.f};
}
CCRect activityRect() { return {PAD + 170.f, BOTTOM, W - 2.f * PAD - 170.f, TOP - BOTTOM}; }
CCRect speedCardRect(int col) { return {PAD + col * (kSpeedCardW + kColGap), BOTTOM, kSpeedCardW, TOP - BOTTOM}; }
CCRect speedRow(int col, int i) {
    auto card = speedCardRect(col);
    float x = card.getMinX() + 8.f, w = card.size.width - 16.f;
    float top = TOP - 34.f; // 208
    if (col == 0) {
        if (i == 0) return {x, top - 32.f, w, 32.f};
        if (i == 1) return {x, top - 64.f, w, 32.f};
        return {x, top - 64.f - 27.f * (i - 1), w, 27.f};
    }
    return {x, top - 31.f * (i + 1), w, 31.f};
}
CCRect tileRect(int i) {
    float gap = 10.f, w = (W - 2.f * PAD - 3.f * gap) / 4.f, h = 92.f;
    return {PAD + (i % 4) * (w + gap), TOP - (i / 4) * (h + gap) - h, w, h};
}
CCRect controlRowRect() { return {PAD, TOP - 38.f, W - 2.f * PAD, 38.f}; }
CCRect pathTileRect(int i) {
    float gap = 10.f, w = (W - 2.f * PAD - 2.f * gap) / 3.f, h = 86.f;
    return {PAD + i * (w + gap), TOP - 38.f - 10.f - h, w, h};
}
CCRect angleRowRect() { return {PAD, BOTTOM, W - 2.f * PAD, 52.f}; }
CCRect settingsRect() { return {338.f, 7.f, 82.f, 28.f}; }
CCRect resetRect() { return {224.f, 7.f, 106.f, 28.f}; }
CCRect levelResetRect() { return {252.f, 7.f, 78.f, 28.f}; }
CCRect levelSaveRect() { return {198.f, 7.f, 48.f, 28.f}; }

// the settings the recommended preset resets (their defaults are the recommended values)
constexpr char const* kPresetKeys[] = {
    "trigger-cps", "quick-start", "go-straight", "rhythm", "hold-percent", "cps-ship", "cps-wave", "cps-ufo", "cps-swing",
    "target-cps", "mode-ship", "mode-wave", "mode-ufo", "mode-swing", "mode-cube", "mode-ball", "mode-robot", "mode-spider",
};

struct TutorialStep {
    int tab;
    CCRect target; // zero size: no spotlight, card in the middle
    char const* title;
    char const* text;
    char const* mobileText; // nullptr: same as text
};

std::vector<TutorialStep> const& tutorialSteps() {
    static std::vector<TutorialStep> const steps = {
        {0, {}, "Quick tour", "Spam fast enough and the\nassist takes over at a steady\nspeed. Here's how it works.", nullptr},
        {0, masterRect(), "On / off", "Turns the assist on or off.\nF7 does it too.", "Turns the assist on or off."},
        {0, helpRect(), "Replay", "Tap ? any time to watch\nthis tour again.", nullptr},
        {0, gripRect(), "Move the panel",
         "After the tour, grab the dots\nor any empty part of the card\nto move the panel.", nullptr},
        {0, tabsRect(), "Four pages", "Live, Speed, Modes and Wave.\nTap one to switch pages.", nullptr},
        {0, themePillRect(), "Theme", "Pick Classic, Frosted or Liquid.\nThe look changes at once and\ncomes back after a restart.", nullptr},
        {0, statusCardRect(), "Live", "Your CPS while you play. It\nturns teal when the assist\nhas the button.", nullptr},
        {0, {activityRect().getMinX(), TOP - 64.f, activityRect().size.width, 64.f}, "Activity",
         "Every takeover and hand-back\nshows up here, with how long\nit lasted and its clicks.", nullptr},
        {1, speedRow(0, 0), "Trigger CPS", "Spam this fast or faster and\nit takes over. Stop and you\nget control back.", nullptr},
        {1, speedRow(0, 2), "Go straight", "Ship, wave, UFO and swing\nhold your starting height,\nso you fly flat.", nullptr},
        {1, join(speedRow(1, 0), speedRow(1, 1)), "CPS by mode", "How fast it clicks in each\nmode. Higher wave CPS makes\na tighter zigzag.", nullptr},
        {1, resetRect(), "Recommended", "Puts every speed and mode\nback to the recommended\nsetup.", nullptr},
        {2, join(tileRect(0), tileRect(3)), "Modes", "Tap a gamemode to let the\nassist help there. Ship, wave,\nUFO and swing start on.", nullptr},
        {3, controlRowRect(), "Controllable wave", "On: your own clicks steer the\nwave directly. Off: the Wave\npath below rules.", nullptr},
        {3, join(pathTileRect(0), pathTileRect(2)), "Wave path", "Level keeps the wave flat. Up\nand Down tilt it, like climbing\nor falling wave spam.", nullptr},
        {3, angleRowRect(), "Angle", "How steeply the automatic Up\nand Down paths tilt the wave.", nullptr},
        {0, {}, "You're set", "Open this with F5 or the Alt\nFlow button in the pause menu,\nthen spam a ship section.",
         "Open this with the Alt Flow\nbutton in the pause menu, then\nspam a ship section."},
    };
    return steps;
}

CCDrawNode* drawNode() {
    auto d = CCDrawNode::create();
    d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
    return d;
}

class AltFlowGlassPopup : public Popup {
public:
    static inline AltFlowGlassPopup* s_open = nullptr;

    static AltFlowGlassPopup* create() {
        auto p = new AltFlowGlassPopup();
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

    ~AltFlowGlassPopup() override {
        if (s_open == this) s_open = nullptr;
        if (m_glassSession) aa::glass::endSession();
    }

protected:
    struct SwitchVisual {
        std::string id;
        CCDrawNode* draw = nullptr;
        CCRect track{0.f, 0.f, 0.f, 0.f};
        bool enabled = true;
    };
    struct SliderRef {
        std::string key;
        int min = 0, max = 1, step = 1;
        std::string unit;
        CCRect row{0.f, 0.f, 0.f, 0.f};
        CCRect track{0.f, 0.f, 0.f, 0.f};
        CCDrawNode* draw = nullptr;
        CCLabelBMFont* valueLabel = nullptr;
        int value = 0;
        bool enabled = true;
    };

    CCNode* m_anim = nullptr; // only for the opening motion
    CCNode* m_pan = nullptr;  // the drag offset; the whole card, its glass and its buttons are below it
    CCNode* m_root = nullptr;
    CCNode* m_logo = nullptr; // the mod's own icon, from the packaged logo.png
    CCDrawNode* m_back = nullptr;  // shadows and the classic card surface
    CCDrawNode* m_draw = nullptr;  // flat cards, lines and dots on the card
    bool m_glassSession = false;   // the shared backdrop belongs to this open panel
    bool m_closing = false;        // F5 or a double tap must not close the popup twice
    float m_centerX = .5f;         // where the card sits, as a share of the screen (saved)
    float m_centerY = .5f;
    CCPoint m_panOffset{0.f, 0.f}; // ...and in points from the middle of the screen
    bool m_dragging = false;
    bool m_dragMoved = false;      // a press that has passed the wobble of a tap
    CCTouch* m_panTouch = nullptr; // the touch that owns the drag, so a second finger cannot end it
    CCTouch* m_outsideTouch = nullptr; // a touch that started outside the rounded card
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
    int m_tab = 0;
    float m_pillFrom = -1.f;
    bool m_dirty = false;
    float m_clock = 0.f;
    float m_baseScale = 1.f;  // panel size setting, before the glass spring
    float m_spring = 1.f;     // glass only: 1 = rest; a tap kicks it below 1 and it springs back
    float m_springV = 0.f;
    float m_hoverTarget = 1.f; // glass only: 1 at rest, a little more over the card
    CCLabelBMFont* m_cpsLabel = nullptr;
    unsigned m_seenLog = 0;
    bool m_seenActive = false;
    bool m_seenEnabled = true;
    float m_profileCheck = aa::kProfileSaveInterval; // keeps the default or the level profile in step with the settings
    float m_resetArm = 0.f;      // "Reset level" waits this long for a second tap
    // tutorial: step (-1 = off), spotlight easing toward its goal
    int m_tut = -1;
    float m_tutTime = 0.f;
    CCRect m_spot{W / 2.f, H / 2.f, 0.f, 0.f};
    CCRect m_spotGoal{W / 2.f, H / 2.f, 0.f, 0.f};
    CCDrawNode* m_tutShade = nullptr;
    // controls
    std::vector<SwitchVisual> m_switches;
    std::unordered_map<std::string, float> m_switchTarget;
    std::unordered_map<std::string, float> m_switchAnim;
    std::vector<SliderRef> m_sliders;
    CCTouch* m_sliderTouch = nullptr;
    int m_sliderIndex = -1;

    bool init() override {
        if (!Popup::init(W, H)) return false;
        s_open = this;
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
        m_anim->setPosition({W / 2.f, H / 2.f});
        m_mainLayer->addChild(m_anim);
        m_pan = CCNode::create();
        m_pan->setContentSize({W, H});
        m_pan->setAnchorPoint({.5f, .5f});
        m_pan->setPosition({W / 2.f, H / 2.f});
        m_anim->addChild(m_pan);
        m_root = CCNode::create();
        m_root->setContentSize({W, H});
        m_root->setAnchorPoint({.5f, .5f});
        m_root->setPosition({W / 2.f, H / 2.f});
        m_pan->addChild(m_root);
        m_anim->setScale(.94f);
        m_anim->runAction(CCEaseExponentialOut::create(CCScaleTo::create(.22f, 1.f)));
        loadSavedTheme();
        if (!mod()->getSavedValue<bool>("tutorial-done", false) || flag("replay-tutorial")) startTutorial();
        // A new open may follow a lost GL context (the game was in the background), so drop the
        // old program handles and the old capture. Shaders compile again on a main-thread tick.
        aa::glass::invalidate();
        build();
        m_dirty = false;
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
        m_dragging = false;
        m_panTouch = nullptr;
        m_outsideTouch = nullptr;
        m_sliderTouch = nullptr;
        m_sliderIndex = -1;
        if (m_tut >= 0) finishTutorial();
        aa::flushLevelProfile();
        aa::refreshDefaultProfile();
        Popup::onClose(sender);
    }

    // The cursor steers the edge light on desktop; these keep the popup's own touch handling
    // and only read the finger's point, so a drag over the card steers the light on a phone.
    void followTouch(CCTouch* touch) {
        if (isGlass() && touch) aa::glass::pointer(touch->getLocation());
    }

    // The popup is a full-screen layer and takes every touch before its menus. A release outside
    // the rounded card closes the panel; a press on a slider starts its drag; a press on empty
    // card space moves the card; a press on any other control is left to the CCMenu below.
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        followTouch(touch);
        if (m_closing) return true;
        if (m_dragging || m_sliderTouch || m_outsideTouch) return true; // one finger owns the gesture
        if (!m_root) return Popup::ccTouchBegan(touch, event);
        // A second finger must not drag or close the card while a menu button is held.
        if (menuItemPressed()) return true;
        CCPoint local = m_root->convertToNodeSpace(touch->getLocation());
        if (!spatial::roundedRectContains(0.f, 0.f, W, H, kPanelRadius, local.x, local.y)) {
            if (m_tut < 0) {
                // Close when the finger lifts, not on touch-down, so a grazing touch can cancel.
                m_outsideTouch = touch;
                return true;
            }
            return Popup::ccTouchBegan(touch, event);
        }
        if (m_tut < 0 && sliderBegin(touch, local)) return true;
        if (dragBegin(touch->getLocation())) {
            m_panTouch = touch;
            return true;
        }
        return Popup::ccTouchBegan(touch, event);
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        followTouch(touch);
        if (touch == m_outsideTouch) return;
        if (touch == m_sliderTouch) {
            if (m_root) sliderUpdate(m_root->convertToNodeSpace(touch->getLocation()).x);
            return;
        }
        if (m_dragging && touch == m_panTouch) return dragMove(touch->getLocation());
        if (m_sliderTouch || m_dragging) return; // extra fingers do not steer the controls
        Popup::ccTouchMoved(touch, event);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        followTouch(touch);
        if (touch == m_outsideTouch) {
            m_outsideTouch = nullptr;
            if (m_tut < 0) close();
            return;
        }
        if (touch == m_sliderTouch) {
            if (m_root) sliderUpdate(m_root->convertToNodeSpace(touch->getLocation()).x);
            sliderEnd();
            return;
        }
        if (m_dragging && touch == m_panTouch) return dragEnd();
        if (m_sliderTouch || m_dragging) return;
        Popup::ccTouchEnded(touch, event);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        if (touch == m_outsideTouch) {
            m_outsideTouch = nullptr;
            return;
        }
        if (touch == m_sliderTouch) {
            sliderEnd();
            return;
        }
        if (m_dragging && touch == m_panTouch) dragEnd();
        if (m_sliderTouch || m_dragging) return;
        Popup::ccTouchCancelled(touch, event);
    }

    // ---- position: the card can be picked up and put down anywhere on the screen ----

    static float worldScaleOf(CCNode* node) {
        if (!node) return 1.f;
        auto t = node->nodeToWorldTransform();
        float s = std::sqrt(t.a * t.a + t.b * t.b);
        return s > .01f ? s : 1.f;
    }

    // Keep the whole card on screen, inside the device safe area (away from notches and home
    // bars), with a small margin, at any window size or aspect ratio.
    CCPoint clampPan(CCPoint offset) const {
        auto win = CCDirector::get()->getWinSize();
        constexpr float margin = 4.f;
        CCRect safe = geode::utils::getSafeAreaRect();
        float usableW = std::min(win.width, std::max(0.f, safe.size.width));
        float usableH = std::min(win.height, std::max(0.f, safe.size.height));
        float limitX = std::max(0.f, usableW * .5f - W * m_baseScale * .5f - margin);
        float limitY = std::max(0.f, usableH * .5f - H * m_baseScale * .5f - margin);
        return {std::clamp(offset.x, -limitX, limitX), std::clamp(offset.y, -limitY, limitY)};
    }

    void applyPan() {
        if (m_pan) m_pan->setPosition({W / 2.f + m_panOffset.x, H / 2.f + m_panOffset.y});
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

    // A press belongs to the card when it lands inside the rounded card but not on a control.
    // Small wobbles are still a tap, so the card only starts moving after 5 points.
    bool dragBegin(CCPoint world) {
        if (m_tut >= 0 || m_closing || !m_root || !m_pan) return false;
        if (menuItemPressed()) return false;
        CCPoint local = m_root->convertToNodeSpace(world);
        if (!spatial::roundedRectContains(0.f, 0.f, W, H, kPanelRadius, local.x, local.y)) return false;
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

    // True while any menu button in the panel or tutorial card is held down. A full rebuild
    // replaces those nodes, so it must wait until the finger lifts.
    static bool menuItemPressedIn(CCNode* node) {
        if (!node) return false;
        auto* children = node->getChildren();
        if (!children) return false;
        if (typeinfo_cast<CCMenu*>(node)) {
            for (unsigned i = 0; i < children->count(); ++i) {
                auto* item = typeinfo_cast<CCMenuItem*>(children->objectAtIndex(i));
                if (item && item->isVisible() && item->isEnabled() && item->isSelected()) return true;
            }
        }
        for (unsigned i = 0; i < children->count(); ++i) {
            if (menuItemPressedIn(static_cast<CCNode*>(children->objectAtIndex(i)))) return true;
        }
        return false;
    }

    bool menuItemPressed() const { return menuItemPressedIn(m_root); }

    // Does this point in the card's own space sit on a slider row or a real menu item?
    // Hit areas come from the real menu items, so they stay right at every panel scale and font.
    bool overControl(CCPoint local) {
        if (!m_menu || !m_root) return false;
        for (auto const& r : m_noDrag) {
            if (r.containsPoint(local)) return true;
        }
        auto* children = m_menu->getChildren();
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
    }

    // ---- building blocks ----

    CCLabelBMFont* label(std::string const& text, spatial::FontKind kind, float size, ccColor3B col, CCPoint pos,
                         CCPoint anchor = {0.f, .5f}, CCNode* parent = nullptr, float maxWidth = 0.f) {
        auto* l = spatial::createLabel(text, kind, size, col, maxWidth);
        if (!l) return nullptr;
        l->setAnchorPoint(anchor);
        l->setPosition(pos);
        (parent ? parent : m_root)->addChild(l, 5);
        return l;
    }

    // A tappable face: the callback runs on tap, then the panel redraws on the next frame.
    void addMenuItem(CCRect const& r, CCNode* face, std::function<void()> action, float bounce = 1.08f,
                     CCMenu* menu = nullptr, bool enabled = true) {
        CCMenu* host = menu ? menu : m_menu;
        auto* item = CCMenuItemExt::createSpriteExtra(face, [this, action, r, host](auto) {
            if (isGlass()) {
                m_springV -= .8f; // a gentle squash, sprung back in update()
                // r is in the host menu's space (the panel root, or the tutorial card), not
                // always in the root's, so convert from the menu this item really lives in.
                aa::glass::pointer(host->convertToWorldSpace({r.getMidX(), r.getMidY()}), true);
            }
            action();
            m_dirty = true; // redraw next frame, never from inside the tap
        });
        item->m_scaleMultiplier = bounce;
        item->setEnabled(enabled);
        item->setPosition(r.origin + r.size / 2.f);
        host->addChild(item);
    }

    // A tappable area; `draw` paints it in its own 0..w, 0..h space.
    CCNode* button(CCRect const& r, std::function<void(CCDrawNode*, CCNode*)> draw, std::function<void()> action,
                   float bounce = 1.08f, CCMenu* menu = nullptr, bool enabled = true) {
        auto face = CCNode::create();
        face->setContentSize(r.size);
        auto d = drawNode();
        face->addChild(d);
        draw(d, face);
        addMenuItem(r, face, std::move(action), bounce, menu, enabled);
        return face;
    }

    // A small pill button in the footer and the activity card.
    void ghostButton(CCRect const& r, char const* name, std::function<void()> action, bool accent = false) {
        button(r, [this, name, accent](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            spatial::pill(d, {0.f, 0.f, sz.width, sz.height}, cardFill(.08f), 1.f,
                          accent ? spatial::color(spatial::colorAccent(), .50f) : spatial::white(.11f));
            label(name, spatial::FontKind::Display, 9.4f,
                  accent ? spatial::colorAccentBright() : spatial::colorText(),
                  {sz.width / 2.f, sz.height / 2.f}, {.5f, .5f}, face, sz.width - 12.f);
        }, std::move(action));
    }

    void drawCardTitle(CCRect const& card, char const* title) {
        m_draw->drawCircle({card.getMinX() + 15.f, card.getMaxY() - 18.f}, 2.6f,
                           spatial::color(spatial::colorAccent()), 0, {0.f, 0.f, 0.f, 0.f}, 12);
        label(title, spatial::FontKind::Display, 11.5f, spatial::colorText(),
              {card.getMinX() + 23.f, card.getMaxY() - 18.f}, {0.f, .5f}, nullptr, card.size.width - 35.f);
        m_draw->drawSegment({card.getMinX() + 12.f, card.getMaxY() - 32.f},
                            {card.getMaxX() - 12.f, card.getMaxY() - 32.f}, .6f, spatial::white(.07f));
    }

    // ---- animated switches ----

    void setSwitchTarget(std::string const& id, bool on) {
        m_switchTarget[id] = on ? 1.f : 0.f;
        if (!m_switchAnim.contains(id)) m_switchAnim[id] = on ? 1.f : 0.f;
    }

    // Adds a switch draw node at `pos` in `parent`'s local space. The animation maps live on the
    // panel, so a rebuild (for a tab, a tile or any other control) never restarts the slide.
    void addSwitch(CCNode* parent, CCPoint pos, CCSize size, std::string const& id, bool on, int z = 2,
                   bool enabled = true) {
        float target = on ? 1.f : 0.f;
        m_switchTarget[id] = target;
        auto animIt = m_switchAnim.find(id);
        if (animIt == m_switchAnim.end()) {
            m_switchAnim[id] = target;
        }
        auto d = drawNode();
        d->setPosition(pos);
        parent->addChild(d, z);
        CCRect track{0.f, 0.f, size.width, size.height};
        m_switches.push_back(SwitchVisual{id, d, track, enabled});
        spatial::drawSwitch(d, track, m_switchAnim[id], enabled);
    }

    void stepSwitches(float dt) {
        float span = std::min(std::max(dt, 0.f), .05f) / .16f;
        bool changed = false;
        for (auto const& [id, target] : m_switchTarget) {
            auto it = m_switchAnim.find(id);
            if (it == m_switchAnim.end()) {
                m_switchAnim[id] = target;
                changed = true;
                continue;
            }
            float& anim = it->second;
            if (anim < target) {
                anim = std::min(target, anim + span);
                changed = true;
            } else if (anim > target) {
                anim = std::max(target, anim - span);
                changed = true;
            }
        }
        if (!changed) return;
        for (auto const& vis : m_switches) {
            auto it = m_switchAnim.find(vis.id);
            if (it != m_switchAnim.end()) spatial::drawSwitch(vis.draw, vis.track, it->second, vis.enabled);
        }
    }

    // A labelled switch row. The whole row is the tap target.
    void toggleRow(CCRect const& r, char const* name, std::string const& id, bool on, std::function<void()> flip) {
        auto face = CCNode::create();
        face->setContentSize(r.size);
        label(name, spatial::FontKind::Body, 10.2f, spatial::colorText(), {10.f, r.size.height * .5f},
              {0.f, .5f}, face, r.size.width - 62.f);
        CCRect track{r.size.width - 50.f, (r.size.height - 22.f) * .5f, 40.f, 22.f};
        addSwitch(face, track.origin, track.size, id, on, 2, true);
        addMenuItem(r, face, [this, id, on, flip = std::move(flip)] {
            flip();
            setSwitchTarget(id, !on);
        }, 1.02f);
    }

    // ---- drag sliders ----

    void applySliderValue(SliderRef& s, int value) {
        if (value == s.value) return;
        s.value = value;
        mod()->setSettingValue<int64_t>(s.key, value);
        if (s.valueLabel) {
            std::string text = fmt::format("{}{}", s.value, s.unit);
            s.valueLabel->setString(text.c_str());
        }
        if (s.draw) {
            spatial::drawSlider(s.draw, s.track, spatial::sliderFraction(s.value, s.min, s.max), s.enabled);
        }
    }

    void addSlider(CCRect const& row, CCRect const& track, Stepper const& spec, int value, bool enabled,
                   bool interactive, CCLabelBMFont* valueLabel) {
        m_noDrag.push_back(row); // the whole row belongs to the slider, so a press never moves the card
        auto d = drawNode();
        m_root->addChild(d, 4);
        spatial::drawSlider(d, track, spatial::sliderFraction(value, spec.min, spec.max), enabled);
        if (!interactive) return; // disabled rows still draw their muted slider, but never take a touch
        SliderRef ref;
        ref.key = spec.key;
        ref.min = spec.min;
        ref.max = spec.max;
        ref.step = spec.step;
        ref.unit = spec.unit ? spec.unit : "";
        ref.row = row;
        ref.track = track;
        ref.draw = d;
        ref.valueLabel = valueLabel;
        ref.value = value;
        ref.enabled = enabled;
        m_sliders.push_back(ref);
    }

    bool sliderBegin(CCTouch* touch, CCPoint local) {
        if (m_tut >= 0) return false;
        for (int i = 0; i < static_cast<int>(m_sliders.size()); ++i) {
            auto const& s = m_sliders[i];
            if (!s.enabled || !s.row.containsPoint(local)) continue;
            m_sliderTouch = touch;
            m_sliderIndex = i;
            sliderUpdate(local.x);
            if (isGlass()) aa::glass::pointer(touch->getLocation(), true);
            return true;
        }
        return false;
    }

    void sliderUpdate(float localX) {
        if (m_sliderIndex < 0 || m_sliderIndex >= static_cast<int>(m_sliders.size())) return;
        SliderRef& s = m_sliders[m_sliderIndex];
        int value = spatial::sliderValueAt(localX, s.track.getMinX() + kThumbRadius,
                                           s.track.getMaxX() - kThumbRadius, s.min, s.max, s.step);
        applySliderValue(s, value);
    }

    void sliderEnd() {
        m_sliderTouch = nullptr;
        m_sliderIndex = -1;
    }

    // One place for the spring result, so a rebuild never applies a different shape for a frame.
    // Classic never springs: its card stays exactly where and how it always was in that theme.
    void applyCardSpring() {
        if (!m_root) return;
        if (!isGlass()) {
            m_root->setScale(m_baseScale);
            m_root->setPosition({W / 2.f, H / 2.f});
            return;
        }
        float sx = m_spring, sy = m_spring;
        if (m_spring < 1.f) { // press: a little wider, a little shorter
            float squash = 1.f - m_spring;
            sx = 1.f + .45f * squash;
            sy = 1.f - .75f * squash;
        }
        // Hover and tap squash must not push the card outside the screen on a narrow display.
        auto win = CCDirector::get()->getWinSize();
        float fitX = std::max(1.f, (win.width - 8.f) / std::max(1.f, W * m_baseScale));
        float fitY = std::max(1.f, (win.height - 8.f) / std::max(1.f, H * m_baseScale));
        sx = std::min(sx, fitX);
        sy = std::min(sy, fitY);
        m_root->setScale(m_baseScale * sx, m_baseScale * sy);
        m_root->setPosition({W / 2.f, H / 2.f + (m_spring - 1.f) * 40.f});
    }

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

    // ---- the panel ----

    void build() {
        loadSavedTheme();
        m_root->removeAllChildren();
        m_noDrag.clear();
        m_switches.clear();
        m_sliders.clear();
        m_sliderTouch = nullptr;
        m_sliderIndex = -1;
        m_tutShade = nullptr;
        m_cpsLabel = nullptr;
        auto win = CCDirector::get()->getWinSize();
        bool firstLayout = m_builtFor.width <= .5f;
        bool resized = !firstLayout &&
                       (std::abs(win.width - m_builtFor.width) > .5f || std::abs(win.height - m_builtFor.height) > .5f);
        m_builtFor = win;
        // Floor the scale: a minimised or transitional window can report a tiny size, and a
        // negative scale would flip the whole card.
        m_baseScale = std::max(0.05f, std::min({num("ui-panel-size") / 100.f,
                                                (win.width - 8.f) / W, (win.height - 8.f) / H}));
        // A new open or a rotated phone puts the card back where it was left; a tab change keeps it.
        if (firstLayout || resized) restorePan();
        applyCardSpring();

        m_back = drawNode();
        m_root->addChild(m_back, 0);
        m_draw = drawNode();
        m_root->addChild(m_draw, 3);
        m_logo = geode::createModLogo(Mod::get()); // the icon, made fresh so the rebuild cannot leave it dangling
        if (m_logo) m_root->addChild(m_logo, 4);
        m_menu = CCMenu::create();
        m_menu->setPosition({0.f, 0.f});
        m_root->addChild(m_menu, 10);

        // Only the main window uses the GPU glass shader; inner cards stay flat on m_draw.
        if (isGlass()) {
            aa::glass::setStyle(isFrosted() ? aa::GlassStyle::Frosted : aa::GlassStyle::Liquid);
            for (int i = 4; i >= 1; --i) {
                float g = i * 5.f;
                spatial::roundRect(m_back, {-g + 2.f, -g - 6.f, W + 2.f * g - 4.f, H + 2.f * g}, kPanelRadius + g,
                                   ccc4f(0.f, 0.f, 0.f, .03f + (4 - i) * .012f));
            }
            aa::glass::setSurfaceColor(spatial::colorBg());
            bool attached = false;
            if (auto* glass = aa::LiquidGlassPanel::attach(m_draw)) {
                glass->add({0.f, 0.f, W, H}, kPanelRadius, spatial::color(spatial::colorBg(), .80f),
                           spatial::white(.15f), 0.f);
                attached = true;
            }
            if (!attached) {
                spatial::roundRect(m_back, {0.f, 0.f, W, H}, kPanelRadius,
                                   spatial::color(spatial::colorBg(), .94f), 1.f, spatial::white(.15f));
            }
            if (!m_glassSession) {
                m_glassSession = true;
                m_glassRetry = 0.f;
                if (anotherPopupOpen()) aa::glass::endSession();
                else aa::glass::beginSession(this);
            }
        } else {
            if (m_glassSession) {
                m_glassSession = false;
                aa::glass::endSession();
            }
            for (int i = 4; i >= 1; --i) {
                float g = i * 3.5f;
                spatial::roundRect(m_back, {-g, -g - 3.f, W + 2.f * g, H + 2.f * g}, kPanelRadius + g,
                                   ccc4f(0.f, 0.f, 0.f, .05f + (4 - i) * .018f));
            }
            spatial::roundRect(m_back, {0.f, 0.f, W, H}, kPanelRadius,
                               spatial::color(spatial::colorBg(), .985f), 1.f, spatial::white(.15f));
        }

        header();
        tabs();
        subRail();
        switch (m_tab) {
            case 0: liveTab(); break;
            case 1: speedTab(); break;
            case 2: modesTab(); break;
            default: waveTab(); break;
        }
        footer();
        if (m_tut >= 0) tutorial();

        auto live = aa::liveView();
        m_seenLog = aa::eventCount();
        m_seenActive = live.active;
        m_seenEnabled = live.enabled;
    }

    void header() {
        float cy = H - HEAD / 2.f;

        // the mod's own icon, from the packaged logo.png (made from altflow.png)
        if (m_logo) {
            m_logo->setScale(28.f / 50.f); // the logo node is 50x50
            m_logo->setPosition({PAD + 14.f, cy});
        }
        label("Alt Flow", spatial::FontKind::Display, 17.f, spatial::colorText(), {PAD + 36.f, cy + 5.f},
              {0.f, .5f}, nullptr, kGripX - 22.f - PAD - 36.f);
        label("Flow control", spatial::FontKind::Body, 8.2f, spatial::colorMuted(), {PAD + 36.f, cy - 9.f},
              {0.f, .5f}, nullptr, kGripX - 22.f - PAD - 36.f);

        // The drag dots: a quiet handle that shows the whole card can be picked up and moved.
        for (int row = -1; row <= 1; ++row) {
            for (int col = 0; col < 2; ++col) {
                m_draw->drawCircle({kGripX + (col - .5f) * 5.f, cy + row * 4.f}, 1.2f,
                                   spatial::color(spatial::colorMuted(), .8f), 0, {0.f, 0.f, 0.f, 0.f}, 8);
            }
        }
        m_draw->drawSegment({PAD, H - HEAD + .5f}, {W - PAD, H - HEAD + .5f}, .6f, spatial::white(.06f));

        // Back to the middle. The card glides there, and the saved place is cleared too.
        button(resetPosRect(), [](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            spatial::roundRect(d, {0.f, 0.f, sz.width, sz.height}, sz.width / 2.f,
                               spatial::color(spatial::colorCard(), .72f), 1.f, spatial::white(.10f));
            spatial::drawResetIcon(d, sz, spatial::colorText(), .86f);
        }, [this] { resetPan(); }, 1.08f);

        button(helpRect(), [this](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            spatial::roundRect(d, {0.f, 0.f, sz.width, sz.height}, sz.width / 2.f,
                               spatial::color(spatial::colorCard(), .72f), 1.f, spatial::white(.10f));
            spatial::drawHelpGlyph(d, sz, spatial::colorText(), .86f);
        }, [this] { startTutorial(); }, 1.08f);

        button(closeRect(), [](CCDrawNode* d, CCNode* face) {
            auto sz = face->getContentSize();
            spatial::roundRect(d, {0.f, 0.f, sz.width, sz.height}, sz.width / 2.f,
                               spatial::color(spatial::colorCard(), .72f), 1.f, spatial::white(.10f));
            spatial::drawCloseIcon(d, sz, spatial::colorText(), .86f);
        }, [this] { this->close(); }, 1.08f);

        // The master assist switch: the pill and a clear label, the whole area is tappable.
        bool on = flag("enabled");
        CCRect master = masterRect();
        auto face = CCNode::create();
        face->setContentSize(master.size);
        label("Assist", spatial::FontKind::Body, 9.6f, on ? spatial::colorText() : spatial::colorMuted(),
              {40.f, master.size.height * .5f}, {1.f, .5f}, face, 38.f);
        addSwitch(face, {50.f, 4.f}, {42.f, 24.f}, "enabled", on, 2, true);
        addMenuItem(master, face, [this, on] {
            aa::toggleAssist();
            setSwitchTarget("enabled", !on);
        }, 1.06f);
    }

    // A floating pill bar with a sliding teal highlight behind the active page.
    void tabs() {
        CCRect r = tabsRect();
        m_noDrag.push_back(r); // the pill bar is a control surface, not a drag handle
        spatial::roundRect(m_draw, r, r.size.height / 2.f, spatial::color(spatial::colorSurface(), .72f),
                           1.f, spatial::white(.10f));
        float slot = tabSlot();
        float pillH = r.size.height - 8.f;
        float pillW = slot - 6.f;
        float x = tabCenterX(m_tab), y = r.getMidY();

        auto pill = drawNode();
        spatial::glow(pill, {-pillW / 2.f, -pillH / 2.f, pillW, pillH}, pillH / 2.f,
                      spatial::colorAccent(), .55f);
        spatial::roundRect(pill, {-pillW / 2.f, -pillH / 2.f, pillW, pillH}, pillH / 2.f,
                           spatial::color(spatial::colorAccent(), .98f));
        pill->setPosition({m_pillFrom >= 0.f ? m_pillFrom : x, y});
        m_root->addChild(pill, 6);
        if (m_pillFrom >= 0.f) pill->runAction(CCEaseExponentialOut::create(CCMoveTo::create(.25f, {x, y})));
        m_pillFrom = -1.f;

        for (int i = 0; i < 4; ++i) {
            CCRect slotRect{r.getMinX() + 4.f + slot * i, r.getMinY(), slot, r.size.height};
            button(slotRect, [this, i](CCDrawNode*, CCNode* face) {
                auto sz = face->getContentSize();
                bool active = i == m_tab;
                label(kTabs[i], spatial::FontKind::Display, 10.2f,
                      active ? spatial::hex(0x042F2E) : spatial::colorMuted(),
                      {sz.width / 2.f, sz.height / 2.f}, {.5f, .5f}, face, sz.width - 8.f);
            }, [this, i] {
                if (i == m_tab) return;
                m_pillFrom = tabCenterX(m_tab);
                m_tab = i;
                m_resetArm = 0.f;
            }, 1.f);
        }
    }

    // Page heading on the left; the three-way theme pill on the right.
    void subRail() {
        CCRect pill = themePillRect();
        m_noDrag.push_back(pill); // the theme pill is a control surface, not a drag handle
        float y = pill.getMidY();
        m_draw->drawCircle({PAD + 5.f, y}, 5.5f, spatial::color(spatial::colorAccent(), .16f), 0,
                           {0.f, 0.f, 0.f, 0.f}, 16);
        m_draw->drawCircle({PAD + 5.f, y}, 2.4f, spatial::color(spatial::colorAccent()), 0,
                           {0.f, 0.f, 0.f, 0.f}, 12);
        label(kPageHeadings[m_tab], spatial::FontKind::Display, 11.2f, spatial::colorText(),
              {PAD + 16.f, y}, {0.f, .5f}, nullptr, pill.getMinX() - (PAD + 16.f) - 10.f);

        spatial::roundRect(m_draw, pill, 13.f, spatial::color(spatial::colorSurface(), .70f),
                           1.f, spatial::white(.10f));
        constexpr float inset = 3.f, gap = 2.f;
        float segW = (pill.size.width - 2.f * inset - 2.f * gap) / 3.f;
        float segH = pill.size.height - 2.f * inset;
        for (int i = 0; i < aa::kThemeCount; ++i) {
            aa::Theme theme = aa::kThemeOrder[i];
            bool on = theme == g_theme;
            CCRect seg{pill.getMinX() + inset + i * (segW + gap), pill.getMinY() + inset, segW, segH};
            button(seg, [this, i, on](CCDrawNode* d, CCNode* face) {
                auto sz = face->getContentSize();
                if (on) {
                    spatial::roundRect(d, {0.f, 0.f, sz.width, sz.height}, sz.height / 2.f,
                                       spatial::color(spatial::colorAccent(), .16f), 1.f,
                                       spatial::color(spatial::colorAccent(), .65f));
                }
                label(kThemeNames[i], spatial::FontKind::Body, 8.6f,
                      on ? spatial::colorText() : spatial::colorMuted(),
                      {sz.width / 2.f, sz.height / 2.f}, {.5f, .5f}, face, sz.width - 6.f);
            }, [theme] { saveTheme(theme); }, 1.f);
        }
    }

    void liveTab() {
        auto live = aa::liveView();

        // ---- status card ----
        CCRect card = statusCardRect();
        drawCard(m_draw, card, 14.f);
        ccColor3B tone = !live.enabled ? spatial::colorMuted() : live.active ? spatial::colorGood() : spatial::colorAccent();
        CCPoint dot{card.getMinX() + 16.f, card.getMaxY() - 18.f};
        if (live.active) {
            m_draw->drawCircle(dot, 7.5f, spatial::color(spatial::colorGood(), .16f), 0, {0.f, 0.f, 0.f, 0.f}, 20);
        }
        m_draw->drawCircle(dot, 3.3f, spatial::color(tone), 0, {0.f, 0.f, 0.f, 0.f}, 16);
        label(!live.enabled ? "Off" : live.active ? "Spamming" : "Watching", spatial::FontKind::Body, 9.6f,
              spatial::colorMuted(), {dot.x + 10.f, dot.y}, {0.f, .5f}, nullptr, card.size.width - 52.f);

        float cpsY = card.getMaxY() - 58.f;
        if (live.active) {
            m_draw->drawCircle({card.getMidX(), cpsY}, 34.f, spatial::color(spatial::colorAccent(), .05f), 0,
                               {0.f, 0.f, 0.f, 0.f}, 36);
            m_draw->drawCircle({card.getMidX(), cpsY}, 26.f, spatial::color(spatial::colorAccent(), .06f), 0,
                               {0.f, 0.f, 0.f, 0.f}, 32);
        }
        m_cpsLabel = label(cpsText(live), spatial::FontKind::Display, 38.f,
                           live.active ? spatial::colorGood() : spatial::colorText(),
                           {card.getMidX(), cpsY}, {.5f, .5f}, nullptr, card.size.width - 24.f);
        std::string caption = live.active ? "assist CPS" : "your CPS";
        // only when what it really sends is far from what you set (so a problem can't hide)
        if (live.active && live.sent > 0.0 && std::abs(live.sent - live.cps) > std::max(2.0, live.cps * 0.2))
            caption = fmt::format("assist CPS, sending {:.0f}", live.sent);
        label(caption, spatial::FontKind::Body, 8.8f, spatial::colorMuted(),
              {card.getMidX(), card.getMaxY() - 84.f}, {.5f, .5f}, nullptr, card.size.width - 18.f);
        float divY = card.getMaxY() - 96.f;
        m_draw->drawSegment({card.getMinX() + 14.f, divY}, {card.getMaxX() - 14.f, divY}, .6f, spatial::white(.08f));

        std::string a, b;
        if (!live.enabled) a = "Assist is off", b = "Turn Assist back on";
        else if (live.active) a = titleCase(live.mode), b = live.path ? live.path : live.straight ? "Flying straight" : "Steady rhythm";
        else if (live.inLevel && !live.modeOn) a = fmt::format("{} is off", titleCase(live.mode)), b = "Turn it on in Modes";
        else a = fmt::format("Spam {}+ CPS", num("trigger-cps")), b = "to hand it over";
        label(a, spatial::FontKind::Body, 10.2f, spatial::colorText(), {card.getMidX(), card.getMaxY() - 112.f},
              {.5f, .5f}, nullptr, card.size.width - 20.f);
        label(b, spatial::FontKind::Body, 8.8f, spatial::colorMuted(), {card.getMidX(), card.getMaxY() - 127.f},
              {.5f, .5f}, nullptr, card.size.width - 20.f);

        CCRect sc = showCpsRect();
        spatial::roundRect(m_draw, sc, 10.f, spatial::color(spatial::colorSurface(), .55f), 1.f, spatial::white(.08f));
        bool showOn = flag("show-cps");
        toggleRow(sc, "CPS on screen", "show-cps", showOn, [showOn] {
            mod()->setSettingValue<bool>("show-cps", !showOn);
        });

        // ---- activity card ----
        CCRect feed = activityRect();
        drawCard(m_draw, feed, 14.f);
        label("Activity", spatial::FontKind::Display, 12.f, spatial::colorText(),
              {feed.getMinX() + 14.f, feed.getMaxY() - 20.f}, {0.f, .5f}, nullptr, feed.size.width - 84.f);
        ghostButton({feed.getMaxX() - 14.f - 46.f, feed.getMaxY() - 33.f, 46.f, 22.f}, "Clear", [] { aa::clearLog(); });
        float feedDiv = feed.getMaxY() - 41.f;
        m_draw->drawSegment({feed.getMinX() + 12.f, feedDiv}, {feed.getMaxX() - 12.f, feedDiv}, .6f, spatial::white(.07f));

        auto& log = aa::eventLog();
        if (log.empty()) {
            for (int k = 0; k < 3; ++k) {
                float y = feed.getMaxY() - 75.f - k * 9.f;
                m_draw->drawCircle({feed.getMidX() - 28.f, y}, 1.4f,
                                   spatial::color(spatial::colorMuted(), .38f), 0, {0.f, 0.f, 0.f, 0.f}, 8);
                m_draw->drawSegment({feed.getMidX() - 22.f, y}, {feed.getMidX() + 28.f - k * 10.f, y}, 1.4f,
                                    spatial::color(spatial::colorMuted(), .26f));
            }
            label("Nothing yet", spatial::FontKind::Body, 10.5f, spatial::colorText(),
                  {feed.getMidX(), feed.getMaxY() - 116.f}, {.5f, .5f}, nullptr, feed.size.width - 24.f);
            label("Spam a ship section to see it work.", spatial::FontKind::Body, 8.8f, spatial::colorMuted(),
                  {feed.getMidX(), feed.getMaxY() - 133.f}, {.5f, .5f}, nullptr, feed.size.width - 28.f);
        } else {
            int row = 0;
            for (auto it = log.rbegin(); it != log.rend() && row < 4; ++it, ++row) {
                auto parts = splitLine(*it);
                float cy = feed.getMaxY() - 56.f - row * 33.f;
                bool latest = row == 0;
                m_draw->drawCircle({feed.getMinX() + 18.f, cy}, latest ? 2.8f : 2.1f,
                                   spatial::color(latest ? spatial::colorAccent() : spatial::colorMuted(), latest ? 1.f : .8f),
                                   0, {0.f, 0.f, 0.f, 0.f}, 12);
                float width = feed.size.width - 44.f;
                bool two = !parts.second.empty();
                label(parts.first, spatial::FontKind::Body, 10.2f, latest ? spatial::colorText() : spatial::colorMuted(),
                      {feed.getMinX() + 30.f, cy + (two ? 5.5f : 0.f)}, {0.f, .5f}, nullptr, width);
                if (two) label(parts.second, spatial::FontKind::Body, 8.6f, spatial::colorMuted(),
                               {feed.getMinX() + 30.f, cy - 6.5f}, {0.f, .5f}, nullptr, width);
            }
        }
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

    void sliderRow(CCRect const& r, Stepper const& spec, bool enabled = true) {
        int v = num(spec.key);
        label(spec.name, spatial::FontKind::Body, 10.2f, enabled ? spatial::colorText() : spatial::colorMuted(),
              {r.getMinX() + 10.f, r.getMinY() + 21.f}, {0.f, .5f}, nullptr, r.size.width - 74.f);
        auto* valueLabel = label(fmt::format("{}{}", v, spec.unit), spatial::FontKind::Display, 10.2f,
                                 enabled ? spatial::colorAccentBright() : spatial::colorMuted(),
                                 {r.getMaxX() - 10.f, r.getMinY() + 21.f}, {1.f, .5f}, nullptr, 58.f);
        CCRect track{r.getMinX() + 10.f, r.getMinY() + 4.f, r.size.width - 20.f, 12.f};
        addSlider(r, track, spec, v, enabled, enabled, valueLabel);
    }

    void speedTab() {
        static Stepper const behavior[] = {
            {"trigger-cps", "Trigger CPS", 3, 30, 1, ""},
            {"hold-percent", "Hold", 10, 90, 5, "%"},
        };
        static Stepper const byMode[] = {
            {"cps-ship", "Ship", 2, 60, 1, ""},
            {"cps-wave", "Wave", 2, 60, 1, ""},
            {"cps-ufo", "UFO", 2, 60, 1, ""},
            {"cps-swing", "Swing", 2, 60, 1, ""},
            {"target-cps", "Other modes", 2, 60, 1, ""}, // cube, ball, robot, spider
        };
        CCRect left = speedCardRect(0);
        CCRect right = speedCardRect(1);
        drawCard(m_draw, left, 14.f);
        drawCard(m_draw, right, 14.f);
        drawCardTitle(left, "Behavior");
        drawCardTitle(right, "CPS by mode");

        sliderRow(speedRow(0, 0), behavior[0]);
        sliderRow(speedRow(0, 1), behavior[1]);
        bool straight = flag("go-straight");
        toggleRow(speedRow(0, 2), "Go straight", "go-straight", straight, [straight] {
            mod()->setSettingValue<bool>("go-straight", !straight);
        });
        bool quick = flag("quick-start");
        toggleRow(speedRow(0, 3), "Quick start", "quick-start", quick, [quick] {
            mod()->setSettingValue<bool>("quick-start", !quick);
        });
        bool match = mod()->getSettingValue<std::string>("rhythm") == "match your speed";
        toggleRow(speedRow(0, 4), "Match my speed", "rhythm", match, [match] {
            mod()->setSettingValue<std::string>("rhythm", match ? "fixed" : "match your speed");
        });
        for (int i = 0; i < 5; ++i) sliderRow(speedRow(1, i), byMode[i]);
    }

    void modesTab() {
        auto gm = GameManager::get();
        auto c1 = gm->colorForIdx(gm->getPlayerColor());
        auto c2 = gm->colorForIdx(gm->getPlayerColor2());
        for (int i = 0; i < 8; ++i) {
            std::string key = fmt::format("mode-{}", kModes[i]);
            bool on = flag(key.c_str());
            CCRect r = tileRect(i);
            float w = r.size.width, h = r.size.height;
            auto face = CCNode::create();
            face->setContentSize(r.size);
            auto d = drawNode();
            face->addChild(d, 0);
            if (on) {
                spatial::glow(d, {2.f, 2.f, w - 4.f, h - 4.f}, 12.f, spatial::colorAccent(), .55f);
                spatial::roundRect(d, {0.f, 0.f, w, h}, 14.f,
                                   spatial::color(spatial::colorCard(), isGlass() ? .64f : .82f), 1.3f,
                                   spatial::color(spatial::colorAccent(), .85f));
            } else {
                spatial::roundRect(d, {0.f, 0.f, w, h}, 14.f, cardFill(), 1.f, cardEdge());
            }

            auto type = static_cast<IconType>(i);
            auto icon = SimplePlayer::create(1);
            icon->updatePlayerFrame(gm->activeIconForType(type), type);
            icon->setColors(c1, c2); // always your own icon in your own colors, on or off
            icon->setScale((i == 5 || i == 6) ? .5f : .62f); // robot and spider are tall
            icon->setPosition({w / 2.f, 59.f});
            face->addChild(icon, 2);
            label(kModeNames[i], spatial::FontKind::Body, 9.5f,
                  on ? spatial::colorText() : spatial::colorMuted(), {w / 2.f, 31.f}, {.5f, .5f}, face, w - 10.f);
            addSwitch(face, {w / 2.f - 16.f, 8.f}, {32.f, 14.f}, key, on, 1, true);
            addMenuItem(r, face, [this, key, on] {
                mod()->setSettingValue<bool>(key, !on);
                setSwitchTarget(key, !on);
            }, 1.04f);
        }
    }

    void waveTab() {
        static char const* const keys[] = {"straight", "up", "down"};
        static char const* const names[] = {"Level", "Up", "Down"};
        std::string path = mod()->getSettingValue<std::string>("wave-path");
        int angle = num("wave-angle");
        bool control = flag("wave-control");

        // On: your clicks steer the wave directly. Off (normal): the automatic wave path below.
        CCRect cr = controlRowRect();
        {
            auto face = CCNode::create();
            face->setContentSize(cr.size);
            auto d = drawNode();
            face->addChild(d, 0);
            spatial::roundRect(d, {0.f, 0.f, cr.size.width, cr.size.height}, 14.f, cardFill(), 1.f, cardEdge());
            if (control) {
                spatial::roundRect(d, {1.f, 1.f, cr.size.width - 2.f, cr.size.height - 2.f}, 13.f,
                                   spatial::color(spatial::colorAccent(), .07f), 1.f,
                                   spatial::color(spatial::colorAccent(), .34f));
            }
            label("Controllable wave", spatial::FontKind::Display, 10.8f, spatial::colorText(),
                  {14.f, 23.f}, {0.f, .5f}, face, cr.size.width - 86.f);
            label("Hold longer to climb, shorter to fall", spatial::FontKind::Body, 8.4f, spatial::colorMuted(),
                  {14.f, 10.5f}, {0.f, .5f}, face, cr.size.width - 86.f);
            addSwitch(face, {cr.size.width - 14.f - 42.f, 8.f}, {42.f, 22.f}, "wave-control", control, 2, true);
            addMenuItem(cr, face, [this, control] {
                mod()->setSettingValue<bool>("wave-control", !control);
                setSwitchTarget("wave-control", !control);
            }, 1.02f);
        }

        for (int i = 0; i < 3; ++i) {
            bool on = !control && path == keys[i];
            CCRect r = pathTileRect(i);
            float w = r.size.width, h = r.size.height;
            std::string pathKey = keys[i];
            auto face = CCNode::create();
            face->setContentSize(r.size);
            auto d = drawNode();
            face->addChild(d, 0);
            if (on) {
                spatial::glow(d, {2.f, 2.f, w - 4.f, h - 4.f}, 12.f, spatial::colorAccent(), .55f);
                spatial::roundRect(d, {0.f, 0.f, w, h}, 14.f,
                                   spatial::color(spatial::colorCard(), isGlass() ? .64f : .82f), 1.3f,
                                   spatial::color(spatial::colorAccent(), .85f));
            } else {
                spatial::roundRect(d, {0.f, 0.f, w, h}, 14.f, cardFill(), 1.f, cardEdge());
            }
            drawTrail(d, {w / 2.f, 57.f}, 72.f, i == 1 ? 1 : i == 2 ? -1 : 0, static_cast<float>(angle),
                      on ? spatial::color(spatial::colorAccentBright()) : spatial::color(spatial::colorMuted()), 26.f);
            label(names[i], spatial::FontKind::Body, 9.6f, on ? spatial::colorText() : spatial::colorMuted(),
                  {w / 2.f, 15.f}, {.5f, .5f}, face, w - 12.f);
            addMenuItem(r, face, [this, pathKey] {
                mod()->setSettingValue<std::string>("wave-path", pathKey);
                mod()->setSettingValue<bool>("wave-control", false); // picking an automatic path means automatic
                setSwitchTarget("wave-control", false);
            }, 1.04f);
        }

        bool angleActive = !(control || path == "straight");
        CCRect ar = angleRowRect();
        drawCard(m_draw, ar, 14.f);
        static Stepper const angleSpec = {"wave-angle", "Angle", 5, 35, 5, " deg"};
        int av = num("wave-angle");
        label("Angle", spatial::FontKind::Body, 10.2f, angleActive ? spatial::colorText() : spatial::colorMuted(),
              {ar.getMinX() + 14.f, ar.getMinY() + ar.size.height - 15.f}, {0.f, .5f}, nullptr, ar.size.width - 120.f);
        auto* valueLabel = label(fmt::format("{} deg", av), spatial::FontKind::Display, 10.2f,
                                 angleActive ? spatial::colorAccentBright() : spatial::colorMuted(),
                                 {ar.getMaxX() - 14.f, ar.getMinY() + ar.size.height - 15.f}, {1.f, .5f}, nullptr, 72.f);
        CCRect angleTrack{ar.getMinX() + 14.f, ar.getMinY() + 8.f, ar.size.width - 28.f, 14.f};
        addSlider(ar, angleTrack, angleSpec, av, angleActive, angleActive, valueLabel);
        if (!angleActive) { // the angle only tilts the automatic Up and Down paths
            auto dim = drawNode();
            spatial::roundRect(dim, ar, 14.f, spatial::color(spatial::colorBg(), .55f));
            m_root->addChild(dim, 7);
        }
    }

    void footer() {
        m_draw->drawSegment({PAD, FOOT}, {W - PAD, FOOT}, .6f, spatial::white(.07f));
        static char const* const hints[] = {
            isMobile() ? "Pause menu button opens this" : "F5 opens this, F7 turns it on or off",
            "Speeds are clicks per second.",
            "It only takes over in the modes you pick.",
            "Hold longer to climb, shorter to fall.",
        };
        std::string hint = hints[m_tab];
        if (m_tab == 3) { // the Wave page says which way it is set to steer
            hint = flag("wave-control")
                       ? "You steer directly: hold longer to climb, shorter to fall."
                       : "Level holds your height, Up and Down lean from it.";
        }
        if (m_tab == 0 && aa::liveView().active) {
            hint = "Stop spamming or hold the button to take control back.";
        }
        bool levelButtons = m_tab == 0 && aa::levelProfileAvailable();
        if (levelButtons) {
            hint = "Saved for this level.";
        } else if (m_tab == 0) {
            auto version = runningVersion();
            if (!version.empty()) {
                if (version[0] == 'v' || version[0] == 'V') version.erase(0, 1);
                hint += "  v" + version;
            }
        }
        float right = (m_tab == 1 ? resetRect().getMinX() : levelButtons ? levelSaveRect().getMinX() : settingsRect().getMinX()) - 10.f;
        label(hint, spatial::FontKind::Body, 9.2f, spatial::colorMuted(), {PAD, 21.f}, {0.f, .5f}, nullptr, right - PAD);
        if (m_tab == 1) {
            ghostButton(resetRect(), "Recommended", [] {
                for (auto key : kPresetKeys) {
                    if (auto setting = mod()->getSetting(key)) setting->reset();
                }
                Notification::create("Recommended settings applied", NotificationIcon::Success, .8f)->show();
            }, true);
        }
        if (levelButtons) {
            ghostButton(levelSaveRect(), "Save", [] {
                if (aa::saveLevelProfileNow()) Notification::create("Level profile saved", NotificationIcon::Success, .8f)->show();
                else Notification::create("Could not save this level", NotificationIcon::Warning, 1.2f)->show();
            });
            ghostButton(levelResetRect(), m_resetArm > 0.f ? "Sure?" : "Reset level", [this] {
                if (m_resetArm <= 0.f) {
                    m_resetArm = 2.5f;
                    Notification::create("Tap Reset level again to use the default", NotificationIcon::Info, 1.2f)->show();
                    return;
                }
                m_resetArm = 0.f;
                if (aa::resetLevelProfileToDefault()) Notification::create("Level reset to default", NotificationIcon::Success, .8f)->show();
                else Notification::create("Could not reset this level", NotificationIcon::Warning, 1.2f)->show();
            });
        }
        ghostButton(settingsRect(), "All settings", [] { openSettingsPopup(mod()); });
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
            m_pillFrom = tabCenterX(m_tab);
            m_tab = steps[step].tab;
        }
        m_tut = step;
        m_tutTime = 0.f;
        auto t = steps[step].target;
        m_spotGoal = t.size.width > 0.f ? grow(t, 4.f) : CCRect{W / 2.f, H / 2.f, 0.f, 0.f};
        m_dirty = true;
    }

    // the card goes below, above, right or left of the spotlight, whichever fits first
    static CCPoint cardOrigin(CCRect t, CCSize c) {
        float m = 6.f, gap = 6.f;
        CCPoint middle{(W - c.width) / 2.f, (H - c.height) / 2.f};
        if (t.size.width <= 0.f) return middle;
        float x = std::clamp(t.getMidX() - c.width / 2.f, m, W - m - c.width);
        float y = std::clamp(t.getMidY() - c.height / 2.f, m, H - m - c.height);
        if (t.getMinY() - gap - c.height >= 2.f) return {x, t.getMinY() - gap - c.height};
        if (t.getMaxY() + gap + c.height <= H - 2.f) return {x, t.getMaxY() + gap};
        if (t.getMaxX() + gap + c.width <= W - m) return {t.getMaxX() + gap, y};
        if (t.getMinX() - gap - c.width >= m) return {t.getMinX() - gap - c.width, y};
        return middle;
    }

    void tutorial() {
        m_menu->setEnabled(false); // only the card's buttons work during the tour
        auto const& steps = tutorialSteps();
        if (m_tut < 0 || m_tut >= static_cast<int>(steps.size())) return;
        auto const& step = steps[m_tut];
        auto layer = CCNode::create();
        m_root->addChild(layer, 50);
        m_tutShade = drawNode();
        layer->addChild(m_tutShade, 0);

        CCSize cs{236.f, 116.f};
        auto origin = cardOrigin(grow(step.target, step.target.size.width > 0.f ? 4.f : 0.f), cs);
        auto card = CCNode::create();
        card->setContentSize(cs);
        card->setAnchorPoint({.5f, .5f});
        card->setPosition(origin + cs / 2.f);
        layer->addChild(card, 5);

        auto glowNode = drawNode();
        card->addChild(glowNode, -2);
        spatial::glow(glowNode, {0.f, 0.f, cs.width, cs.height}, 18.f, spatial::colorAccent(), .75f);
        auto d = drawNode();
        card->addChild(d, 0);
        spatial::roundRect(d, {0.f, 0.f, cs.width, cs.height}, 18.f, spatial::color(spatial::colorBg(), .96f),
                           1.25f, spatial::color(spatial::colorAccent(), .70f));
        spatial::roundRect(d, {12.f, cs.height - 4.5f, cs.width - 24.f, 2.f}, 1.f, spatial::white(.18f));
        label(step.title, spatial::FontKind::Display, 13.f, spatial::colorText(),
              {16.f, cs.height - 23.f}, {0.f, .5f}, card, cs.width - 32.f);
        label(isMobile() && step.mobileText ? step.mobileText : step.text, spatial::FontKind::Body, 9.5f,
              spatial::colorMuted(), {16.f, cs.height - 39.f}, {0.f, 1.f}, card, cs.width - 32.f);

        int count = static_cast<int>(steps.size());
        label(fmt::format("{} / {}", m_tut + 1, count), spatial::FontKind::Body, 9.2f, spatial::colorMuted(),
              {16.f, 19.f}, {0.f, .5f}, card);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        card->addChild(menu, 10);
        bool last = m_tut == count - 1;
        CCRect nextR{cs.width - 14.f - 52.f, 6.f, 52.f, 26.f};
        button(nextR, [this, last](CCDrawNode* bd, CCNode* face) {
            auto sz = face->getContentSize();
            spatial::pill(bd, {0.f, 0.f, sz.width, sz.height}, spatial::color(spatial::colorAccent(), .98f));
            label(last ? "Done" : "Next", spatial::FontKind::Display, 9.4f, spatial::hex(0x042F2E),
                  {sz.width / 2.f, sz.height / 2.f}, {.5f, .5f}, face, sz.width - 8.f);
        }, [this] { goToStep(m_tut + 1); }, 1.08f, menu);
        if (!last) {
            CCRect skipR{nextR.getMinX() - 6.f - 44.f, 6.f, 44.f, 26.f};
            button(skipR, [this](CCDrawNode* bd, CCNode* face) {
                auto sz = face->getContentSize();
                spatial::pill(bd, {0.f, 0.f, sz.width, sz.height}, spatial::color(spatial::colorCard(), .72f),
                              1.f, spatial::white(.12f));
                label("Skip", spatial::FontKind::Body, 9.2f, spatial::colorMuted(),
                      {sz.width / 2.f, sz.height / 2.f}, {.5f, .5f}, face, sz.width - 8.f);
            }, [this] { finishTutorial(); }, 1.08f, menu);
        }

        card->setScale(.92f);
        card->runAction(CCEaseBackOut::create(CCScaleTo::create(.28f, 1.f)));
        tutorialFrame(0.f);
    }

    // A shade with a rounded hole that glides to the target.
    void tutorialFrame(float dt) {
        if (!m_tutShade) return;
        m_tutTime += dt;
        float k = 1.f - std::exp(-dt * 12.f);
        m_spot.origin = m_spot.origin + (m_spotGoal.origin - m_spot.origin) * k;
        m_spot.size = CCSize{m_spot.size.width + (m_spotGoal.size.width - m_spot.size.width) * k,
                             m_spot.size.height + (m_spotGoal.size.height - m_spot.size.height) * k};

        auto shade = ccc4f(0.f, 0.f, 0.f, .62f);
        auto s = m_spot;
        m_tutShade->clear();
        if (s.size.width < 2.f || s.size.height < 2.f) {
            roundRectCorners(m_tutShade, {0.f, 0.f, W, H}, {kPanelRadius, kPanelRadius, kPanelRadius, kPanelRadius}, shade);
        } else {
            roundRectCorners(m_tutShade, {0.f, s.getMaxY(), W, H - s.getMaxY()},
                             {kPanelRadius, kPanelRadius, 0.f, 0.f}, shade);
            roundRectCorners(m_tutShade, {0.f, 0.f, W, s.getMinY()},
                             {0.f, 0.f, kPanelRadius, kPanelRadius}, shade);
            roundRectCorners(m_tutShade, {0.f, s.getMinY(), s.getMinX(), s.size.height}, {0.f, 0.f, 0.f, 0.f}, shade);
            roundRectCorners(m_tutShade, {s.getMaxX(), s.getMinY(), W - s.getMaxX(), s.size.height},
                             {0.f, 0.f, 0.f, 0.f}, shade);
            float pulse = .5f + .5f * std::sin(m_tutTime * 4.f);
            spatial::roundRect(m_tutShade, grow(s, 4.f), 12.f, {0.f, 0.f, 0.f, 0.f}, 1.f,
                               spatial::color(spatial::colorAccent(), .12f + .18f * pulse));
            spatial::roundRect(m_tutShade, grow(s, 1.5f), 10.f, {0.f, 0.f, 0.f, 0.f}, 1.5f,
                               spatial::color(spatial::colorAccent(), .95f));
        }
    }

    void update(float dt) override {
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
                m_hoverTarget = spatial::roundedRectContains(0.f, 0.f, W, H, kPanelRadius, local.x, local.y) ? 1.012f : 1.f;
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
                    } else if (aa::glass::stale()) aa::glass::beginSession(this); // scene, size or GL objects changed
                    else if (!aa::glass::ready()) aa::glass::request(this);
                }
            }
            m_springV += ((m_hoverTarget - m_spring) * 260.f - m_springV * 26.f) * step;
            m_spring = std::clamp(m_spring + m_springV * step, .90f, 1.06f);
            applyCardSpring();
        }
        stepPan(dt);
        if (m_tut >= 0) tutorialFrame(dt);
        stepSwitches(dt);
        m_clock += dt;
        if (!m_dirty && m_tab == 0 && m_clock >= .1f) {
            m_clock = 0.f;
            auto live = aa::liveView();
            if (live.active != m_seenActive || live.enabled != m_seenEnabled || aa::eventCount() != m_seenLog) m_dirty = true;
            else if (m_cpsLabel) m_cpsLabel->setString(cpsText(live).c_str());
        }
        // Do not replace controls under a finger: keep a slider drag, a panel drag or a held
        // menu button alive, and run the pending rebuild as soon as the touch ends.
        if (m_dirty && !m_sliderTouch && !m_dragging && !menuItemPressed()) {
            m_dirty = false;
            build();
        }
    }
};

} // namespace

void aa::togglePanel() {
    if (AltFlowGlassPopup::s_open) return AltFlowGlassPopup::s_open->close();
    if (auto pl = PlayLayer::get(); pl && !pl->m_isPaused) pl->pauseGame(false); // don't fly blind behind the panel
    if (auto panel = AltFlowGlassPopup::create()) panel->show();
}

bool aa::panelOpen() {
    return AltFlowGlassPopup::s_open != nullptr;
}
