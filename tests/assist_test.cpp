// Checks for the game-independent half of Alt Flow (src/assist.hpp).
//
//     c++ -std=c++20 tests/assist_test.cpp && ./a.out     # prints: assist_test: ok

#include "../src/assist.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>
#include <vector>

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

// Controllable wave: the target hold share is the share of your last click that your finger was down.
void testControl() {
    auto tap = [](aa::Control& c, double t, double hold) {
        c.press(t);
        c.release(t + hold);
    };
    { // even taps at 10 a second: half of the time held, at any phase of the click
        aa::Control c;
        for (int i = 0; i < 6; ++i) tap(c, i * 0.1, 0.05);
        checkNear(c.duty(0.36), 0.5, 0.001, "even taps ask for a level flight");
        checkNear(c.duty(0.41), 0.5, 0.001, "even taps read the same mid-hold");
        checkNear(c.duty(0.475), 0.5, 0.001, "even taps read the same mid-release");
        check(!c.idle(0.60, 0.0667), "still steering right after a click");
        check(c.idle(0.55 + 0.24 + 0.001, 0.0667), "a finger resting in one state hands back");
    }
    { // longer holds climb, shorter holds fall, and the amount is in proportion
        aa::Control up, down, small;
        for (int i = 0; i < 6; ++i) {
            tap(up, i * 0.1, 0.07);
            tap(down, i * 0.1, 0.03);
            tap(small, i * 0.1, 0.055);
        }
        checkNear(up.duty(0.41), 0.7, 0.001, "holding 70% asks for a climb");
        checkNear(down.duty(0.41), 0.3, 0.001, "holding 30% asks for a fall");
        checkNear(small.duty(0.41), 0.55, 0.001, "a small change gives a small target");
        check(small.duty(0.41) > 0.5 && small.duty(0.41) < up.duty(0.41), "no step between level and a climb");
    }
    { // holding longer lifts the target while the finger is still down
        aa::Control c;
        for (int i = 0; i < 6; ++i) tap(c, i * 0.1, 0.05);
        c.press(0.6);
        double usual = c.duty(0.65); // held 0.05 so far, the same as before
        double longer = c.duty(0.69); // held 0.09: clearly longer than usual
        checkNear(usual, 0.5, 0.001, "a usual hold keeps the target level");
        check(longer > usual + 0.2, "the target climbs before the finger lifts again");
        check(c.duty(0.72) > 0.8, "a long hold asks for a steep climb");
    }
    { // a pause starts a fresh rhythm, and reset forgets everything
        aa::Control c;
        for (int i = 0; i < 6; ++i) tap(c, i * 0.1, 0.08);
        c.press(1.5); // 0.7 s after the last press: a pause
        checkNear(c.duty(1.52), 0.2, 0.001, "after a pause the old rhythm is not counted");
        c.release(1.55);
        c.reset();
        checkNear(c.duty(1.6), 0.0, 0.001, "after a reset the timeline is empty");
    }
}

// ---- the wave on the tick grid, to compare the old and new steering ----
// One tick of holding moves the wave up by as much as it moves forward (the 45 degree wave), so here
// the slope is +1 while the button is down and -1 while it is up. The game runs 240 ticks a second;
// `tps` can be set higher to stand in for a physics bypass.

struct Event {
    double t;
    bool down;
};

// your taps: a press every `period` from t0, each held for `duty(t)` of the period
template <class Duty>
std::vector<Event> taps(double t0, double t1, double period, Duty duty) {
    std::vector<Event> ev;
    for (int i = 0;; ++i) {
        double t = t0 + i * period;
        if (t >= t1) break;
        double d = duty(std::round(t * 1e6) / 1e6);
        ev.push_back({t, true});
        ev.push_back({t + period * d, false});
    }
    std::stable_sort(ev.begin(), ev.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
    return ev;
}

struct Run {
    std::vector<double> y; // height at the end of each tick
    int handedBack = 0;
    bool active = false;

    size_t at(double t, double tps = 240.0) const {
        return std::min(y.size() - 1, static_cast<size_t>(std::lround(t * tps)));
    }
    double slope(double a, double b, double tps = 240.0) const {
        size_t ia = at(a, tps), ib = at(b, tps);
        return ib > ia ? (y[ib] - y[ia]) / double(ib - ia) : 0.0;
    }
    // how far (in seconds) the path trails a wave that switched to slope `s` at t0:
    // positive = late, negative = a little ahead from the zigzag's phase
    double lag(double t0, double s, double tps = 240.0) const {
        double sum = 0.0;
        int n = 0;
        size_t i0 = at(t0, tps);
        for (unsigned tick = static_cast<unsigned>(std::lround((t0 + 0.35) * tps));
             tick <= static_cast<unsigned>(std::lround((t0 + 0.85) * tps)); ++tick) {
            sum += double(tick - i0) - (y[tick] - y[i0]) / s; // in ticks
            ++n;
        }
        return n > 0 ? sum / n / tps : 1e9;
    }
};

Run runNew(std::vector<Event> const& ev, double t1, double cps = 15.0, double tps = 240.0) {
    aa::Control ctl;
    aa::Detector det;
    bool active = false, down = false, userHeld = false;
    double y = 0.0;
    Run run;
    size_t ei = 0;
    unsigned end = static_cast<unsigned>(std::lround(t1 * tps));
    for (unsigned tick = 0; tick < end; ++tick) {
        double t = tick / tps;
        while (ei < ev.size() && ev[ei].t <= t) {
            Event const& e = ev[ei++];
            if (e.down) {
                userHeld = true;
                det.press(e.t);
                ctl.press(e.t);
                if (!active && det.count >= 3 && det.rate(3) >= 8.0) { // the takeover trigger
                    active = true;
                    down = true; // the click that triggered it is its first click
                }
            } else {
                userHeld = false;
                det.release(e.t);
                ctl.release(e.t);
            }
        }
        if (active) {
            if (ctl.idle(t, 1.0 / cps)) {
                active = false;
                ++run.handedBack;
                down = userHeld;
            } else {
                int action = ctl.step(tick, t, tps / cps, down);
                if (action) down = action > 0;
            }
        }
        y += (active ? down : userHeld) ? 1.0 : -1.0;
        run.y.push_back(y);
    }
    run.active = active;
    return run;
}

// Feed your taps in time order, then read the live target hold share over [from, to].
// Keeping the queries in step with the taps matters: the edge buffer keeps recent edges only.
std::pair<double, double> liveDutyRange(std::vector<Event> const& ev, double from, double to) {
    aa::Control ctl;
    size_t ei = 0;
    auto applyUntil = [&](double t) {
        while (ei < ev.size() && ev[ei].t <= t) {
            Event const& e = ev[ei++];
            if (e.down) ctl.press(e.t);
            else ctl.release(e.t);
        }
    };
    applyUntil(from);
    double low = 1.0, high = 0.0;
    constexpr double step = 0.0005;
    for (double t = from; t <= to + step * 0.5; t += step) {
        applyUntil(t);
        double d = ctl.duty(t);
        low = std::min(low, d);
        high = std::max(high, d);
    }
    return {low, high};
}

// Fast taps must read the target they really make. The old 0.06 s window floor was longer
// than one click above ~16.7 clicks a second, so even 50% taps rippled.
void testControlFastTaps() {
    for (double userCps : {18.0, 20.0, 30.0, 45.0}) {
        auto ev = taps(0.1, 2.2, 1.0 / userCps, [](double) { return 0.5; });
        auto [low, high] = liveDutyRange(ev, 0.8, 2.0);
        checkNear((low + high) * 0.5, 0.5, 0.01, "fast even taps read a level hold share");
        check(high - low <= 0.02, "fast even taps do not ripple across the window");
    }
    for (double hold : {0.3, 0.7}) {
        auto ev = taps(0.1, 2.2, 1.0 / 45.0, [hold](double) { return hold; });
        auto [low, high] = liveDutyRange(ev, 0.8, 2.0);
        checkNear((low + high) * 0.5, hold, 0.01, "a fast uneven tap reads the share it really held");
        check(high - low <= 0.02, "a fast uneven tap reads steadily");
    }
}

// A change in your tapping speed must settle quickly, both slower and faster.
// Sample after five clicks at the new rate; the old 0.35 smoothing still fell far short.
void testControlRateChange() {
    { // 20 cps -> 10 cps
        std::vector<Event> ev;
        for (int i = 0; i < 28; ++i) {
            double t = 0.1 + i * 0.05;
            ev.push_back({t, true});
            ev.push_back({t + 0.025, false});
        }
        for (int i = 0; i < 25; ++i) {
            double t = 1.5 + i * 0.1;
            ev.push_back({t, true});
            ev.push_back({t + 0.05, false});
        }
        std::stable_sort(ev.begin(), ev.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
        auto [low, high] = liveDutyRange(ev, 2.001, 2.099);
        checkNear((low + high) * 0.5, 0.5, 0.01, "after slowing down, even taps still read level");
        check(high - low <= 0.04, "a slower tap rhythm settles within five clicks");
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.5, 3.9), 0.0, 0.02, "the wave settles level after switching from 20 to 10 cps");
    }
    { // 10 cps -> 20 cps
        std::vector<Event> ev;
        for (int i = 0; i < 14; ++i) {
            double t = 0.1 + i * 0.1;
            ev.push_back({t, true});
            ev.push_back({t + 0.05, false});
        }
        for (int i = 0; i < 50; ++i) {
            double t = 1.5 + i * 0.05;
            ev.push_back({t, true});
            ev.push_back({t + 0.025, false});
        }
        std::stable_sort(ev.begin(), ev.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
        auto [low, high] = liveDutyRange(ev, 1.751, 1.799);
        checkNear((low + high) * 0.5, 0.5, 0.01, "after speeding up, even taps still read level");
        check(high - low <= 0.04, "a faster tap rhythm settles within five clicks");
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.5, 3.9), 0.0, 0.02, "the wave settles level after switching from 10 to 20 cps");
    }
}

// Fast steady tapping must fly level (the reported 20 cps, 50%, Wave CPS 8 ripple).
void testSteerFastTaps() {
    auto ev20 = taps(0.1, 5.1, 0.05, [](double) { return 0.5; });
    Run level20 = runNew(ev20, 5.1, 8.0);
    checkNear(level20.slope(2.5, 5.0), 0.0, 0.03, "20 fast even taps fly level at Wave CPS 8");
    check(level20.handedBack == 0, "20 fast even taps never hand back");

    auto ev45 = taps(0.1, 5.1, 1.0 / 45.0, [](double) { return 0.5; });
    Run level45 = runNew(ev45, 5.1, 15.0);
    checkNear(level45.slope(2.5, 4.9), 0.0, 0.03, "45 fast even taps fly level at Wave CPS 15");

    auto climb = taps(0.1, 5.1, 0.05, [](double) { return 0.7; });
    Run up = runNew(climb, 5.1, 8.0);
    checkNear(up.slope(2.5, 5.0), 0.4, 0.03, "fast longer clicks still climb in proportion");
}

// The game's tick counter can move back (a restart or reset). The pulse train must restart
// cleanly on the new ticks instead of underflowing and freezing or bursting.
void testControlTickRollback() {
    auto runRollback = [](bool releaseBeforeRollback) {
        aa::Control ctl;
        for (int i = 0; i < 9; ++i) {
            double t = 0.1 + i * 0.1;
            ctl.press(t);
            ctl.release(t + 0.05);
        }
        double const t = 1.0; // one full 50% click window ends here
        bool down = true;
        auto apply = [&](int action) {
            if (action > 0) down = true;
            else if (action < 0) down = false;
            return action;
        };
        apply(ctl.step(100, t, 30.0, down)); // takeover at tick 100
        if (releaseBeforeRollback) {
            for (unsigned tick = 101; tick <= 116; ++tick) apply(ctl.step(tick, t, 30.0, down));
        } else {
            apply(ctl.step(1060, t, 30.0, down)); // move the cycle forward
        }

        std::vector<unsigned> presses, releases;
        int first = apply(ctl.step(10, t, 30.0, down)); // tick moves back before the active cycle
        if (first > 0) presses.push_back(10);
        else if (first < 0) releases.push_back(10);
        for (unsigned tick = 11; tick <= 139; ++tick) {
            int action = ctl.step(tick, t, 30.0, down);
            if (action != 0) {
                check((action > 0) != down, "pulse changes match the button state after a tick rollback");
                down = action > 0;
                if (action > 0) presses.push_back(tick);
                else releases.push_back(tick);
            }
        }
        check(presses.size() >= 3 && presses.size() <= 6, "pulses resume after a backwards tick");
        check(releases.size() >= 3 && releases.size() <= 6, "releases resume after a backwards tick");
        for (size_t i = 1; i < presses.size(); ++i) {
            unsigned gap = presses[i] - presses[i - 1];
            check(gap >= 15 && gap <= 45, "pulses after a rollback keep the Wave CPS rhythm");
        }
    };
    runRollback(false); // rollback while the pulse was held
    runRollback(true);  // rollback between pulses
}

// More than 64 press/release edges (32+ clicks) at several speeds and hold shares. The recent
// window must stay intact after the buffer rolls over, without corrupting the duty reading.
void testControlEdgeBuffer() {
    for (double userCps : {10.0, 20.0, 30.0, 45.0}) {
        for (double hold : {0.3, 0.7}) {
            auto ev = taps(0.1, 4.0, 1.0 / userCps, [hold](double) { return hold; });
            auto [low, high] = liveDutyRange(ev, 1.0, 3.8);
            checkNear((low + high) * 0.5, hold, 0.01, "long tap histories keep reading the same hold share after the edge buffer wraps");
            check(high - low <= 0.02, "long tap histories do not ripple after the edge buffer wraps");
        }
    }
}

// The old Controllable wave, exactly as it was before v2.6.0, kept as the reference to measure
// against: hold share smoothed over clicks, three states with a 2-click streak, the fixed Wave
// angle, the leveler while level, and the detector deciding the hand-back.
struct OldControl {
    double pressAt = -1.0, prevPress = -1.0;
    double duty = 0.5;
    bool have = false;
    int state = 0, streak = 0;

    void press(double t) {
        if (pressAt >= 0.0 && t - pressAt > 0.6) {
            pressAt = prevPress = -1.0;
            duty = 0.5;
            have = false;
            state = streak = 0;
        }
        prevPress = pressAt;
        pressAt = t;
    }

    void release(double t) {
        if (pressAt < 0.0 || prevPress < 0.0) return;
        double period = pressAt - prevPress, hold = t - pressAt;
        if (period < 0.025 || period > 0.6 || hold < 0.0) return;
        double u = std::clamp(hold / period, 0.0, 1.0);
        duty = have ? duty * 0.65 + u * 0.35 : u;
        have = true;
        int target = state;
        if (state == 0) target = duty > 0.62 ? 1 : duty < 0.38 ? -1 : 0;
        else if (state == 1) target = duty < 0.56 ? (duty < 0.38 ? -1 : 0) : 1;
        else target = duty > 0.44 ? (duty > 0.62 ? 1 : 0) : -1;
        if (target == state) streak = 0;
        else if (++streak >= 2) {
            state = target;
            streak = 0;
        }
    }
};

Run runOld(std::vector<Event> const& ev, double t1, double cps = 15.0, double tps = 240.0) {
    aa::Detector det;
    aa::Rhythm rhythm;
    aa::Leveler leveler;
    aa::Tilt tilt;
    OldControl old;
    bool active = false, down = false, userHeld = false;
    int prevTilt = 0;
    double x = 0.0, y = 0.0;
    double const angle = 20.0; // the default Wave angle: the only climb or fall it could tilt to
    auto slopeOf = [&](int s) { return s * std::tan(angle * 3.14159265358979323846 / 180.0); };
    double period = tps / cps;
    Run run;
    size_t ei = 0;
    unsigned end = static_cast<unsigned>(std::lround(t1 * tps));
    for (unsigned tick = 0; tick < end; ++tick) {
        double t = tick / tps;
        while (ei < ev.size() && ev[ei].t <= t) {
            Event const& e = ev[ei++];
            if (e.down) {
                userHeld = true;
                det.press(e.t);
                old.press(e.t);
                if (!active && det.count >= 3 && det.rate(3) >= 8.0) {
                    active = true;
                    down = true;
                    rhythm.start(tick);
                    int s = old.state;
                    prevTilt = s;
                    rhythm.step(tick, period, s ? tilt.holdFraction(slopeOf(s), 1.0) : 0.5, s != 0);
                    leveler.start(y);
                    leveler.change(true);
                    tilt.start(x, y);
                }
            } else {
                userHeld = false;
                det.release(e.t);
                old.release(e.t);
            }
        }
        if (active) {
            if (!det.alive(t, 8.0)) {
                active = false;
                ++run.handedBack;
                down = userHeld;
            } else {
                int s = old.state;
                if (s != prevTilt) {
                    if (s == 0) leveler.start(y);
                    else tilt.start(x, y);
                    prevTilt = s;
                }
                int action = 0;
                if (s) {
                    if (rhythm.held != down) {
                        rhythm.held = down;
                        rhythm.releaseAt = tick;
                    }
                    action = aa::tiltStep(tilt, rhythm, down, tick, x, y, 1.0, period, slopeOf(s));
                } else {
                    leveler.held = down;
                    int half = std::max(1, static_cast<int>(std::lround(period / 2)));
                    action = leveler.stepHold(y, 1.0, 1.0, half);
                }
                if (action) down = action > 0;
            }
        }
        x += 1.0;
        y += (active ? down : userHeld) ? 1.0 : -1.0;
        run.y.push_back(y);
    }
    run.active = active;
    return run;
}

// Steady flight: the slope follows the hold share in proportion, old vs new.
void testSteerSteady() {
    for (double u : {0.3, 0.4, 0.5, 0.6, 0.7, 0.8}) {
        double want = 2.0 * u - 1.0;
        auto ev = taps(0.1, 4.0, 0.1, [u](double) { return u; });
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.5, 3.8), want, 0.03, "the steered wave holds the slope the hold share asks for");
        // 1.3 s at Wave CPS 15 is 19.5 pulses: the leftover half pulse moves a slope by up to ~0.026
        // even with perfect steering. Over whole pulses the result meets the 0.02 the changelog states.
        checkNear(n.slope(2.5, 3.9), want, 0.02, "the steered wave stays within 0.02 over whole pulse cycles");
        check(n.handedBack == 0 && n.active, "steady steering never hands back");
    }
    auto ev60 = taps(0.1, 4.0, 0.1, [](double) { return 0.6; });
    check(std::fabs(runOld(ev60, 4.0).slope(2.5, 3.8) - 0.2) > 0.12, "the old controller missed a 0.2 slope (it flew level)");
    auto ev80 = taps(0.1, 4.0, 0.1, [](double) { return 0.8; });
    check(std::fabs(runOld(ev80, 4.0).slope(2.5, 3.8) - 0.6) > 0.15, "the old controller could not reach a 0.6 slope at 80% holds");
    checkNear(runNew(ev80, 4.0).slope(2.5, 3.8), 0.6, 0.03, "the new controller reaches that 0.6 slope");
}

// A change in how you click: how soon the wave follows it (lag in milliseconds).
void testSteerResponse() {
    for (auto [u, want] : {std::pair{0.7, 0.4}, {0.3, -0.4}}) {
        auto ev = taps(0.1, 4.0, 0.1, [u](double t) { return t < 1.0 ? 0.5 : u; });
        Run n = runNew(ev, 4.0);
        Run o = runOld(ev, 4.0);
        double sn = n.slope(2.5, 3.8), so = o.slope(2.5, 3.8);
        double ln = n.lag(1.0, sn) * 1000.0, lo = o.lag(1.0, so) * 1000.0;
        checkNear(sn, want, 0.03, "the steered wave settles on the requested slope after a change");
        check(std::fabs(ln) < 160.0, "the steered wave follows a change within 0.16 s");
        check(lo > 250.0, "the old controller took over 0.25 s for the same change");
        check(lo > std::fabs(ln) + 150.0, "the new response is at least 0.15 s quicker");
        check(o.handedBack == 0 && n.handedBack == 0, "neither handed back during that steering");
    }
    // a small correction: 55% holds instead of 50%
    auto ev = taps(0.1, 4.0, 0.1, [](double t) { return t < 1.0 ? 0.5 : 0.55; });
    Run n = runNew(ev, 4.0);
    Run o = runOld(ev, 4.0);
    checkNear(n.slope(2.5, 3.8), 0.1, 0.03, "a 5% longer hold gives a 0.1 climb");
    check(std::fabs(o.slope(2.5, 3.8)) < 0.05, "the old controller ignored a 5% change and stayed level");
}

// Rapid changes: blocks of three long holds and three short holds, alternating.
void testSteerRapid() {
    auto duty = [](double t) {
        int i = static_cast<int>(std::lround((t - 0.1) / 0.1));
        return (i / 3) % 2 == 0 ? 0.8 : 0.2;
    };
    auto ev = taps(0.1, 4.0, 0.1, duty);
    Run n = runNew(ev, 4.0);
    Run o = runOld(ev, 4.0);
    int followed = 0, oldLevel = 0;
    for (int k = 1; k <= 8; ++k) {
        // block k covers 0.3 s and takes a moment to show; look 0.1 s later
        double a = 0.2 + 0.3 * k, b = a + 0.3;
        double sn = n.slope(a, b), so = o.slope(a, b);
        double want = k % 2 == 0 ? 0.6 : -0.6;
        if ((sn > 0.25 && want > 0) || (sn < -0.25 && want < 0)) ++followed;
        if (std::fabs(so) < 0.12) ++oldLevel;
    }
    check(followed == 8, "the steered wave follows rapid changes up and down");
    check(oldLevel >= 7, "the old controller stayed level through the same changes");
}

// The ends of the range: keep the finger down, or let it go.
void testSteerFullRange() {
    auto base = taps(0.1, 1.6, 0.1, [](double) { return 0.5; });
    std::vector<Event> held, released;
    for (auto const& e : base) {
        if (e.t < 1.5) released.push_back(e);
        held.push_back(e);
    }
    held.erase(std::remove_if(held.begin(), held.end(), [](Event const& e) { return e.t >= 1.5; }), held.end());
    held.push_back({1.5, true});
    Run h = runNew(held, 3.5);
    checkNear(h.slope(1.9, 3.3), 1.0, 0.03, "keeping the finger down climbs at the full wave angle");
    check(h.handedBack == 1 && !h.active, "relaxing the finger hands back once, as the full climb is reached");
    check(h.slope(1.5, 1.6) > 0.15 && h.slope(1.5, 1.6) < 0.9, "the climb builds up smoothly instead of jumping");
    check(h.slope(1.65, 1.8) > 0.9, "the full climb is reached about 0.1 s into the hold");
    Run r = runNew(released, 3.5);
    checkNear(r.slope(1.9, 3.3), -1.0, 0.03, "letting go falls at the full wave angle");
    check(r.handedBack == 1 && !r.active, "letting go hands back once");
    check(r.slope(1.5, 1.6) < -0.15 && r.slope(1.5, 1.6) > -0.9, "the fall builds up smoothly instead of jumping");
}

// Frame rate: the finger times a phone sees are quantized to frames; the wave follows what was seen.
void testSteerFps() {
    for (double fps : {60.0, 120.0, 144.0, 240.0}) {
        double frame = 1.0 / fps;
        auto snap = [&](double t) { return std::round(t / frame) * frame; };
        std::vector<Event> ev;
        for (int i = 0; i < 40; ++i) {
            double t = snap(0.1 + i * 0.1);
            ev.push_back({t, true});
            ev.push_back({snap(t + 0.07), false});
        }
        std::stable_sort(ev.begin(), ev.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
        double down = 0.0;
        for (size_t k = 0; k + 1 < ev.size(); ++k) {
            double a = std::max(ev[k].t, 1.5), b = std::min(ev[k + 1].t, 3.8);
            if (ev[k].down && b > a) down += b - a;
        }
        double want = 2.0 * (down / 2.3) - 1.0; // the hold share this finger really made
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.0, 3.8), want, 0.04, "the wave follows the hold share the phone saw, at any frame rate");
        check(n.handedBack == 0, "no hand-back during steady taps at any frame rate");
    }
}

// Wave CPS and tick rate: the slope asked for does not depend on the pulse period or the tick rate.
void testSteerRates() {
    auto ev = taps(0.1, 4.5, 0.1, [](double) { return 0.7; });
    for (double cps : {8.0, 15.0, 30.0, 60.0}) {
        Run n = runNew(ev, 4.5, cps);
        checkNear(n.slope(1.2, 4.0), 0.4, 0.04, "the steered slope is the same at any Wave CPS");
        check(n.handedBack == 0, "no hand-back at any Wave CPS");
    }
    Run a = runNew(ev, 4.0, 15.0, 240.0);
    Run b = runNew(ev, 4.0, 15.0, 480.0);
    checkNear(a.slope(2.0, 3.8), 0.4, 0.03, "the wave follows the hold share at 240 ticks a second");
    checkNear(b.slope(2.0, 3.8, 480.0), 0.4, 0.03, "...and at 480 ticks a second (physics bypass)");
    check(a.handedBack == 0 && b.handedBack == 0, "no hand-back at either tick rate");
}

// Repeated attempts: the same clicks fly the same path.
void testSteerRepeatable() {
    auto ev = taps(0.1, 4.0, 0.1, [](double t) { return t < 1.0 ? 0.5 : 0.7; });
    Run a = runNew(ev, 4.0);
    Run b = runNew(ev, 4.0);
    check(a.y == b.y, "the same clicks fly the same path every time");
}

// ---- alternating engine reliability ----

void testDetectorReliability() {
    { // a duplicate or backwards timestamp must not count as another click
        aa::Detector d;
        d.press(0.0);
        d.press(0.0);
        d.press(0.1);
        check(d.count == 2, "a duplicate press timestamp is ignored");
        check(!d.spamming(8, 3), "a duplicate press does not trigger the takeover");
        d.press(0.05); // out of order
        check(d.count == 2, "an out-of-order press is ignored");
    }
    { // a pause clears stale history, so the next click does not immediately trigger
        aa::Detector d;
        d.press(0.0);
        d.release(0.05);
        d.press(0.1);
        d.release(0.15);
        d.press(0.2);
        d.press(1.0);
        check(d.count == 1, "a pause starts a fresh press history");
        check(!d.spamming(8, 3), "a click after a pause does not reuse old presses");
        checkNear(d.rate(), 0.0, 0.001, "rate is still zero after a pause");
    }
    { // a deliberate longer hold still works, but holding far too long hands back
        aa::Detector d;
        d.press(0.0);
        d.release(0.05);
        d.press(0.1);
        d.release(0.15);
        d.press(0.2);
        d.release(0.25);
        d.press(0.4);
        check(d.alive(0.45, 10.0), "a usual hold is still alive");
        check(!d.alive(0.50, 10.0), "a hold held far too long hands back");
    }
    { // a single late click in older history does not stretch the wait for the next click
        aa::Detector d;
        d.press(0.0);
        d.press(0.1);
        d.press(0.2);
        d.press(0.5); // one 300 ms gap
        d.press(0.6);
        d.press(0.7);
        d.press(0.8);
        d.release(0.82);
        check(d.alive(0.93, 8.0), "still alive within the typical next-click window");
        check(!d.alive(0.95, 8.0), "one late click does not delay hand-back");
    }
    { // a stray release must not add a hold sample or stretch the held hand-back
        aa::Detector d;
        d.press(0.0);
        d.release(0.05);
        check(d.holdN == 1, "a real hold is recorded");
        d.release(0.06); // stray release while up
        d.press(0.10);
        d.release(0.15);
        d.release(0.16); // stray release right after a real one
        check(d.holdN == 2, "stray releases do not overwrite the hold history");
        checkNear(d.holds[0], 0.05, 0.0001, "the first real hold is unchanged");
        checkNear(d.holds[1], 0.05, 0.0001, "the second real hold is unchanged");
    }
    { // pauses and fast re-taps restore a clean trigger
        aa::Detector d;
        for (int i = 0; i < 4; ++i) {
            d.press(i * 0.1);
            d.release(i * 0.1 + 0.05);
        }
        check(d.spamming(8, 3), "steady 10 cps spam triggers");
        d.reset();
        check(d.count == 0 && d.rate() == 0.0, "reset clears the detector");
        d.press(2.0);
        d.press(2.05);
        d.press(2.1);
        check(d.spamming(8, 3), "three fast clicks after reset trigger");
    }
}

void testRhythmSpeedsAndHolds() {
    for (int cps : {8, 15, 20, 45, 60}) {
        aa::Rhythm r;
        r.start(0);
        double period = 240.0 / cps;
        int presses = 0, releases = 0;
        int held = 0;
        bool down = false;
        for (unsigned tick = 0; tick < 240; ++tick) {
            int action = r.step(tick, period, 0.5);
            if (action > 0) {
                check(!down, "a press never happens while already held");
                down = true;
                ++presses;
            }
            else if (action < 0) {
                check(down, "a release always follows a press");
                down = false;
                ++releases;
            }
            if (down) ++held;
        }
        check(presses >= cps - 1 && presses <= cps + 1, "click rate matches the requested CPS at every speed");
        check(releases == presses || (down && releases + 1 == presses), "every press is released again at every speed");
        checkNear(double(held) / 240.0, 0.5, 0.06, "hold share stays near half at every speed");
    }
}

void testRhythmLagAndRollback() {
    { // a long frame gap must not burst clicks to catch up
        aa::Rhythm r;
        r.start(0);
        check(r.step(0, 12.0, 0.5) == 1, "the first click starts on its tick");
        std::vector<unsigned> presses, releases;
        bool down = true;
        for (unsigned tick = 1000; tick <= 1240; ++tick) {
            int action = r.step(tick, 12.0, 0.5);
            if (action > 0) {
                check(!down, "no double press after a lag");
                down = true;
                presses.push_back(tick);
            }
            else if (action < 0) {
                check(down, "no stray release after a lag");
                down = false;
                releases.push_back(tick);
            }
        }
        check(!presses.empty() && presses.front() == 1001, "the first press after a lag starts the new grid");
        for (size_t i = 1; i < presses.size(); ++i) check(presses[i] - presses[i - 1] >= 12, "presses after a lag keep the period, never burst");
        check(presses.size() >= 19 && presses.size() <= 21, "20 cps resumes after a long lag");
        check(releases.size() >= presses.size() && releases.size() <= presses.size() + 1, "presses and releases stay paired after a lag");
    }
    { // a tick rollback releases a stale hold and resumes cleanly on the new ticks
        aa::Rhythm r;
        r.start(100);
        check(r.step(100, 12.0, 0.5) == 1, "press before a tick rollback");
        check(r.step(101, 12.0, 0.5) == 0, "hold before a tick rollback");
        check(r.step(10, 12.0, 0.5) == -1, "a backwards tick releases the stale hold");
        std::vector<unsigned> presses;
        bool down = false;
        for (unsigned tick = 11; tick <= 130; ++tick) {
            int action = r.step(tick, 12.0, 0.5);
            if (action > 0) {
                check(!down, "no double press after a tick rollback");
                down = true;
                presses.push_back(tick);
            }
            else if (action < 0) {
                check(down, "clean releases after a tick rollback");
                down = false;
            }
        }
        check(presses.size() >= 9 && presses.size() <= 11, "20 cps resumes after a tick rollback");
        for (size_t i = 1; i < presses.size(); ++i) check(presses[i] - presses[i - 1] == 12, "press spacing stays exact after a tick rollback");
    }
}

void testTickClockReliability() {
    { // normal 240 tps stays exactly on 240
        aa::TickClock c;
        c.observe(0, 0.0);
        for (int i = 1; i <= 10; ++i) c.observe(static_cast<unsigned>(24 * i), i * 0.1);
        checkNear(c.tps, 240.0, 0.001, "240 ticks a second is read exactly");
    }
    { // physics bypass at 480 tps is learned without overshooting
        aa::TickClock c;
        for (int i = 0; i <= 30; ++i) c.observe(static_cast<unsigned>(48 * i), i * 0.1);
        check(c.tps > 450.0 && c.tps < 500.0, "480 ticks a second is learned from the game");
    }
    { // a rollback that stays above the old sample origin is still detected
        aa::TickClock c;
        for (int i = 0; i <= 8; ++i) c.observe(static_cast<unsigned>(24 * i), i * 0.1);
        c.observe(100, 0.9); // below last tick (192), above tick0 (0 or 0)
        checkNear(c.tps, 240.0, 0.001, "a misframed rollback does not corrupt the tick rate");
        for (int i = 0; i <= 9; ++i) c.observe(static_cast<unsigned>(100 + 24 * i), 0.9 + i * 0.1);
        checkNear(c.tps, 240.0, 0.001, "the tick clock recovers cleanly after a rollback");
    }
}

void testRateMeterAccuracy() {
    aa::RateMeter m;
    m.reset(0.0);
    for (int i = 0; i < 20; ++i) m.click(i * 0.05);
    checkNear(m.rate(0.4), 0.0, 0.001, "the sent-rate meter waits half a second before reporting");
    checkNear(m.rate(1.0), 20.0, 0.01, "the sent-rate meter reports 20 clicks a second");

    aa::RateMeter wrap;
    wrap.reset(0.0);
    for (int i = 0; i < 80; ++i) wrap.click(i * 0.05);
    checkNear(wrap.rate(4.0), 20.0, 0.01, "the sent-rate meter stays accurate after its ring wraps");
    checkNear(wrap.rate(5.0), 0.0, 0.01, "the sent-rate meter drops old clicks after one second");

    aa::RateMeter fast;
    fast.reset(0.0);
    for (int i = 0; i < 120; ++i) fast.click(i / 120.0);
    checkNear(fast.rate(1.0), 120.0, 0.01, "the sent-rate meter keeps more than 64 clicks in its ring");
}

} // namespace

int main() {
    testDetector();
    testDetectorReliability();
    testRhythm();
    testRhythmDither();
    testRhythmSpeedsAndHolds();
    testRhythmLagAndRollback();
    testTickClockReliability();
    testRateMeterAccuracy();
    testLeveler();
    testTiltHold();
    testTiltStep();
    testControl();
    testControlFastTaps();
    testControlRateChange();
    testControlTickRollback();
    testControlEdgeBuffer();
    testSteerFastTaps();
    testSteerSteady();
    testSteerResponse();
    testSteerRapid();
    testSteerFullRange();
    testSteerFps();
    testSteerRates();
    testSteerRepeatable();

    if (g_failed) {
        std::printf("assist_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("assist_test: ok\n");
    return 0;
}
