// Checks for the improved controllable-wave controller (src/wave_assist.hpp).
//
//     g++ -std=c++20 -Wall -Wextra -Werror tests/wave_test.cpp -o wave_test && ./wave_test
// prints: wave_test: ok

#include "../src/assist.hpp"
#include "../src/wave_assist.hpp"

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
        std::printf("wave_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

void checkNear(double got, double want, double tol, char const* what) {
    if (!(std::fabs(got - want) <= tol)) { // also catches NaN
        std::printf("wave_test: FAILED - %s (got %.4f, wanted %.4f, tol %.4f)\n", what, got, want, tol);
        ++g_failed;
    }
}

struct Event {
    double t;
    bool down;
};

// Player taps: one press every `period` from t0, each held for duty(t) of the period.
template <class Duty>
std::vector<Event> taps(double t0, double t1, double period, Duty duty) {
    std::vector<Event> ev;
    for (int i = 0;; ++i) {
        double t = t0 + i * period;
        if (t >= t1) break;
        double d = std::clamp(duty(std::round(t * 1e6) / 1e6), 0.0, 1.0);
        ev.push_back({t, true});
        ev.push_back({t + period * d, false});
    }
    std::stable_sort(ev.begin(), ev.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
    return ev;
}

// Feed taps to any controller and report the range of its duty reading over [from, to].
template <class Controller>
std::pair<double, double> liveDutyRange(std::vector<Event> const& ev, double from, double to) {
    Controller ctl;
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

// A simple wave model: every tick x moves by 1, and y moves by +gain while the button is down
// and -gain while it is up, multiplied by `up` so flipped gravity mirrors the path vertically.
struct Run {
    std::vector<double> y;
    int handedBack = 0;
    bool active = false;

    size_t at(double t, double tps = 240.0) const {
        return std::min(y.size() - 1, static_cast<size_t>(std::lround(t * tps)));
    }
    double slope(double a, double b, double tps = 240.0) const {
        size_t ia = at(a, tps), ib = at(b, tps);
        return ib > ia ? (y[ib] - y[ia]) / double(ib - ia) : 0.0;
    }
    // Time (seconds) by which the path trails a wave that switched to slope `s` at t0.
    double lag(double t0, double s, double tps = 240.0) const {
        if (std::fabs(s) < 1e-6) return 1e9;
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

Run runNew(std::vector<Event> const& ev, double t1, double cps = 15.0, double tps = 240.0,
           double gain = 1.0, double up = 1.0) {
    aa::wave::Controller ctl;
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
                if (!active && det.count >= 3 && det.rate(3) >= 8.0) {
                    active = true;
                    down = true; // the triggering click is the first click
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
        y += ((active ? down : userHeld) ? 1.0 : -1.0) * gain * up;
        run.y.push_back(y);
    }
    run.active = active;
    return run;
}

void testHighTapRateDuty() {
    // The old controller ignored press intervals below 0.02 s, leaving its window at 0.1 s at
    // 55-60 clicks a second; uneven taps then rippled badly. The new controller works up to 60.
    for (double cps : {10.0, 20.0, 30.0, 45.0, 55.0, 60.0}) {
        for (double hold : {0.3, 0.5, 0.7}) {
            auto ev = taps(0.1, 2.6, 1.0 / cps, [hold](double) { return hold; });
            auto [low, high] = liveDutyRange<aa::wave::Controller>(ev, 0.8, 2.4);
            checkNear((low + high) * 0.5, hold, 0.01, "fast taps read the requested hold share");
            check(high - low <= 0.02, "fast taps read steadily without window ripple");
        }
    }
    // Baseline: the old controller's 0.02 s floor rippled uneven 55 cps taps.
    auto ev = taps(0.1, 2.6, 1.0 / 55.0, [](double) { return 0.3; });
    auto [low, high] = liveDutyRange<aa::Control>(ev, 0.8, 2.4);
    check(high - low > 0.03, "the old controller rippled uneven 55 cps taps (baseline)");
}

void testRateChangesAndJitter() {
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
        auto [low, high] = liveDutyRange<aa::wave::Controller>(ev, 1.801, 1.899);
        checkNear((low + high) * 0.5, 0.5, 0.01, "after slowing down, even taps read level");
        check(high - low <= 0.04, "a slower rhythm settles within four clicks");
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.5, 3.9), 0.0, 0.02, "the wave settles level after slowing from 20 to 10 cps");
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
        auto [low, high] = liveDutyRange<aa::wave::Controller>(ev, 1.751, 1.799);
        checkNear((low + high) * 0.5, 0.5, 0.01, "after speeding up, even taps read level");
        check(high - low <= 0.04, "a faster rhythm settles within three clicks");
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.5, 3.9), 0.0, 0.02, "the wave settles level after speeding up from 10 to 20 cps");
    }
    { // One late frame in steady 30 cps tapping must not wobble the measuring window.
        std::vector<Event> normal, jittered;
        double const P = 1.0 / 30.0, hold = 0.4, late = 0.012;
        for (int i = 0; i < 40; ++i) {
            double t = 0.1 + i * P;
            normal.push_back({t, true});
            normal.push_back({t + P * hold, false});
            if (i == 15) t += late; // one late press and release, then the rhythm resumes
            jittered.push_back({t, true});
            jittered.push_back({t + P * hold, false});
        }
        std::stable_sort(normal.begin(), normal.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
        std::stable_sort(jittered.begin(), jittered.end(), [](Event const& a, Event const& b) { return a.t < b.t; });
        double afterLate = 0.1 + 17 * P + 0.01;
        auto [nl, nh] = liveDutyRange<aa::wave::Controller>(jittered, afterLate, afterLate + 0.16);
        auto [ol, oh] = liveDutyRange<aa::Control>(jittered, afterLate, afterLate + 0.16);
        checkNear((nl + nh) * 0.5, hold, 0.015, "a single late frame still reads the real hold share");
        check(nh - nl <= 0.025, "the new period estimate rejects one late frame without window wobble");
        check(oh - ol > nh - nl + 0.01, "the old smoothing wobbled the window after the same late frame");
        (void)normal;
    }
}

void testDuplicateAndStrayInput() {
    aa::wave::Controller ctl;
    ctl.press(0.10);
    ctl.press(0.11);  // duplicate press from another input source: ignored
    ctl.release(0.15);
    ctl.release(0.16); // stray release: ignored
    checkNear(ctl.duty(0.16), 0.5, 0.001, "duplicate press and stray release do not disturb the hold share");
    for (int i = 2; i < 8; ++i) {
        ctl.press(0.10 + i * 0.1);
        ctl.release(0.10 + i * 0.1 + 0.05);
    }
    checkNear(ctl.duty(0.76), 0.5, 0.002, "normal taps after bad input still read steadily");
    aa::wave::Controller stray;
    for (int i = 2; i < 7; ++i) {
        stray.press(0.10 + i * 0.1);
        stray.release(0.15 + i * 0.1);
    }
    stray.release(0.76); // stray release while already up: ignored
    stray.press(0.80);
    checkNear(stray.duty(0.85), 0.5, 0.002, "a stray release does not end the accepted press early");

    // A backwards timestamp starts a fresh timeline instead of mixing old edges into it.
    aa::wave::Controller roll;
    for (int i = 0; i < 6; ++i) {
        roll.press(0.1 + i * 0.1);
        roll.release(0.15 + i * 0.1);
    }
    roll.press(0.2); // timestamp rolled back: accepted as a fresh timeline
    checkNear(roll.duty(0.21), 0.1, 0.001, "a rolled-back press starts a fresh timeline");

    // Calling step twice for the same game tick must not count the tick twice.
    aa::wave::Controller twice, once;
    bool downT = true, downO = true;
    int pressesT = 0, releasesT = 0, pressesO = 0, releasesO = 0;
    for (int i = 0; i < 35; ++i) {
        twice.press(0.1 + i * 0.1);
        twice.release(0.15 + i * 0.1);
        once.press(0.1 + i * 0.1);
        once.release(0.15 + i * 0.1);
    }
    double t = 0.85;
    for (unsigned tick = 100; tick < 410; ++tick, t += 1.0 / 240.0) {
        int a = twice.step(tick, t, 30.0, downT);
        if (a) downT = a > 0;
        if (a > 0) ++pressesT;
        if (a < 0) ++releasesT;
        int dup = twice.step(tick, t, 30.0, downT);
        check(dup == 0, "a repeated call for the same tick emits no click");
        int b = once.step(tick, t, 30.0, downO);
        if (b) downO = b > 0;
        if (b > 0) ++pressesO;
        if (b < 0) ++releasesO;
    }
    check(pressesT == pressesO && releasesT == releasesO, "duplicate tick calls keep the same steady pulse train");
    checkNear(static_cast<double>(pressesT), 10.0, 2.0, "the doubled-call pulse train still runs at Wave CPS");
}

void testSteadyFlightSizesAndGravity() {
    for (double gain : {1.0, 1.7}) {
        for (double up : {1.0, -1.0}) {
            for (double u : {0.3, 0.4, 0.5, 0.6, 0.7, 0.8}) {
                auto ev = taps(0.1, 4.0, 0.1, [u](double) { return u; });
                Run n = runNew(ev, 4.0, 15.0, 240.0, gain, up);
                double want = gain * (2.0 * u - 1.0) * up;
                checkNear(n.slope(2.5, 3.8), want, 0.03 * gain, "steered wave holds the requested slope for its size and gravity");
                checkNear(n.slope(2.5, 3.9), want, 0.02 * gain, "steered wave stays accurate over whole pulse cycles");
                check(n.handedBack == 0 && n.active, "steady steering never hands back");
            }
        }
    }
    // Wave CPS and tick rate: the requested slope does not depend on pulse period or tick rate.
    auto ev = taps(0.1, 4.5, 0.1, [](double) { return 0.7; });
    for (double cps : {8.0, 15.0, 30.0, 60.0}) {
        Run n = runNew(ev, 4.5, cps, 240.0, 1.7, 1.0);
        checkNear(n.slope(1.2, 4.0), 1.7 * 0.4, 0.045, "the steered slope is the same at any Wave CPS");
        check(n.handedBack == 0, "no hand-back at any Wave CPS");
    }
    Run a = runNew(ev, 4.0, 15.0, 240.0, 1.0, 1.0);
    Run b = runNew(ev, 4.0, 15.0, 480.0, 1.0, 1.0);
    checkNear(a.slope(2.0, 3.8), 0.4, 0.03, "the wave follows the hold share at 240 ticks a second");
    checkNear(b.slope(2.0, 3.8, 480.0), 0.4, 0.03, "...and at 480 ticks a second (physics bypass)");
    // 60 cps steering at Wave CPS 60: four ticks per pulse still averages exactly.
    auto fast = taps(0.1, 3.2, 1.0 / 60.0, [](double) { return 0.7; });
    Run f = runNew(fast, 3.2, 60.0);
    checkNear(f.slope(1.5, 3.1), 0.4, 0.04, "60 cps taps steer accurately at Wave CPS 60");
}

void testResponseAndRapidChanges() {
    for (auto [u, want] : {std::pair{0.7, 0.4}, {0.3, -0.4}}) {
        auto ev = taps(0.1, 4.0, 0.1, [u](double t) { return t < 1.0 ? 0.5 : u; });
        Run n = runNew(ev, 4.0);
        double s = n.slope(2.5, 3.8);
        checkNear(s, want, 0.03, "the steered wave settles on the requested slope after a change");
        check(std::fabs(n.lag(1.0, s)) * 1000.0 < 160.0, "the steered wave follows a change within 0.16 s");
        check(n.handedBack == 0, "no hand-back during that steering");
    }
    auto small = taps(0.1, 4.0, 0.1, [](double t) { return t < 1.0 ? 0.5 : 0.55; });
    checkNear(runNew(small, 4.0).slope(2.5, 3.8), 0.1, 0.03, "a 5% longer hold gives a 0.1 climb");

    auto duty = [](double t) {
        int i = static_cast<int>(std::lround((t - 0.1) / 0.1));
        return (i / 3) % 2 == 0 ? 0.8 : 0.2;
    };
    auto ev = taps(0.1, 4.0, 0.1, duty);
    Run n = runNew(ev, 4.0);
    int followed = 0;
    for (int k = 1; k <= 8; ++k) {
        double a = 0.2 + 0.3 * k, b = a + 0.3;
        double sn = n.slope(a, b);
        double want = k % 2 == 0 ? 0.6 : -0.6;
        if ((sn > 0.25 && want > 0) || (sn < -0.25 && want < 0)) ++followed;
    }
    check(followed == 8, "the steered wave follows rapid changes up and down");

    // A change to a held state mid-pulse must settle without a lasting average bias.
    auto stepChange = taps(0.1, 4.0, 0.05, [](double t) { return t < 1.0 ? 0.5 : 0.8; });
    Run stepped = runNew(stepChange, 4.0, 8.0);
    checkNear(stepped.slope(2.2, 3.9), 0.6, 0.035, "a fast change to 80% holds settles at 0.6 slope at Wave CPS 8");
}

void testFullRangeAndHandBack() {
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
    check(h.handedBack == 1 && !h.active, "relaxing the finger hands back once, when the full climb is reached");
    check(h.slope(1.5, 1.6) > 0.15 && h.slope(1.5, 1.6) < 0.9, "the climb builds smoothly instead of jumping");
    check(h.slope(1.65, 1.8) > 0.9, "the full climb is reached about 0.1 s into the hold");

    Run r = runNew(released, 3.5);
    checkNear(r.slope(1.9, 3.3), -1.0, 0.03, "letting go falls at the full wave angle");
    check(r.handedBack == 1 && !r.active, "letting go hands back once");
    check(r.slope(1.5, 1.6) < -0.15 && r.slope(1.5, 1.6) > -0.9, "the fall builds smoothly instead of jumping");

    // Flipped gravity: full hold climbs at the full flipped (negative screen) slope.
    Run f = runNew(held, 3.5, 15.0, 240.0, 1.7, -1.0);
    checkNear(f.slope(1.9, 3.3), -1.7, 0.05, "full hold with flipped gravity goes to the full mini angle downward");
    check(f.handedBack == 1, "flipped gravity also hands back once at full hold");

    // Idle is false while tapping and true after the finger rests in one state.
    aa::wave::Controller ctl;
    for (int i = 0; i < 6; ++i) {
        ctl.press(0.1 + i * 0.1);
        ctl.release(0.15 + i * 0.1);
    }
    check(!ctl.idle(0.65 + 0.001, 0.0667), "still steering right after a click");
    check(ctl.idle(0.65 + 0.24 + 0.001, 0.0667), "a finger resting in one state hands back");
    check(!ctl.idle(0.75, 0.0667), "a hand-back waits for the pulse to settle");
}

void testTickRollbackAndLag() {
    auto runRollback = [](bool releaseBeforeRollback) {
        aa::wave::Controller ctl;
        for (int i = 0; i < 9; ++i) {
            double t = 0.1 + i * 0.1;
            ctl.press(t);
            ctl.release(t + 0.05);
        }
        double const t = 1.0;
        bool down = true;
        auto apply = [&](int action) {
            if (action > 0) down = true;
            else if (action < 0) down = false;
            return action;
        };
        apply(ctl.step(100, t, 30.0, down)); // takeover
        if (releaseBeforeRollback) {
            for (unsigned tick = 101; tick <= 116; ++tick) apply(ctl.step(tick, t, 30.0, down));
        } else {
            apply(ctl.step(1060, t, 30.0, down)); // move forward
        }
        std::vector<unsigned> presses, releases;
        int first = apply(ctl.step(10, t, 30.0, down)); // tick moves back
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
    runRollback(false);
    runRollback(true);

    // A long forward jump (lag) re-anchors without a burst.
    aa::wave::Controller ctl;
    for (int i = 0; i < 9; ++i) {
        ctl.press(0.1 + i * 0.1);
        ctl.release(0.15 + i * 0.1);
    }
    bool down = true;
    ctl.step(100, 1.0, 30.0, down);
    std::vector<unsigned> presses;
    for (unsigned tick : {101u, 102u, 1000u, 1001u, 1030u, 1060u, 1090u, 1120u}) {
        int action = ctl.step(tick, 1.0, 30.0, down);
        if (action) down = action > 0;
        if (action > 0) presses.push_back(tick);
    }
    for (size_t i = 1; i < presses.size(); ++i) {
        check(presses[i] - presses[i - 1] >= 15, "after a long tick jump, pulses keep a safe gap instead of bursting");
    }
}

void testEdgeBufferWrapAndRepeatability() {
    for (double userCps : {30.0, 45.0, 60.0}) {
        for (double hold : {0.3, 0.7}) {
            auto ev = taps(0.1, 4.0, 1.0 / userCps, [hold](double) { return hold; });
            auto [low, high] = liveDutyRange<aa::wave::Controller>(ev, 1.0, 3.8);
            checkNear((low + high) * 0.5, hold, 0.01, "long tap histories keep reading the hold share after the edge buffer wraps");
            check(high - low <= 0.02, "long tap histories do not ripple after the edge buffer wraps");
        }
    }
    auto ev = taps(0.1, 4.0, 0.1, [](double t) { return t < 1.0 ? 0.5 : 0.7; });
    Run a = runNew(ev, 4.0);
    Run b = runNew(ev, 4.0);
    check(a.y == b.y, "the same clicks fly the same path every time");
    Run g1 = runNew(ev, 4.0, 15.0, 240.0, 1.7, -1.0);
    Run g2 = runNew(ev, 4.0, 15.0, 240.0, 1.7, -1.0);
    check(g1.y == g2.y, "the same clicks are repeatable for a mini wave with flipped gravity");
}

void testFrameQuantization() {
    for (double fps : {60.0, 90.0, 120.0, 144.0, 240.0}) {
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
        double want = 2.0 * (down / 2.3) - 1.0;
        Run n = runNew(ev, 4.0);
        checkNear(n.slope(2.0, 3.8), want, 0.04, "the wave follows the hold share the phone saw, at any frame rate");
        check(n.handedBack == 0, "no hand-back during steady taps at any frame rate");
    }
}

void testMotionTelemetry() {
    aa::wave::Controller ctl;
    double y = 0.0;
    double const gain = 1.7, up = -1.0, duty = 0.7;
    for (unsigned tick = 0; tick < 480; ++tick) {
        bool down = (tick % 10) < 7;
        y += (down ? 1.0 : -1.0) * gain * up;
        ctl.observeMotion(static_cast<double>(tick + 1), y, up, down, gain);
    }
    check(ctl.hasMotion(), "motion telemetry has samples");
    checkNear(ctl.observedGain(), gain, 0.25, "motion telemetry learns the wave size gain");
    checkNear(ctl.observedScreenSlope(), gain * (2.0 * duty - 1.0) * up, 0.08, "motion telemetry measures the real screen slope");
    checkNear(ctl.observedNormalizedSlope(), 2.0 * duty - 1.0, 0.05, "motion telemetry normalizes the slope by the size gain");
    // A size or gravity change starts a fresh motion window instead of mixing old readings.
    unsigned tick = 480;
    for (int i = 0; i < 96; ++i, ++tick) {
        bool down = (tick % 10) < 7;
        y += (down ? 1.0 : -1.0) * 1.0 * 1.0;
        ctl.observeMotion(static_cast<double>(tick + 1), y, 1.0, down, 1.0);
    }
    checkNear(ctl.observedGain(), 1.0, 0.25, "motion telemetry follows a new gravity direction and size gain");
    checkNear(ctl.observedNormalizedSlope(), 2.0 * duty - 1.0, 0.05, "normalized slope is clean after a gravity flip");

    // A slow wave averages a whole pulse, not a fixed 48-tick slice.
    aa::wave::Controller slow;
    slow.press(0.0);
    slow.release(0.25);
    slow.step(0, 0.0, 120.0, true);
    check(slow.motionWindowTicks >= 120, "motion telemetry window covers a whole low-CPS pulse");

    ctl.reset();
    check(!ctl.hasMotion(), "reset clears motion telemetry");
}

} // namespace

int main() {
    testHighTapRateDuty();
    testRateChangesAndJitter();
    testDuplicateAndStrayInput();
    testSteadyFlightSizesAndGravity();
    testResponseAndRapidChanges();
    testFullRangeAndHandBack();
    testTickRollbackAndLag();
    testEdgeBufferWrapAndRepeatability();
    testFrameQuantization();
    testMotionTelemetry();

    if (g_failed) {
        std::printf("wave_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("wave_test: ok\n");
    return 0;
}
