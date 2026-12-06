// Checks for the game-independent half of Alt Flow (src/assist.hpp).
//
//     c++ -std=c++20 tests/assist_test.cpp && ./a.out     # prints: assist_test: ok

#include "../src/assist.hpp"

#include <cmath>
#include <cstdio>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("assist_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

void checkNear(double got, double want, double tol, char const* what) {
    if (std::fabs(got - want) > tol) {
        std::printf("assist_test: FAILED - %s (got %.4f, wanted %.4f)\n", what, got, want);
        ++g_failed;
    }
}

void testDetector() {
    aa::Detector d;
    d.press(0.0);
    d.press(0.1);
    check(!d.spamming(8, 3), "two presses are not enough to trigger");
    d.press(0.2);
    check(d.spamming(8, 3), "three fast presses trigger the takeover");
    checkNear(d.rate(3), 10.0, 0.01, "rate of three presses 0.1s apart is 10/s");
    check(d.alive(0.25, 8), "still spamming right after the last press");
    check(!d.alive(1.0, 8), "not spamming a second later");
    d.release(0.25);
    check(d.alive(0.25, 8), "a release keeps it alive for a moment");
    check(!d.alive(0.6, 8), "the release ages out");
    d.reset();
    check(d.count == 0, "reset clears the presses");
}

void testRhythm() {
    // 20 clicks per second on the 240 tps grid, half of each period held down
    aa::Rhythm r;
    r.start(0);
    double period = 240.0 / 20.0;
    int presses = 0, releases = 0, held = 0;
    bool down = false;
    for (unsigned tick = 0; tick < 240; ++tick) {
        int action = r.step(tick, period, .5);
        if (action > 0) ++presses, down = true;
        if (action < 0) ++releases, down = false;
        if (down) ++held;
    }
    check(presses >= 19 && presses <= 21, "20 presses per second");
    check(releases == presses, "every press is released again");
    checkNear(double(held) / 240.0, .5, .03, "half of the time the button is down");
}

void testRhythmDither() {
    // a short period must still average the right hold fraction, thanks to the carry
    aa::Rhythm r;
    r.start(0);
    double period = 240.0 / 60.0; // 60 cps: four ticks a click
    int held = 0;
    bool down = false;
    for (unsigned tick = 0; tick < 240; ++tick) {
        int action = r.step(tick, period, .75, true);
        if (action > 0) down = true;
        if (action < 0) down = false;
        if (down) ++held;
    }
    checkNear(double(held) / 240.0, .75, .05, "a 75% hold averages out over a second");
}

void testLeveler() {
    aa::Leveler l;
    l.start(100.0);
    check(l.stepHold(100.0, 1.0, 10.0, 2) == 0, "level flight does not click");
    check(l.stepHold(90.0, 1.0, 10.0, 2) == 1, "falling below the height presses the button");
    check(l.stepHold(95.0, 1.0, 10.0, 2) == 0, "still below the height, so no new press");
    check(l.stepHold(105.0, 1.0, 10.0, 2) == -1, "above the height releases the button");
    // gravity flipped: below the height on screen now means going the wrong way
    aa::Leveler f;
    f.start(100.0);
    check(f.stepHold(110.0, -1.0, 10.0, 2) == 1, "with flipped gravity the other way is up");
}

void testTilt() {
    aa::Tilt t;
    t.start(0.0, 0.0);
    t.observe(10.0, 5.0); // moves 1 up for 1 across, so k is around 1
    double rising = t.holdFraction(.5, 1.0);
    double falling = t.holdFraction(-.5, 1.0);
    check(rising > .7, "a climbing wave holds the button longer");
    check(falling < .3, "a falling wave holds it shorter");
    checkNear(rising + falling, 1.0, .01, "up and down are mirror images");
    check(t.holdFraction(0.0, 1.0) > .49 && t.holdFraction(0.0, 1.0) < .51, "a level wave is half and half");
}

void testDetectorPattern() {
    // ten clicks a second, each held for half the time: even spam
    aa::Detector even;
    for (int i = 0; i < 8; ++i) {
        double t = i * .1;
        even.press(t);
        even.release(t + .05);
    }
    checkNear(even.holdFraction(), .5, .02, "even spam holds the button half the time");

    // holding longer than you wait: the wave goes up
    aa::Detector up;
    for (int i = 0; i < 8; ++i) {
        double t = i * .1;
        up.press(t);
        up.release(t + .07);
    }
    check(up.holdFraction() > .65, "holding longer than you wait sends the wave up");

    // letting go longer than you press: the wave goes down
    aa::Detector down;
    for (int i = 0; i < 8; ++i) {
        double t = i * .1;
        down.press(t);
        down.release(t + .03);
    }
    check(down.holdFraction() < .35, "letting go longer sends the wave down");

    // holding the button down: the assist hands back control
    aa::Detector hold;
    hold.press(1.0);
    checkNear(hold.holdingFor(1.2), .2, .001, "the detector knows you are holding the button");
    hold.release(1.25);
    checkNear(hold.holdingFor(1.3), 0.0, .001, "and knows when you let go again");
}

void testPatternStep() {
    aa::Rhythm r;
    r.start(0);
    double period = 240.0 / 20.0;
    int held = 0;
    bool down = false;
    for (unsigned tick = 0; tick < 240; ++tick) {
        int action = aa::patternStep(r, down, tick, period, .7);
        if (action > 0) down = true;
        if (action < 0) down = false;
        if (down) ++held;
    }
    checkNear(double(held) / 240.0, .7, .04, "the wave copies the hold of your own spam");
}

void testLevelerCeiling() {
    aa::Leveler l;
    l.start(100.0);
    // a height of its own: the wave may not go above 150, so the button stays down until it is there
    check(l.stepHoldTo(100.0, 1.0, 150.0, 10.0, 2) == 1, "below the ceiling the button is held down");
    checkNear(l.target, 100.0, .001, "the leveler keeps its own height");
    for (int i = 0; i < 3; ++i) l.stepHoldTo(101.0, 1.0, 150.0, 10.0, 2);
    check(l.stepHoldTo(151.0, 1.0, 150.0, 10.0, 2) == -1, "above the ceiling the button comes up again");
}

void testTiltStep() {
    aa::Tilt t;
    aa::Rhythm r;
    t.start(0.0, 0.0);
    r.start(0);
    double slope = .5;
    double period = 240.0 / 15.0;
    int held = 0;
    bool down = false;
    for (unsigned tick = 0; tick < 240; ++tick) {
        int action = aa::tiltStep(t, r, down, tick, tick * 2.0, 0.0, 1.0, period, slope);
        if (action > 0) down = true;
        if (action < 0) down = false;
        if (down) ++held;
    }
    check(held > 120, "a climbing wave holds the button more than half the time");
}

} // namespace

int main() {
    testDetector();
    testRhythm();
    testRhythmDither();
    testLeveler();
    testLevelerCeiling();
    testTilt();
    testDetectorPattern();
    testPatternStep();
    testTiltStep();

    if (g_failed) {
        std::printf("assist_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("assist_test: ok\n");
    return 0;
}
