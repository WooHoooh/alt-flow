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

// The Live icon is a prompt chevron and a cursor line with no window box; measure the line.
void testLivePrompt() {
    auto px = render(0);
    float gridPerPx = aa::icons::kBox / kSize;
    int col = static_cast<int>(((3.7f / aa::icons::kBox) + .5f) * kSize); // grid x = 3.7, on the line only
    int first = -1, last = -1;
    for (int y = 0; y < kSize; ++y) {
        float gy = (.5f - (y + .5f) / kSize) * aa::icons::kBox;
        if (gy > -2.4f) continue; // skip the chevron above
        unsigned a = px[(static_cast<size_t>(y) * kSize + col) * 4 + 3];
        if (a >= 128) {
            if (first < 0) first = y;
            last = y;
        }
    }
    check(first >= 0 && last > first, "the cursor line is found");
    float width = (last - first + 1) * gridPerPx;
    check(width > 1.25f && width < 2.15f, "one stroke is about the shared 1.7 grid units wide");
    // No window box: the old top, bottom and right edges are empty, while the prompt is drawn.
    check(aa::icons::distance(0, 0.f, 5.9f) > 0.f, "the terminal box top is gone");
    check(aa::icons::distance(0, 7.0f, 0.f) > 0.f, "the terminal box right side is gone");
    check(aa::icons::distance(0, -3.0f, -6.2f) > 0.f, "the terminal box bottom is gone");
    check(aa::icons::distance(0, -5.1f, 3.5f) < 0.f, "the prompt chevron is drawn");
    check(aa::icons::distance(0, 3.5f, -5.2f) < 0.f, "the cursor line is drawn");
}

// The Stats icon is a baseline with three rising bars, with open space above the short bar.
void testStatsBars() {
    check(aa::icons::distance(5, 0.f, -5.2f) < 0.f, "the Stats baseline is drawn");
    check(aa::icons::distance(5, -4.1f, -2.3f) < 0.f, "the short Stats bar is drawn");
    check(aa::icons::distance(5, 0.f, -0.7f) < 0.f, "the middle Stats bar is drawn");
    check(aa::icons::distance(5, 4.1f, 0.45f) < 0.f, "the tall Stats bar is drawn");
    check(aa::icons::distance(5, -4.1f, 4.0f) > 0.f, "there is open space above the short Stats bar");
    check(aa::icons::distance(5, 6.2f, 5.0f) > 0.f, "the Stats icon is not a boxed frame");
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
    testLivePrompt();
    testStatsBars();
    testSliderGap();

    if (g_failed) {
        std::printf("side_icons_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("side_icons_test: ok\n");
    return 0;
}
