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

// A wave flying the rig, tick by tick: the wave itself is a simple integrator of the same kind GD uses,
// so a test can see the trail the rig's clicks actually leave.
struct FakeWave {
    double y = 0.0, x = 0.0;
    double k = 1.0;      // rise per unit of run while the button is down (and the fall while it is up)
    double flow = 1.0;   // run per tick
    bool down = false;
    void tick(bool press) {
        down = press;
        x += flow;
        y += (down ? k : -k) * flow;
    }
};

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

void testLevelerCeiling() {
    aa::Leveler l;
    l.start(100.0);
    // a height of its own: the wave may not go above 150, so the button stays down until it is there
    check(l.stepHoldTo(100.0, 1.0, 150.0, 10.0, 2) == 1, "below the ceiling the button is held down");
    checkNear(l.target, 100.0, .001, "the leveler keeps its own height");
    for (int i = 0; i < 3; ++i) l.stepHoldTo(101.0, 1.0, 150.0, 10.0, 2);
    check(l.stepHoldTo(151.0, 1.0, 150.0, 10.0, 2) == -1, "above the ceiling the button comes up again");
}
void testWaveRig() {
    aa::WaveRig rig;
    rig.start(0.0, 100.0, 20.0, 80.0);
    checkNear(rig.k, 1.0, .001, "a new wave starts at the k of a normal wave");
    rig.observe(0.0, 100.0);
    checkNear(rig.k, 1.0, .001, "a still wave teaches nothing new");

    // a climb holds more of each click than a fall does, and a steeper climb holds longer than a shallow one
    aa::WaveRig up;
    up.start(0.0, 100.0, 25.0, 80.0);
    for (int i = 0; i < 12; ++i) up.steer(1, 1.0, 80.0);
    aa::WaveRig down;
    down.start(0.0, 100.0, 25.0, 80.0);
    for (int i = 0; i < 12; ++i) down.steer(-1, 1.0, 80.0);
    check(up.holdFraction > .6, "climbing holds the button for most of each click");
    check(down.holdFraction < .4, "falling lets go for most of each click");

    aa::WaveRig shallow;
    shallow.start(0.0, 100.0, 5.0, 80.0);
    for (int i = 0; i < 12; ++i) shallow.steer(1, 1.0, 80.0);
    check(up.holdFraction > shallow.holdFraction, "a steeper climb holds the button longer");

    // flipped gravity flips the hold, so the same setting still climbs the wave on screen
    aa::WaveRig flipped;
    flipped.start(0.0, 100.0, 25.0, 80.0);
    for (int i = 0; i < 12; ++i) flipped.steer(1, -1.0, 80.0);
    check(flipped.holdFraction < .4, "upside down, climbing means letting go for most of each click");

    // a level path asks for nothing, at any height
    aa::WaveRig level;
    level.start(0.0, 100.0, 25.0, 80.0);
    level.steer(0, 1.0, 80.0);
    level.observe(0.0, 300.0);
    level.steer(0, 1.0, 80.0);
    checkNear(level.holdFraction, .5, .02, "a level path holds the button half and half, wherever it is");

    // the room is a distance, not a timer: at the end of it the lean is spent, so the wave levels off
    aa::WaveRig far;
    far.start(0.0, 100.0, 30.0, 50.0);
    far.steer(1, 1.0, 50.0);
    far.observe(0.0, 100.0 + 50.0);
    checkNear(far.progress(1.0), 1.0, .001, "progress is capped at the room the path was given");
    double there = far.holdFor(far.ask(1.0));
    checkNear(there, .5, .02, "at the end of the room the wave flies level");

    // every path is measured from the height the takeover happened at, not from wherever the wave has got to
    aa::WaveRig anchored;
    anchored.start(0.0, 100.0, 30.0, 80.0);
    anchored.steer(1, 1.0, 80.0);
    checkNear(anchored.progress(1.0), 0.0, .001, "a fresh path is measured from the takeover height");
    anchored.observe(0.0, 150.0);
    checkNear(anchored.used(40.0), .5, .001, "half way up the room is half way along the curve");
    checkNear(anchored.progress(1.0), .68, .02, "and the curve eases, so it is already past half way up");
    anchored.observe(0.0, 500.0);
    checkNear(anchored.holdFor(anchored.ask(1.0)), .5, .02, "above the room the climb asks for nothing");
}
void testWaveStep() {
    // 15 clicks a second on a wave that rises at k per unit of run while the button is down and falls by
    // the same while it is up. The rig only ever sees where the wave is, so this is the whole test.
    auto fly = [](double angle, int tilt, double up, double room, int ticks) {
        aa::WaveRig rig;
        rig.start(0.0, 0.0, angle, room);
        double x = 0.0, y = 0.0;
        bool down = false;
        for (unsigned tick = 0; tick < static_cast<unsigned>(ticks); ++tick) {
            int action = aa::waveStep(rig, down, tick, 16.0, tilt, up, x, y, room);
            if (action > 0) down = true;
            if (action < 0) down = false;
            x += 2.0;
            y += (down ? 1.0 : -1.0) * 2.0 * up;
        }
        return y;
    };

    check(fly(30.0, 1, 1.0, 400.0, 2400) > 40.0, "a climbing wave really does climb: the trail is not a guess");
    check(fly(30.0, -1, 1.0, 400.0, 2400) < -40.0, "a falling path takes the wave down");
    checkNear(fly(30.0, 0, 1.0, 400.0, 2400), 0.0, 8.0, "a level path does not walk the wave away");
    check(fly(30.0, 1, -1.0, 400.0, 2400) > 40.0, "upside down, climbing still lifts the wave on screen");

    // the room is a distance, not a timer: given a short one, the wave levels off inside it and a long
    // takeover does not take it any further
    double near50 = fly(45.0, 1, 1.0, 50.0, 4000);
    double near400 = fly(45.0, 1, 1.0, 400.0, 4000);
    check(near400 > near50, "a longer room lets the wave climb further");
    check(near50 < 180.0, "a climb ends in a plateau instead of running away");
    check(fly(45.0, 1, 1.0, 200.0, 20000) < 260.0, "however long you spam, a climb never gets past its room");
    check(fly(45.0, -1, 1.0, 200.0, 20000) > -260.0, "nor does a fall, so neither end runs away");
}
} // namespace

int main() {
    testDetector();
    testRhythm();
    testRhythmDither();
    testLeveler();
    testLevelerCeiling();
    testDetectorPattern();
    testWaveRig();
    testWaveStep();

    if (g_failed) {
        std::printf("assist_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("assist_test: ok\n");
    return 0;
}