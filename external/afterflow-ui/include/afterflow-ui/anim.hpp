// Afterflow UI - the motion of Afterflow: springs and small bounces. MIT license, see LICENSE.
#pragma once

#include "style.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>

namespace afui {

inline constexpr char const* ANIMATIONS_KEY = "afui-animations";

// people can turn motion off on the settings page
inline bool hasAnimations() { return geode::Mod::get()->getSavedValue<bool>(ANIMATIONS_KEY, true); }

// a value on a spring: it runs a little past its target, swings back and settles
struct Spring {
    float value = 0.f;
    float velocity = 0.f;

    // false once it rests. the limit is how far past the target it may swing
    bool step(float target, float stiffness, float damping, float dt, float limit, float rest) {
        if (value == target && velocity == 0.f) {
            return false;
        }
        if (!hasAnimations()) {
            value = target;
            velocity = 0.f;
            return true;
        }
        dt = std::min(dt, 0.05f);
        limit *= style().bounce;
        damping *= style().bounce < 1.f ? 1.6f - 0.6f * style().bounce : 1.f / std::sqrt(style().bounce);
        int const steps = std::max(1, static_cast<int>(std::ceil(dt * 240.f)));
        float const slice = dt / static_cast<float>(steps);
        for (int index = 0; index < steps; ++index) {
            velocity += ((target - value) * stiffness - velocity * damping) * slice;
            value += velocity * slice;
            if ((value - target) * velocity > 0.f && std::abs(value - target) > limit) {
                velocity = 0.f;
            }
        }
        if (std::abs(target - value) < rest && std::abs(velocity) < rest * 12.f) {
            value = target;
            velocity = 0.f;
        }
        return true;
    }
};

// one small, soft bounce back to the normal size
inline cocos2d::CCActionInterval* bounceAction() {
    using namespace cocos2d;
    return CCSequence::createWithTwoActions(
        CCEaseOut::create(CCScaleTo::create(0.09f, 1.f + 0.03f * style().bounce), 2.f), CCEaseInOut::create(CCScaleTo::create(0.12f, 1.f), 2.f)
    );
}

}  // namespace afui
