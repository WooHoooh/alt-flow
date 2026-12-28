// Checks and simulated flight results for Ship Assist 2.0 (src/ship_assist.hpp),
// compared with the previous aa::Leveler.
//
//     g++ -std=c++20 -Wall -Wextra -Werror tests/ship_test.cpp -o /tmp/ship_test && /tmp/ship_test
//
// The simulator follows the measured Geometry Dash ship step:
//   accel in vy units: hold 0.108 / 0.086, release -0.103 / -0.069 at 240 ticks/s
//   y += 0.225 * vy after updating vy; mini ship has its own constants
//   input commands take effect after a couple of ticks.
// All assertions use tolerances wide enough for tick quantisation and the 20-45 CPS
// minimum click dwell; the printed numbers are the measured comparison.

#include "../src/assist.hpp"
#include "../src/ship_assist.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr double kYScale = 0.225;
constexpr double kAccelSwitchVy = 1.9163980484008789;

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("ship_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

struct ShipParams {
    double holdStrong = 0.108;
    double holdWeak = 0.086;
    double releaseStrong = -0.103;
    double releaseWeak = -0.069;
    double vyMax = 8.0;
    double vyMin = -6.4;
    double switchVy = kAccelSwitchVy;

    static ShipParams normal() { return ShipParams{}; }
    static ShipParams mini() {
        ShipParams p;
        p.holdStrong = 0.127;
        p.holdWeak = 0.101;
        p.releaseStrong = -0.122;
        p.releaseWeak = -0.081;
        p.vyMax = 9.412;
        p.vyMin = -7.529;
        return p;
    }
};

struct SimConfig {
    double tps = 240.0;
    double periodTicks = 12.0; // 20 CPS by default
    bool mini = false;
    double up = 1.0;
    double startY = 0.0;
    double startVy = 0.0; // screen y units per tick
    bool initialDown = true;
    int latency = 2;
    bool branchPhysics = false; // use the measured strong/weak acceleration branches
};

struct Metrics {
    std::vector<double> y;
    std::vector<double> drift;
    std::vector<int> actions;
    double maxAbsDrift = 0.0;
    double finalAbsMax = 0.0;
    double settleSeconds = -1.0;
    double steadyRms = 0.0;
    int presses = 0;
    int releases = 0;
    int toggles = 0;
    int minPressedTicks = 1 << 20;
    int minReleasedTicks = 1 << 20;
    double maxPressedTicks = 0.0;
    double maxReleasedTicks = 0.0;
    int invalidActions = 0;
};

// Simulated ship for fair old-vs-new runs.
struct Sim {
    SimConfig cfg;
    ShipParams params;
    double y = 0.0;
    double v = 0.0; // screen y units per tick
    bool button = false;
    std::deque<bool> pending;

    explicit Sim(SimConfig c) : cfg(c) {
        params = cfg.mini ? ShipParams::mini() : ShipParams::normal();
        y = cfg.startY;
        v = cfg.startVy;
        button = cfg.initialDown;
        if (cfg.latency > 0) pending.assign(static_cast<size_t>(cfg.latency), cfg.initialDown);
    }

    void tick() {
        bool effective = button;
        if (cfg.latency > 0) {
            effective = pending.front();
            pending.pop_front();
            pending.push_back(button);
        }
        const double up = cfg.up;
        const double tpsScale = 240.0 / cfg.tps;
        double along = v * up; // press-positive position velocity, screen units per tick
        double aVy = 0.0;
        if (cfg.branchPhysics) {
            const double vyAlong = (along / kYScale) / tpsScale; // player-frame vy in 240-tps units
            const double s = up < 0.0 ? -params.switchVy : params.switchVy;
            if (effective) aVy = vyAlong <= s ? params.holdStrong : params.holdWeak;
            else aVy = vyAlong > s ? params.releaseStrong : params.releaseWeak;
        } else {
            aVy = effective ? params.holdStrong : params.releaseStrong;
        }
        along += aVy * kYScale * tpsScale * tpsScale;
        const double capUp = params.vyMax * kYScale * tpsScale;
        const double capDown = params.vyMin * kYScale * tpsScale;
        along = std::clamp(along, capDown, capUp);
        v = up * along;
        y += v;
    }
};

Metrics finishMetrics(std::vector<double> const& y, std::vector<int> const& actions, SimConfig const& cfg, double seconds) {
    Metrics out;
    out.y = y;
    out.actions = actions;
    out.drift.resize(y.size());
    for (size_t i = 0; i < y.size(); ++i) {
        out.drift[i] = y[i] - cfg.startY;
        out.maxAbsDrift = std::max(out.maxAbsDrift, std::fabs(out.drift[i]));
    }
    // Settle: last tick outside a small band around the target (in screen units).
    constexpr double band = 0.80;
    int lastOutside = -1;
    for (size_t i = 0; i < y.size(); ++i) {
        if (std::fabs(out.drift[i]) > band) lastOutside = static_cast<int>(i);
    }
    out.settleSeconds = lastOutside < 0 ? 0.0 : (lastOutside + 1) / cfg.tps;
    const size_t tail = y.size() > static_cast<size_t>(cfg.tps * 0.5) ? y.size() - static_cast<size_t>(cfg.tps * 0.5) : 0;
    double sum = 0.0;
    for (size_t i = tail; i < y.size(); ++i) {
        out.finalAbsMax = std::max(out.finalAbsMax, std::fabs(out.drift[i]));
        sum += out.drift[i] * out.drift[i];
    }
    out.steadyRms = y.size() > tail ? std::sqrt(sum / static_cast<double>(y.size() - tail)) : 0.0;

    bool state = cfg.initialDown;
    int stateTicks = 0;
    bool haveCompleteState = false; // the takeover click's age is not a controller dwell
    for (size_t i = 0; i < actions.size(); ++i) {
        int a = actions[i];
        if (a != 0) {
            const bool was = state;
            if (a > 0) {
                if (state) ++out.invalidActions;
                state = true;
                ++out.presses;
            } else {
                if (!state) ++out.invalidActions;
                state = false;
                ++out.releases;
            }
            ++out.toggles;
            if (haveCompleteState) {
                if (was) {
                    out.minPressedTicks = std::min(out.minPressedTicks, stateTicks);
                    out.maxPressedTicks = std::max(out.maxPressedTicks, static_cast<double>(stateTicks));
                } else {
                    out.minReleasedTicks = std::min(out.minReleasedTicks, stateTicks);
                    out.maxReleasedTicks = std::max(out.maxReleasedTicks, static_cast<double>(stateTicks));
                }
            }
            haveCompleteState = true;
            stateTicks = 0;
        }
        ++stateTicks;
    }
    (void)seconds;
    return out;
}

Metrics runNew(SimConfig cfg, double seconds, bool passVelocity = false) {
    Sim sim(cfg);
    aa::ship::Controller ctl;
    ctl.start(sim.y, cfg.up, cfg.periodTicks, cfg.tps, cfg.mini, cfg.initialDown, static_cast<double>(cfg.latency));
    std::vector<double> ys;
    std::vector<int> actions;
    const int ticks = static_cast<int>(std::lround(seconds * cfg.tps));
    for (int i = 0; i < ticks; ++i) {
        // The game state observed before this tick's physics step.
        double vyArg = passVelocity ? sim.v : std::numeric_limits<double>::quiet_NaN();
        int action = ctl.step(sim.y, vyArg, cfg.up, cfg.periodTicks, cfg.tps, cfg.mini);
        actions.push_back(action);
        if (action > 0) sim.button = true;
        else if (action < 0) sim.button = false;
        if (sim.button != ctl.held()) ++g_failed;
        ys.push_back(sim.y);
        sim.tick();
    }
    return finishMetrics(ys, actions, cfg, seconds);
}

// Exact old main.cpp behaviour: g_level.start(y); g_level.change(true); then every tick
// g_level.held = g_down; stepHold(y, up, 10.0, period/2).
Metrics runOld(SimConfig cfg, double seconds) {
    Sim sim(cfg);
    aa::Leveler level;
    level.start(sim.y);
    level.change(true);
    int gDown = cfg.initialDown ? 1 : 0;
    const int half = std::max(1, static_cast<int>(std::lround(cfg.periodTicks / 2.0)));
    std::vector<double> ys;
    std::vector<int> actions;
    const int ticks = static_cast<int>(std::lround(seconds * cfg.tps));
    for (int i = 0; i < ticks; ++i) {
        level.held = gDown != 0;
        int action = level.stepHold(sim.y, cfg.up, 10.0, half);
        actions.push_back(action);
        if (action > 0) {
            gDown = 1;
            sim.button = true;
        } else if (action < 0) {
            gDown = 0;
            sim.button = false;
        }
        ys.push_back(sim.y);
        sim.tick();
    }
    return finishMetrics(ys, actions, cfg, seconds);
}

void report(char const* label, Metrics const& m) {
    std::printf("  %-26s settle %5.3fs  max %.2f  final %.2f  rms %.2f  press %d/%d  toggles %d\n",
                label, m.settleSeconds, m.maxAbsDrift, m.finalAbsMax, m.steadyRms, m.presses, m.releases, m.toggles);
}

// 1. Takeover at rest and while moving: the new controller must settle quickly and with
// much less excursion than the old fixed-lookahead leveler.
void testSettleAndTransition() {
    std::printf("ship_test: settle and transition comparison\n");

    SimConfig rest;
    rest.startVy = 0.0;
    Metrics oldRest = runOld(rest, 4.0);
    Metrics newRest = runNew(rest, 4.0);
    report("old rest", oldRest);
    report("new rest", newRest);
    check(newRest.settleSeconds >= 0.0 && newRest.settleSeconds < 0.55, "new controller settles from rest within 0.55 s");
    check(newRest.maxAbsDrift < 1.6, "new controller stays close to the target from rest");
    check(newRest.finalAbsMax < 0.80, "new controller holds the target in steady flight from rest");
    check(newRest.settleSeconds <= oldRest.settleSeconds + 0.05, "new rest settle is no slower than old");

    SimConfig climbing;
    climbing.startVy = 1.25; // fast climb at takeover
    climbing.initialDown = true;
    Metrics oldClimb = runOld(climbing, 4.0);
    Metrics newClimb = runNew(climbing, 4.0);
    report("old fast climb", oldClimb);
    report("new fast climb", newClimb);
    check(newClimb.settleSeconds >= 0.0 && newClimb.settleSeconds < 0.85, "new controller settles a fast climb within 0.85 s");
    check(newClimb.maxAbsDrift < oldClimb.maxAbsDrift * 0.75, "new controller cuts overshoot on a fast climb by at least 25%");
    check(newClimb.finalAbsMax < 0.80, "new controller holds the target after a fast climb");

    SimConfig falling;
    falling.startVy = -1.05; // fast fall at takeover
    falling.initialDown = false;
    Metrics oldFall = runOld(falling, 4.0);
    Metrics newFall = runNew(falling, 4.0);
    report("old fast fall", oldFall);
    report("new fast fall", newFall);
    check(newFall.settleSeconds >= 0.0 && newFall.settleSeconds < 0.90, "new controller settles a fast fall within 0.90 s");
    check(newFall.maxAbsDrift < oldFall.maxAbsDrift, "new controller reduces fall overshoot");
    check(newFall.finalAbsMax < 0.80, "new controller holds the target after a fast fall");

    // A more modest initial velocity, like a player entering a ship part with a few taps.
    SimConfig modest;
    modest.startVy = 0.45;
    Metrics oldModest = runOld(modest, 4.0);
    Metrics newModest = runNew(modest, 4.0);
    report("old modest climb", oldModest);
    report("new modest climb", newModest);
    check(newModest.settleSeconds >= 0.0 && newModest.settleSeconds < 0.55, "new controller settles a modest climb within 0.55 s");
    check(newModest.maxAbsDrift <= oldModest.maxAbsDrift + 0.10, "new controller does not overshoot more on a modest climb");
}

// 2. Upside-down gravity, mini ship, and changing size.
void testOrientationsAndSize() {
    SimConfig upside;
    upside.up = -1.0;
    upside.startVy = -0.9; // pressing moves down on screen; this is a climb in the press frame
    upside.initialDown = true;
    Metrics newUp = runNew(upside, 4.0);
    report("new upside-down", newUp);
    check(newUp.settleSeconds >= 0.0 && newUp.settleSeconds < 0.85, "upside-down ship settles within 0.85 s");
    check(newUp.finalAbsMax < 0.80, "upside-down ship holds the target");
    check(newUp.invalidActions == 0, "upside-down output actions match the button state");

    SimConfig mini;
    mini.mini = true;
    mini.startVy = 1.35;
    mini.initialDown = true;
    Metrics oldMini = runOld(mini, 4.0);
    Metrics newMini = runNew(mini, 4.0);
    report("old mini climb", oldMini);
    report("new mini climb", newMini);
    check(newMini.settleSeconds >= 0.0 && newMini.settleSeconds < 0.80, "mini ship settles within 0.80 s");
    check(newMini.maxAbsDrift < oldMini.maxAbsDrift * 0.80, "mini ship cuts overshoot");
    check(newMini.finalAbsMax < 0.80, "mini ship holds the target");

    SimConfig miniFall;
    miniFall.mini = true;
    miniFall.startVy = -1.15;
    miniFall.initialDown = false;
    Metrics newMiniFall = runNew(miniFall, 4.0);
    report("new mini fall", newMiniFall);
    check(newMiniFall.settleSeconds >= 0.0 && newMiniFall.settleSeconds < 0.90, "mini ship settles a fall within 0.90 s");
    check(newMiniFall.finalAbsMax < 0.80, "mini ship holds the target after a fall");
}

// 3. Two controllers are independent (dual mode uses one instance per player).
void testIndependentDual() {
    aa::ship::Controller a, b;
    a.start(100.0, 1.0, 12.0, 240.0, false, true, 2.0);
    b.start(500.0, -1.0, 16.0, 240.0, true, false, 2.0);
    check(a.targetY() == 100.0 && b.targetY() == 500.0, "two controllers keep separate targets");
    check(a.held() && !b.held(), "two controllers keep separate button states");
    double ay = 100.0, av = 0.6;
    double by = 500.0, bv = -0.4;
    bool adown = true, bdown = false;
    bool anyCross = false;
    for (int t = 0; t < 960; ++t) {
        int aaAction = a.step(ay, std::numeric_limits<double>::quiet_NaN(), 1.0, 12.0, 240.0, false);
        int bbAction = b.step(by, std::numeric_limits<double>::quiet_NaN(), -1.0, 16.0, 240.0, true);
        if (aaAction > 0) adown = true;
        else if (aaAction < 0) adown = false;
        if (bbAction > 0) bdown = true;
        else if (bbAction < 0) bdown = false;
        check(aaAction == 0 || a.held() == (aaAction > 0), "first controller action matches its own state");
        check(bbAction == 0 || b.held() == (bbAction > 0), "second controller action matches its own state");
        av += adown ? 0.0243 : -0.023175;
        av = std::clamp(av, -1.44, 1.8);
        ay += av;
        bv += bdown ? -0.028575 : 0.02745; // up = -1
        bv = std::clamp(bv, -2.118, 1.694);
        by += bv;
        if (std::fabs(ay - 100.0) < 40.0 && std::fabs(by - 500.0) < 40.0) anyCross = true;
    }
    check(anyCross, "independent dual controllers both make progress to their own targets");
    check(std::fabs(a.drift(ay)) < 1.2, "first dual controller settles on its target");
    check(std::fabs(b.drift(by)) < 1.2, "second dual controller settles on its target");
    check(a.targetY() == 100.0 && b.targetY() == 500.0, "dual controllers do not alter each other's targets");
}

// 4. Click cadence: every press and release lasts at least half the click period, and
// the resulting press rate never exceeds the configured CPS by a machine-gun burst.
void testCadence() {
    for (double cps : {8.0, 15.0, 20.0, 45.0}) {
        SimConfig cfg;
        cfg.periodTicks = 240.0 / cps;
        cfg.startVy = 0.7;
        cfg.initialDown = true;
        Metrics m = runNew(cfg, 3.0);
        const int half = std::max(1, static_cast<int>(std::lround(cfg.periodTicks * 0.5)));
        char buf[160];
        std::snprintf(buf, sizeof buf, "CPS %.0f: shortest press %d ticks >= %d", cps, m.minPressedTicks, half);
        check(m.minPressedTicks >= half, buf);
        std::snprintf(buf, sizeof buf, "CPS %.0f: shortest release %d ticks >= %d", cps, m.minReleasedTicks, half);
        check(m.minReleasedTicks >= half, buf);
        const double pressesPerSecond = m.presses / 3.0;
        check(pressesPerSecond <= cps * 1.12 + 1.0, "press rate stays close to the configured CPS");
        check(m.invalidActions == 0, "cadence actions always toggle the button in the right direction");
        check(m.toggles >= 6, "the controller actually clicks while holding height");
    }
}

// 5. Teleports/portals re-anchor the target, gravity flip re-adapts, and no state bursts.
void testTeleportAndGravityFlip() {
    SimConfig cfg;
    cfg.startVy = 0.5;
    Sim sim(cfg);
    aa::ship::Controller ctl;
    ctl.start(sim.y, 1.0, 12.0, 240.0, false, true, 2.0);
    for (int i = 0; i < 240; ++i) {
        int a = ctl.step(sim.y, std::numeric_limits<double>::quiet_NaN(), 1.0, 12.0, 240.0, false);
        if (a > 0) sim.button = true;
        else if (a < 0) sim.button = false;
        sim.tick();
    }
    sim.y += 160.0; // portal/teleport jump
    const double jumpedTo = sim.y;
    sim.v = 0.0;
    sim.button = true;
    ctl.step(sim.y, std::numeric_limits<double>::quiet_NaN(), 1.0, 12.0, 240.0, false);
    check(std::fabs(ctl.targetY() - jumpedTo) < 0.01, "teleport re-anchors the target at the new height");
    check(std::fabs(ctl.drift(sim.y)) < 0.01, "drift is zero right after a teleport re-anchor");
    int bad = 0;
    for (int i = 0; i < 360; ++i) {
        int a = ctl.step(sim.y, std::numeric_limits<double>::quiet_NaN(), 1.0, 12.0, 240.0, false);
        if (a > 0) sim.button = true;
        else if (a < 0) sim.button = false;
        sim.tick();
        if (std::fabs(ctl.drift(sim.y)) > 2.0) ++bad;
    }
    check(bad == 0, "ship stays near the new target after a teleport re-anchor");

    // Gravity flip while flying: target stays the same screen height and the controller
    // turns the correct way in the new press frame.
    SimConfig flipCfg;
    flipCfg.startVy = 0.0;
    Sim flip(flipCfg);
    aa::ship::Controller flipCtl;
    flipCtl.start(flip.y, 1.0, 12.0, 240.0, false, true, 2.0);
    for (int i = 0; i < 240; ++i) {
        int a = flipCtl.step(flip.y, std::numeric_limits<double>::quiet_NaN(), 1.0, 12.0, 240.0, false);
        if (a > 0) flip.button = true;
        else if (a < 0) flip.button = false;
        flip.tick();
    }
    // Flip gravity (the ship keeps its screen position; press now pulls the other way).
    flipCfg.up = -1.0;
    flip.cfg.up = -1.0;
    int badFlip = 0;
    for (int i = 0; i < 480; ++i) {
        int a = flipCtl.step(flip.y, std::numeric_limits<double>::quiet_NaN(), -1.0, 12.0, 240.0, false);
        if (a > 0) flip.button = true;
        else if (a < 0) flip.button = false;
        flip.tick();
        if (i > 180 && std::fabs(flipCtl.drift(flip.y)) > 1.5) ++badFlip;
    }
    check(badFlip == 0, "upside-down gravity flip settles back on the same height");
}

// 6. Other tick rates and the measured strong/weak acceleration branches.
void testRatesAndBranchPhysics() {
    for (double tps : {120.0, 240.0, 480.0}) {
        SimConfig cfg;
        cfg.tps = tps;
        cfg.periodTicks = tps / 20.0; // still 20 clicks per real second
        cfg.startVy = 0.9 * (240.0 / tps); // same physical speed, scaled per tick
        cfg.latency = 2;
        Metrics m = runNew(cfg, 4.0);
        char buf[160];
        std::snprintf(buf, sizeof buf, "tps %.0f settles within 1.0 s", tps);
        check(m.settleSeconds >= 0.0 && m.settleSeconds < 1.0, buf);
        check(m.finalAbsMax < 0.90, "holds height at another tick rate");
    }

    SimConfig branch;
    branch.branchPhysics = true;
    branch.startVy = 1.0;
    branch.initialDown = true;
    Metrics oldBranch = runOld(branch, 4.0);
    Metrics newBranch = runNew(branch, 4.0);
    report("old branch physics", oldBranch);
    report("new branch physics", newBranch);
    check(newBranch.settleSeconds >= 0.0 && newBranch.settleSeconds < 0.90, "measured strong/weak branch physics settles within 0.90 s");
    check(newBranch.maxAbsDrift < oldBranch.maxAbsDrift, "branch physics overshoot is lower than old");
    check(newBranch.finalAbsMax < 0.90, "branch physics holds the target");
}

// 7. Explicit velocity input produces the same good behaviour as measured position
// deltas, and starting released does not send an invalid double action.
void testVelocityInputAndStartState() {
    SimConfig cfg;
    cfg.startVy = 0.8;
    cfg.initialDown = false;
    Metrics measured = runNew(cfg, 3.0, false);
    Metrics passed = runNew(cfg, 3.0, true);
    check(measured.invalidActions == 0 && passed.invalidActions == 0, "starting released produces valid actions");
    check(measured.settleSeconds < 0.85 && passed.settleSeconds < 0.85, "both measured and passed velocity settle quickly");
    check(measured.finalAbsMax < 0.80 && passed.finalAbsMax < 0.80, "both velocity modes hold the target");

    // First step must press when starting released and below target.
    aa::ship::Controller ctl;
    ctl.start(0.0, 1.0, 12.0, 240.0, false, false, 0.0);
    int a = ctl.step(0.0, 0.0, 1.0, 12.0, 240.0, false);
    check(a == 1, "starting released presses when the ship is at or below the target");
    check(ctl.held(), "the controller remembers the first press");

    // A second identical call must not press again.
    a = ctl.step(0.0, 0.0, 1.0, 12.0, 240.0, false);
    check(a == 0, "duplicate press is not emitted");

    // Reset clears target and state.
    ctl.reset();
    check(!ctl.valid(), "reset clears the valid state");
    check(ctl.step(10.0, 0.0, 1.0, 12.0, 240.0, false) == 0, "step before start is safe");
}

void testTpsTransition() {
    // A tick-rate change in the middle of flight must rescale the learned velocity, not
    // turn it into a permanently wrong speed or an invalid click sequence.
    SimConfig cfg;
    cfg.startVy = 0.9;
    cfg.initialDown = true;
    cfg.latency = 2;
    Sim sim(cfg);
    aa::ship::Controller ctl;
    ctl.start(sim.y, cfg.up, cfg.periodTicks, cfg.tps, cfg.mini, cfg.initialDown, static_cast<double>(cfg.latency));
    bool button = cfg.initialDown;
    int invalid = 0;
    for (int i = 0; i < 240; ++i) {
        int a = ctl.step(sim.y, std::numeric_limits<double>::quiet_NaN(), cfg.up, cfg.periodTicks, cfg.tps, cfg.mini);
        if (a > 0) { if (button) ++invalid; button = true; }
        else if (a < 0) { if (!button) ++invalid; button = false; }
        sim.button = button;
        sim.tick();
    }
    cfg.tps = 480.0;
    cfg.periodTicks = 24.0; // same 20 real clicks per second
    sim.cfg = cfg;
    double lastWorst = 0.0;
    bool finiteAll = true;
    for (int i = 0; i < 960; ++i) {
        int a = ctl.step(sim.y, std::numeric_limits<double>::quiet_NaN(), cfg.up, cfg.periodTicks, cfg.tps, cfg.mini);
        if (a > 0) { if (button) ++invalid; button = true; }
        else if (a < 0) { if (!button) ++invalid; button = false; }
        sim.button = button;
        sim.tick();
        if (i >= 720) lastWorst = std::max(lastWorst, std::fabs(ctl.drift(sim.y)));
        finiteAll = finiteAll && std::isfinite(sim.y) && std::isfinite(ctl.drift(sim.y));
    }
    check(finiteAll, "tick-rate transition stays finite");
    check(invalid == 0, "tick-rate transition sends no duplicate or out-of-order actions");
    check(lastWorst < 1.5, "ship settles at the target after a tick-rate change");
}

void testDecelerationOnlyNoJumps() {
    // Even a large sudden velocity must not transport the ship or emit a burst of clicks:
    // the controller can only switch the button once per tick.
    SimConfig cfg;
    cfg.startVy = 2.5; // above normal ship cap, still a legal teleport-free initial state
    cfg.initialDown = true;
    Metrics m = runNew(cfg, 2.0);
    report("new very fast start", m);
    check(m.invalidActions == 0, "no duplicate or out-of-order actions in a fast start");
    check(m.toggles <= 2 * 2.0 * 20 + 4, "no click burst during a fast start");
}

} // namespace

int main() {
    testSettleAndTransition();
    testOrientationsAndSize();
    testIndependentDual();
    testCadence();
    testTeleportAndGravityFlip();
    testRatesAndBranchPhysics();
    testVelocityInputAndStartState();
    testDecelerationOnlyNoJumps();
    testTpsTransition();

    if (g_failed) {
        std::printf("ship_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("ship_test: ok\n");
    return 0;
}
