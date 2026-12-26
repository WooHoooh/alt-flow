// Checks for the vector sidebar icons (src/side_icons.hpp): every icon draws ink, stays inside
// its box with an anti-aliased margin, is centred on the same grid, and keeps the shared stroke.
//
//     c++ -std=c++20 tests/side_icons_test.cpp -o side_icons_test && ./side_icons_test
//     prints: side_icons_test: ok

#include "../src/side_icons.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("side_icons_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

constexpr int kSize = 256;

std::vector<unsigned char> render(int icon) {
    std::vector<unsigned char> px(static_cast<size_t>(kSize) * kSize * 4);
    aa::icons::rasterize(icon, kSize, px.data());
    return px;
}

bool isPowerOfTwo(int n) { return n > 0 && (n & (n - 1)) == 0; }

void testSizes() {
    int s = aa::icons::textureSize(1.f);
    check(s >= 32 && isPowerOfTwo(s), "a small icon still gets a power-of-two texture");
    float need = aa::icons::kBox * 10.f;
    int big = aa::icons::textureSize(10.f);
    check(isPowerOfTwo(big) && big >= need, "the texture fits the asked pixel density");
    check(aa::icons::textureSize(100.f) == 512, "the texture size is capped at 512");
}

void testIcons() {
    for (int icon = 0; icon < aa::icons::kCount; ++icon) {
        auto px = render(icon);
        long ink = 0;
        int minX = kSize, maxX = -1, minY = kSize, maxY = -1;
        bool soft = false;
        for (int y = 0; y < kSize; ++y) {
            for (int x = 0; x < kSize; ++x) {
                unsigned a = px[(static_cast<size_t>(y) * kSize + x) * 4 + 3];
                if (a > 0) {
                    ink += a;
                    if (x < minX) minX = x;
                    if (x > maxX) maxX = x;
                    if (y < minY) minY = y;
                    if (y > maxY) maxY = y;
                }
                if (a > 0 && a < 255) soft = true;
            }
        }
        check(ink > 0, "every icon draws ink");
        check(minX > 0 && minY > 0 && maxX < kSize - 1 && maxY < kSize - 1, "the ink stays clear of the texture edge");
        check(soft, "the edges have partly covered pixels (anti-aliasing)");

        float gridPerPx = aa::icons::kBox / kSize;
        float cx = ((minX + maxX + 1) * .5f - kSize * .5f) * gridPerPx;
        float cy = ((minY + maxY + 1) * .5f - kSize * .5f) * gridPerPx;
        float halfW = (maxX - minX + 1) * .5f * gridPerPx;
        float halfH = (maxY - minY + 1) * .5f * gridPerPx;
        check(std::abs(cx) < .55f && std::abs(cy) < .55f, "the icon sits on the middle of the grid");
        check(halfW > 5.5f && halfW < 8.2f && halfH > 5.5f && halfH < 8.2f, "the icons share the same visual size");
        check(std::max(halfW, halfH) > 6.6f, "the biggest side uses most of the 16 x 16 grid");
    }
}

// The Live icon is a window outline whose left side is one straight stroke; measure it.
void testStrokeWidth() {
    auto px = render(0);
    float gridPerPx = aa::icons::kBox / kSize;
    int y = kSize / 2; // grid y = 0, between the prompt and the left side
    int first = -1, last = -1;
    for (int x = 0; x < kSize; ++x) {
        float gx = ((x + .5f) / kSize - .5f) * aa::icons::kBox;
        if (gx > -5.4f) break; // the window's left side only; the prompt sits inside
        unsigned a = px[(static_cast<size_t>(y) * kSize + x) * 4 + 3];
        if (a >= 128) {
            if (first < 0) first = x;
            last = x;
        }
    }
    check(first >= 0 && last > first, "the window outline is found");
    float width = (last - first + 1) * gridPerPx;
    check(width > 1.25f && width < 2.15f, "one stroke is about the shared 1.7 grid units wide");
    // The right side of the same window is one more stroke of the same width.
    int rFirst = -1, rLast = -1;
    for (int x = kSize - 1; x >= 0; --x) {
        float gx = ((x + .5f) / kSize - .5f) * aa::icons::kBox;
        if (gx < 5.4f) break;
        unsigned a = px[(static_cast<size_t>(y) * kSize + x) * 4 + 3];
        if (a >= 128) {
            if (rLast < 0) rLast = x;
            rFirst = x;
        }
    }
    float rWidth = (rLast - rFirst + 1) * gridPerPx;
    check(std::abs(width - rWidth) < .25f, "both sides of the window use the same stroke width");
}

// The sliders icon cuts a clean gap in the rail around each handle.
void testSliderGap() {
    float dRail = aa::icons::distance(2, -6.5f, 4.5f); // left rail of the top slider
    float dGap = aa::icons::distance(2, -1.8f, 4.5f);  // middle of the top handle
    float dHole = aa::icons::distance(2, -4.3f, 4.5f); // rail cut just left of the handle
    check(dRail < 0.f, "the slider rail is drawn");
    check(dGap < 0.f, "the slider handle is drawn");
    check(dHole > 0.f, "the rail is cut around the handle");
}

} // namespace

int main() {
    testSizes();
    testIcons();
    testStrokeWidth();
    testSliderGap();

    if (g_failed) {
        std::printf("side_icons_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("side_icons_test: ok\n");
    return 0;
}
