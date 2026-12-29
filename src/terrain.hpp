#pragma once

// What the pilot has to know about the level: everything near the player that kills on touch.

#include "pilot.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace aa {

class Terrain {
public:
    // Remember the objects that can be hit, sorted by where they start. Once per level.
    void load(cocos2d::CCArray* objects) {
        clear();
        for (auto* object : geode::cocos::CCArrayExt<GameObject*>(objects)) {
            if (!object || !kills(object)) continue;
            float const width = object->getObjectRect().size.width;
            m_widest = std::max(m_widest, width);
            m_objects.push_back({object->getPositionX(), object});
        }
        std::sort(m_objects.begin(), m_objects.end(), [](Entry const& a, Entry const& b) { return a.x < b.x; });
    }

    void clear() {
        m_objects.clear();
        m_widest = 0.f;
    }

    // The walls between two places, where they are right now. With `mirrored` everything is flipped
    // left to right, for a player that runs to the left.
    std::vector<pilot::Wall> const& around(float from, float to, float y, bool mirrored) {
        constexpr float drift = 90.f;    // how far a moving object may be from its first place
        constexpr float reach = 700.f;   // nothing further up or down can matter in one plan
        m_walls.clear();
        float const slack = m_widest * .5f + drift;
        auto it = std::lower_bound(m_objects.begin(), m_objects.end(), from - slack, [](Entry const& a, float x) { return a.x < x; });
        for (; it != m_objects.end() && it->x <= to + slack; ++it) {
            auto* object = it->object;
            if (object->m_isGroupDisabled || object->m_isNoTouch || object->m_isPassable) continue;
            auto const rect = object->getObjectRect();
            pilot::Wall wall{rect.getMinX(), rect.getMinY(), rect.getMaxX(), rect.getMaxY()};
            if (wall.r < from || wall.l > to || wall.t < y - reach || wall.b > y + reach) continue;
            if (object->m_objectType == GameObjectType::Slope) {
                int const side = object->m_slopeDirection;
                wall.shape = pilot::Wall::Shape::Slope;
                wall.rising = object->m_slopeUphill;
                wall.ceiling = side == 1 || side == 3 || side == 5 || side == 6;
            }
            else if (object->m_objectRadius > 0.f) { // saws
                float const r = object->m_objectRadius * std::max(std::abs(object->getScaleX()), std::abs(object->getScaleY()));
                float const cx = rect.getMidX(), cy = rect.getMidY();
                wall = {cx - r, cy - r, cx + r, cy + r, pilot::Wall::Shape::Circle};
            }
            if (mirrored) {
                std::swap(wall.l, wall.r);
                wall.l = -wall.l;
                wall.r = -wall.r;
                wall.rising = !wall.rising;
            }
            m_walls.push_back(wall);
        }
        return m_walls;
    }

private:
    struct Entry {
        float x;
        GameObject* object;
    };
    std::vector<Entry> m_objects;
    std::vector<pilot::Wall> m_walls;
    float m_widest = 0.f;

    static bool kills(GameObject* object) {
        switch (object->m_objectType) {
            case GameObjectType::Solid:
            case GameObjectType::Hazard:
            case GameObjectType::AnimatedHazard:
            case GameObjectType::Slope:
            case GameObjectType::Breakable: return true;
            default: return false;
        }
    }
};

} // namespace aa
