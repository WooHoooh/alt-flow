// Checks for the game-independent half of Alt Flow (src/assist.hpp).
//
//     c++ -std=c++20 tests/assist_test.cpp && ./a.out     # prints: assist_test: ok

#include "../src/assist.hpp"

#include <cmath>
#include <cstdio>

namespace {

constexpr double kPi = 3.14159265358979323846;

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

// How much of each click the tilt asks for. A normal wave rises k = 1 per unit of run.
void testTiltHold() {
    aa::Tilt t;
    double climb = std::tan(30.0 * kPi / 180.0);
    double shallow = std::tan(5.0 * kPi / 180.0);
    checkNear(t.holdFraction(0.0, 1.0), .5, .001, "a level wave holds the button half the time");
    check(t.holdFraction(climb, 1.0) > .6, "a climb holds the button for most of each click");
    check(t.holdFraction(-climb, 1.0) < .4, "a fall lets go for most of each click");
    check(t.holdFraction(climb, 1.0) > t.holdFraction(shallow, 1.0), "a steeper climb holds the button longer");
    check(t.holdFraction(climb, -1.0) < .4, "upside down, climbing means letting go for most of each click");
    check(t.holdFraction(100.0, 1.0) <= .88, "a very steep tilt is clamped, so every click still clicks");
}

// A wave flying the tilt, tick by tick: the wave is a simple integrator of the same kind GD uses,
// so a test can see the trail the tilt's clicks actually leave.
void testTiltStep() {
    auto fly = [](double angle, int tiltSign, double up, int ticks) {
        aa::Tilt tilt;
        aa::Rhythm rhythm;
        tilt.start(0.0, 0.0);
        rhythm.start(0);
        double slope = tiltSign * std::tan(angle * kPi / 180.0);
        double x = 0.0, y = 0.0;
        bool down = false;
        for (unsigned tick = 0; tick < static_cast<unsigned>(ticks); ++tick) {
            int action = aa::tiltStep(tilt, rhythm, down, tick, x, y, up, 16.0, slope);
            if (action > 0) down = true;
            if (action < 0) down = false;
            x += 2.0;
            y += (down ? 1.0 : -1.0) * 2.0 * up;
        }
        return y;
    };

    check(fly(30.0, 1, 1.0, 2400) > 40.0, "a climbing wave really does climb: the trail is not a guess");
    check(fly(30.0, -1, 1.0, 2400) < -40.0, "a falling path takes the wave down");
    checkNear(fly(30.0, 0, 1.0, 2400), 0.0, 8.0, "a level path does not walk the wave away");
    check(fly(30.0, 1, -1.0, 2400) > 40.0, "upside down, climbing still lifts the wave on screen");
}

// Controllable wave: the tilt of the spam follows how you click.
void testControl() {
    auto steer = [](double holdShare) {
        aa::Control c;
        for (int i = 0; i < 8; ++i) {
            double t = i * .1;
            c.press(t);
            c.release(t + .1 * holdShare);
        }
        return c.state;
    };
    check(steer(.7) == 1, "holding most of each click steers the wave up");
    check(steer(.3) == -1, "letting go most of each click steers it down");
    check(steer(.5) == 0, "an even hold keeps it level");
}

} // namespace

int main() {
    testDetector();
    testRhythm();
    testRhythmDither();
    testLeveler();
    testTiltHold();
    testTiltStep();
    testControl();

    if (g_failed) {
        std::printf("assist_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("assist_test: ok\n");
    return 0;
}
