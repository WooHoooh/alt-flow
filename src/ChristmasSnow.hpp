#pragma once

// GPU snow for the Christmas panel theme.
//
// A ChristmasSnow node owns one SnowSystem (src/SnowParticle.hpp: fixed pool, delta-time
// movement, wind, pointer push, recycling) and draws every active flake in one batched GL
// draw: a preallocated vertex array, one GLSL ES 1.00 program and one glDrawArrays call.
// There is no texture: each flake type (tiny dot, soft flake, large foreground flake, six-arm
// crystal, glowing halo) is drawn from the quad's corner coordinates in the fragment shader.
// The shader also clips to the rounded card and fades the flakes out over the last points, so
// snow never shows outside the panel or over the game.
//
// The program compiles lazily on a main-thread update, uses the same CCGLProgram path as the
// glass shaders, detects a lost GL context and falls back to a small CCDrawNode of flat dots
// if the shader cannot be built. All buffers live in the node; nothing allocates in draw().

#include "SnowParticle.hpp"

#include <Geode/cocos/base_nodes/CCNode.h>
#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/include/ccTypes.h>

#include <vector>

namespace aa {

class ChristmasSnow : public cocos2d::CCNode {
public:
    static ChristmasSnow* create(cocos2d::CCSize area, float cornerRadius);
    bool init(cocos2d::CCSize area, float cornerRadius);

    void apply(snow::SnowSettings const& settings);
    void step(float dt);
    void setPointer(cocos2d::CCPoint local, bool active);
    int count() const { return m_sim.count(); }

    void draw() override;

private:
    void updateFallback();

    cocos2d::CCSize m_area{396.f, 304.f};
    float m_cornerRadius = 22.f;
    snow::SnowSystem m_sim;
    std::vector<float> m_vertices; // kMaxParticles * 6 vertices * 9 floats, sized once in init
    int m_vertexCount = 0;
    bool m_verticesDirty = true; // rebuild the vertex stream after apply() or a state change
    float m_builtTime = -1.f;    // simulation time the cached vertex stream was built for
    int m_builtCount = -1;       // pool size the cached vertex stream was built for
    cocos2d::CCDrawNode* m_fallback = nullptr; // shown only when the shader is unavailable
};

} // namespace aa
