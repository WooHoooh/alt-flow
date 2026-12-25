#pragma once

// Christmas Wonderland palette and decoration layer for the AltFlow panel.
//
// The palette is shared by the panel colours and the decoration layer, so the emerald card,
// the gold accents and the lights on top always agree. The decorations live in the card's own
// coordinates (0..396 x 0..304, origin bottom-left) on two draw nodes:
//   - m_static: fixed geometry built once per switch change (garland, bulbs, crown star,
//     ornaments, ribbon, holly, snow rim and the soft winter lighting),
//   - m_glow: only the pulsing bulb halos, the crown halo and a few glints, redrawn each frame
//     while animation is on.
// Nothing here touches gameplay or the geometry behind the card, and every decoration sits
// under the panel's labels and controls.

#include <Geode/cocos/base_nodes/CCNode.h>
#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/include/ccTypes.h>

namespace aa::xmas {

// RGB values (0xRRGGBB) shared by the panel palette and the decoration layer.
inline constexpr int kBg = 0x0B1C17;       // deep emerald night
inline constexpr int kCard = 0x11291F;     // frosted emerald panel
inline constexpr int kInset = 0x1A3A2D;    // controls sitting on a row
inline constexpr int kGold = 0xD9B66C;     // champagne gold
inline constexpr int kGoldSoft = 0xEED6A3; // gold for text and icons on dark
inline constexpr int kSnow = 0xF7F4EA;     // snow white text
inline constexpr int kSub = 0xC6D6CA;      // secondary text
inline constexpr int kMute = 0x93AA9C;     // muted text
inline constexpr int kIce = 0xBFE3EE;      // icy blue accent
inline constexpr int kGood = 0x7BDDA5;     // the assist has the button
inline constexpr int kInk = 0x243C30;      // soft dark emerald ink on gold fills (less black than before)
inline constexpr int kRed = 0xB63C33;      // rich Christmas red, used sparingly

} // namespace aa::xmas

namespace aa {

class ChristmasDecor : public cocos2d::CCNode {
public:
    static ChristmasDecor* create(cocos2d::CCSize area);
    bool init(cocos2d::CCSize area);

    // Update the two switches and the animation flag. The fixed layer is rebuilt only when a
    // switch changes; the glow layer is drawn at once so the change shows on the same frame.
    void apply(bool lights, bool decor, bool animate);
    void step(float dt);

private:
    struct Bulb {
        float x = 0.f, y = 0.f, phase = 0.f;
        cocos2d::ccColor3B color{255, 255, 255};
    };
    struct Glint {
        float x = 0.f, y = 0.f, phase = 0.f, speed = 1.f, size = 2.f;
        bool gold = true;
    };
    static constexpr int kMaxBulbs = 16;
    static constexpr int kMaxGlints = 12;

    void rebuildStatic();
    void drawGlow();

    cocos2d::CCSize m_area{396.f, 304.f};
    cocos2d::CCDrawNode* m_static = nullptr;
    cocos2d::CCDrawNode* m_glow = nullptr;
    bool m_lights = true;
    bool m_decor = true;
    bool m_animate = true;
    float m_time = 0.f;
    int m_bulbs = 0;
    Bulb m_bulb[kMaxBulbs];
    int m_glints = 0;
    Glint m_glint[kMaxGlints];
    float m_starX = 0.f;
    float m_starY = 0.f;
};

} // namespace aa
