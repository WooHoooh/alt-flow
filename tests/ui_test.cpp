// Checks for the pure Spatial UI helpers (src/ui_logic.hpp).
//
//     g++ -std=c++20 tests/ui_test.cpp -o ui_test && ./ui_test     # prints: ui_test: ok

#include "../src/ui_logic.hpp"

#include <cmath>
#include <cstdio>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("ui_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

void checkNear(float got, float want, float tol, char const* what) {
    if (std::fabs(got - want) > tol) {
        std::printf("ui_test: FAILED - %s (got %.5f, wanted %.5f)\n", what, got, want);
        ++g_failed;
    }
}

void testPalette() {
    check(aa::spatial::kColorBg == 0x0B1120, "the deep background is #0B1120");
    check(aa::spatial::kColorCard == 0x1E293B, "the inner card colour is #1E293B");
    check(aa::spatial::kColorAccent == 0x2DD4BF, "the accent is teal #2DD4BF");
    check(aa::spatial::kColorText == 0xF8FAFC, "the primary text is #F8FAFC");
    check(aa::spatial::kColorMuted == 0x94A3B8, "the muted text is #94A3B8");
}

void testSdf() {
    // 100 x 60 rectangle with 20px corners, centred on the origin.
    checkNear(aa::spatial::roundedRectSdf(0.f, 0.f, 50.f, 30.f, 20.f), -30.f, 0.001f, "the centre is 30 deep (half the shorter side)");
    checkNear(aa::spatial::roundedRectSdf(0.f, 30.f, 50.f, 30.f, 20.f), 0.f, 0.001f, "the top edge is the zero line");
    checkNear(aa::spatial::roundedRectSdf(50.f, 0.f, 50.f, 30.f, 20.f), 0.f, 0.001f, "the right edge is the zero line");
    checkNear(aa::spatial::roundedRectSdf(0.f, 35.f, 50.f, 30.f, 20.f), 5.f, 0.001f, "5 above the edge is 5 outside");
    checkNear(aa::spatial::roundedRectSdf(50.f, 30.f, 50.f, 30.f, 20.f), 8.28427f, 0.01f,
              "the sharp box corner is 8.28 outside the rounded corner");
    checkNear(aa::spatial::roundedRectSdf(30.f, 10.f, 50.f, 30.f, 20.f), -20.f, 0.001f,
              "the centre of the corner circle is 20 inside");
    checkNear(aa::spatial::roundedRectSdf(30.f + 14.142136f, 10.f + 14.142136f, 50.f, 30.f, 20.f), 0.f, 0.01f,
              "the corner arc is the zero line");
    checkNear(aa::spatial::roundedRectSdf(30.f + 7.071068f, 10.f + 7.071068f, 50.f, 30.f, 20.f), -10.f, 0.01f,
              "a point 10 inside the corner arc is 10 inside");
    // The radius cannot be larger than half the shorter side: a 60px high box clamps 100 to 30.
    checkNear(aa::spatial::roundedRectSdf(0.f, 0.f, 50.f, 30.f, 100.f),
              aa::spatial::roundedRectSdf(0.f, 0.f, 50.f, 30.f, 30.f), 0.001f,
              "an oversized corner radius is clamped to half the shorter side");
    checkNear(aa::spatial::roundedRectSdf(0.f, 0.f, 0.f, 0.f, 10.f), 0.f, 0.001f, "a zero-size shape has zero distance");
}

void testContains() {
    // {x=10, y=20, w=100, h=60}, radius 20. Centre (60, 50).
    check(aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 60.f, 50.f), "the centre is inside");
    check(aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 10.f, 50.f), "the left edge is inside");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 110.f, 80.f), "the top-right sharp corner is outside");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 12.f, 22.f), "the bottom-left sharp corner is outside");
    check(aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 30.f, 20.f), "the bottom edge past the corner is inside");
    check(aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 60.f, 80.f), "the top edge is inside");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 60.f, 80.5f), "just above the top edge is outside");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 20.f, 9.5f, 50.f), "just left of the left edge is outside");
    check(aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 1000.f, 60.f, 50.f), "a pill with an oversized radius keeps its centre");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 100.f, 60.f, 1000.f, 10.f, 20.f), "a pill with an oversized radius drops its box corner");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 0.f, 60.f, 10.f, 10.f, 50.f), "a zero-width box contains nothing");
    check(!aa::spatial::roundedRectContains(10.f, 20.f, 100.f, -5.f, 10.f, 60.f, 20.f), "a negative-height box contains nothing");
}

void testSliderFraction() {
    checkNear(aa::spatial::sliderFraction(8, 3, 30), 5.f / 27.f, 0.0001f, "8 fits between 3 and 30");
    checkNear(aa::spatial::sliderFraction(3, 3, 30), 0.f, 0.0001f, "the minimum is fraction 0");
    checkNear(aa::spatial::sliderFraction(30, 3, 30), 1.f, 0.0001f, "the maximum is fraction 1");
    checkNear(aa::spatial::sliderFraction(99, 3, 30), 1.f, 0.0001f, "a value above the maximum clamps to 1");
    checkNear(aa::spatial::sliderFraction(-5, 3, 30), 0.f, 0.0001f, "a value below the minimum clamps to 0");
    checkNear(aa::spatial::sliderFraction(5, 5, 5), 0.f, 0.0001f, "an empty range is fraction 0");
}

void testSliderValueAt() {
    // 10..90 in steps of 5, 100px track from 20 to 120.
    check(aa::spatial::sliderValueAt(20.f, 20.f, 120.f, 10, 90, 5) == 10, "the left end reads the minimum");
    check(aa::spatial::sliderValueAt(120.f, 20.f, 120.f, 10, 90, 5) == 90, "the right end reads the maximum");
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 10, 90, 5) == 50, "the middle reads the middle value");
    check(aa::spatial::sliderValueAt(75.f, 20.f, 120.f, 10, 90, 5) == 55, "55% of the way reads 55");
    check(aa::spatial::sliderValueAt(-500.f, 20.f, 120.f, 10, 90, 5) == 10, "far left clamps to the minimum");
    check(aa::spatial::sliderValueAt(9999.f, 20.f, 120.f, 10, 90, 5) == 90, "far right clamps to the maximum");

    // Reverse dragging from right to left: the same x still gives the same value.
    check(aa::spatial::sliderValueAt(20.f, 120.f, 20.f, 10, 90, 5) == 10, "a reversed track still starts at the minimum on the left");
    check(aa::spatial::sliderValueAt(120.f, 120.f, 20.f, 10, 90, 5) == 90, "a reversed track still ends at the maximum on the right");
    check(aa::spatial::sliderValueAt(70.f, 120.f, 20.f, 10, 90, 5) == 50, "the reversed track maps its middle to the middle");

    // Trigger CPS: 3..30 step 1.
    check(aa::spatial::sliderValueAt(20.f, 20.f, 120.f, 3, 30, 1) == 3, "Trigger CPS starts at 3");
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 3, 30, 1) == 17, "the middle of 3..30 is 17");
    check(aa::spatial::sliderValueAt(120.f, 20.f, 120.f, 3, 30, 1) == 30, "Trigger CPS ends at 30");

    // Nearest step wins, never a value between steps.
    check(aa::spatial::sliderValueAt(23.f, 20.f, 120.f, 10, 90, 5) == 10, "just right of the minimum stays at 10");
    check(aa::spatial::sliderValueAt(27.f, 20.f, 120.f, 10, 90, 5) == 15, "past half a step rounds to the next step");
    check(aa::spatial::sliderValueAt(45.f, 20.f, 120.f, 5, 35, 5) == 15, "5..35 step 5 maps a quarter to 15");

    // A range whose end is not a multiple of the step stops at the last valid step.
    check(aa::spatial::sliderValueAt(120.f, 20.f, 120.f, 0, 34, 10) == 30, "a range ending off-step stops at the last step");
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 0, 34, 10) == 20, "mid range rounds to 20 when the series is 0, 10, 20, 30");

    // Edge cases are safe.
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 12, 12, 5) == 12, "an empty range returns the minimum");
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 9, 5, 1) == 9, "a reversed range returns its first bound");
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 10, 90, 0) == 50, "step 0 behaves as step 1");
    check(aa::spatial::sliderValueAt(70.f, 20.f, 120.f, 10, 90, -4) == 50, "a negative step behaves as step 1");
    check(aa::spatial::sliderValueAt(50.f, 50.f, 50.f, 10, 90, 5) == 10, "a zero-length track clamps to the minimum");
    check(aa::spatial::sliderValueAt(80.f, 50.f, 50.f, 10, 90, 5) == 10, "a zero-length track ignores the pointer");
}

void testSliderThumbX() {
    checkNear(aa::spatial::sliderThumbX(26.f, 114.f, 0.f), 26.f, 0.001f, "the thumb starts at the left centre");
    checkNear(aa::spatial::sliderThumbX(26.f, 114.f, 1.f), 114.f, 0.001f, "the thumb ends at the right centre");
    checkNear(aa::spatial::sliderThumbX(26.f, 114.f, 0.5f), 70.f, 0.001f, "the thumb is centred at half travel");
    checkNear(aa::spatial::sliderThumbX(26.f, 114.f, 2.f), 114.f, 0.001f, "thumb travel clamps above 1");
    checkNear(aa::spatial::sliderThumbX(26.f, 114.f, -1.f), 26.f, 0.001f, "thumb travel clamps below 0");
    checkNear(aa::spatial::sliderThumbX(114.f, 26.f, 0.25f), 92.f, 0.001f, "thumb travel supports reversed centres");
}

void testEasing() {
    checkNear(aa::spatial::easeOutCubic(0.f), 0.f, 0.0001f, "easeOutCubic starts at 0");
    checkNear(aa::spatial::easeOutCubic(1.f), 1.f, 0.0001f, "easeOutCubic ends at 1");
    checkNear(aa::spatial::easeOutCubic(0.5f), 0.875f, 0.0001f, "easeOutCubic is fast at the start");
    checkNear(aa::spatial::easeOutCubic(-1.f), 0.f, 0.0001f, "easeOutCubic clamps below 0");
    checkNear(aa::spatial::easeOutCubic(3.f), 1.f, 0.0001f, "easeOutCubic clamps above 1");
    float previous = 0.f;
    bool rising = true;
    for (int i = 1; i <= 20; ++i) {
        float v = aa::spatial::easeOutCubic(i / 20.f);
        if (v < previous) rising = false;
        previous = v;
    }
    check(rising, "easeOutCubic never moves back");

    checkNear(aa::spatial::easeOutBack(0.f), 0.f, 0.0001f, "easeOutBack starts at 0");
    checkNear(aa::spatial::easeOutBack(1.f), 1.f, 0.0001f, "easeOutBack ends at 1");
    check(aa::spatial::easeOutBack(0.7f) > 1.f, "easeOutBack overshoots softly before settling");
    check(aa::spatial::easeOutBack(0.5f) > 0.5f && aa::spatial::easeOutBack(0.5f) < 1.3f, "easeOutBack stays gentle in the middle");
    checkNear(aa::spatial::easeOutBack(-0.2f), 0.f, 0.0001f, "easeOutBack clamps below 0");
    checkNear(aa::spatial::easeOutBack(1.3f), 1.f, 0.0001f, "easeOutBack clamps above 1");
}

} // namespace

int main() {
    testPalette();
    testSdf();
    testContains();
    testSliderFraction();
    testSliderValueAt();
    testSliderThumbX();
    testEasing();

    if (g_failed) {
        std::printf("ui_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("ui_test: ok\n");
    return 0;
}
