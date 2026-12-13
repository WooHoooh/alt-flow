#pragma once

// The GPU half of the Liquid Glass panel. It makes one capture of the paused game, blurs it on
// the GPU, and draws the card through a superellipse signed-distance shader. If the shader does
// not compile or the capture fails, ready() is false and the panel draws its flat fallback.

#include <Geode/cocos/base_nodes/CCNode.h>

namespace cocos2d {
class CCRenderTexture;
class CCTexture2D;
class CCGLProgram;
}

namespace aa {

class GlassCard : public cocos2d::CCNode {
public:
    // Hides `hideForCapture` (the whole panel) while the scene is grabbed, so the panel never
    // captures itself. The capture, the blur passes and the finished texture stay in GPU memory.
    static GlassCard* create(cocos2d::CCNode* hideForCapture, float cardWidth, float cardHeight, float cornerRadius);

    bool ready() const { return m_ready; }
    void draw() override;
    ~GlassCard() override;

protected:
    bool init(cocos2d::CCNode* hideForCapture, float cardWidth, float cardHeight, float cornerRadius);

private:
    bool compileShaders();
    bool prepare(cocos2d::CCNode* hideForCapture);
    bool blurPass(cocos2d::CCRenderTexture* dst, cocos2d::CCRenderTexture* src, float dirX, float dirY);
    void releaseAll();

    cocos2d::CCRenderTexture* m_backdrop = nullptr; // the one blurred capture that is kept
    cocos2d::CCTexture2D* m_texture = nullptr;      // borrowed from m_backdrop
    cocos2d::CCGLProgram* m_blurProgram = nullptr;
    cocos2d::CCGLProgram* m_glassProgram = nullptr;

    cocos2d::CCSize m_screen{0.f, 0.f};
    float m_cardW = 0.f, m_cardH = 0.f, m_radius = 0.f;
    bool m_ready = false;

    int m_uScreen = -1, m_uQuad = -1, m_uCard = -1, m_uRadius = -1;
    int m_uUvMin = -1, m_uUvSize = -1;
    int m_uBlurStep = -1;
};

} // namespace aa
