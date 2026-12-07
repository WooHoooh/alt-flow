#pragma once

// Game-independent half of Alt Flow, kept apart so tests/assist_test.cpp can check it.

#include <algorithm>
#include <cmath>

namespace aa {

// Watches your presses and releases (seconds) and decides when you are spamming. It also keeps
// the shape of your spam: how long you hold the button compared to how long between the presses.
struct Detector {
    double times[4] = {};
    int count = 0;
    double lastRelease = -1e9;
    double lastPress = -1e9;
    double avgHold = 0.0; // how long you hold the button, in seconds
    double avgGap = 0.0;  // how long between your presses, in seconds

    void press(double t) {
        if (lastPress > -1e8) {
            double gap = t - lastPress;
            if (gap > 0.0) avgGap = avgGap > 0.0 ? avgGap * .7 + gap * .3 : gap;
            if (lastRelease < lastPress) { // you never let go, so the button was down all along
                avgHold = avgHold > 0.0 ? avgHold * .7 + (t - lastPress) * .3 : t - lastPress;
            }
        }
        std::copy(times + 1, times + 4, times);
        times[3] = t;
        count = std::min(count + 1, 4);
        lastPress = t;
    }

    void release(double t) {
        if (lastPress > -1e8 && t > lastPress) {
            avgHold = avgHold > 0.0 ? avgHold * .7 + (t - lastPress) * .3 : t - lastPress;
        }
        lastRelease = t;
    }

    double last() const { return times[3]; }

    // presses per second over your last `n` presses (fewer if that's all there is, at least 2)
    double rate(int n = 4) const {
        int k = std::min(n, count);
        if (k < 2) return 0.0;
        double span = times[3] - times[4 - k];
        return span > 0.0 ? (k - 1) / span : 0.0;
    }

    // the last `presses` presses came at least `trigger` per second; only the recent ones count,
    // so a slow first click doesn't hold back the takeover
    bool spamming(double trigger, int presses) const {
        return count >= presses && rate(presses) >= trigger;
    }

    // Still spamming: you pressed or let go recently, judged by your own speed (1.5 of your
    // click intervals), so fast spam hands back fast. Never longer than the trigger speed allows.
    bool alive(double now, double trigger) const {
        if (count == 0) return false;
        double r = rate();
        double limit = 1.5 / trigger;
        double gap = r > 0.0 ? std::clamp(1.5 / r, 0.05, limit) : limit;
        return now - std::max(last(), lastRelease) <= gap;
    }

    // How much of each of your clicks you hold the button down: 0.5 is even spam, more than that
    // sends the wave up, less than that sends it down. It is your own shape, averaged out so the
    // assist stays steady.
    double holdFraction() const {
        if (avgGap <= 0.0) return .5;
        return std::clamp(avgHold / avgGap, .05, .95);
    }

    // How long you have been holding the button down, in seconds. Zero when you are not holding.
    double holdingFor(double now) const {
        if (lastPress < -1e8 || lastRelease > lastPress) return 0.0;
        return now - lastPress;
    }

    void reset() {
        count = 0;
        lastRelease = -1e9;
        lastPress = -1e9;
        avgHold = 0.0;
        avgGap = 0.0;
    }
};

// Steady press/release rhythm on the 240 tps tick grid.
struct Rhythm {
    double nextPress = 0.0;
    unsigned releaseAt = 0;
    bool held = false;
    double carry = 0.0; // what rounding the hold to whole ticks left over, paid back on the next clicks

    void start(unsigned tick) {
        nextPress = tick;
        held = false;
        carry = 0.0;
    }

    // +1 press, -1 release, 0 nothing, for this tick. `holdFraction` of each period is held,
    // always at least one tick pressed and one released so every click registers.
    // With `dither` the rounding error carries over, so the average hold is exact however few ticks a click has.
    int step(unsigned tick, double period, double holdFraction, bool dither = false) {
        if (held && tick >= releaseAt) {
            held = false;
            return -1;
        }
        if (!held && tick >= nextPress) {
            int whole = std::max(2, static_cast<int>(period));
            double want = period * holdFraction + (dither ? carry : 0.0);
            int hold = std::clamp(static_cast<int>(std::lround(want)), 1, whole - 1);
            if (dither) carry = std::clamp(want - hold, -1.0, 1.0);
            held = true;
            releaseAt = tick + hold;
            nextPress += period;
            if (nextPress <= tick) nextPress = tick + period; // fell behind (lag): don't burst to catch up
            return 1;
        }
        return 0;
    }
};

// Keeps a flying player at the height the assist took over at. Each tick it looks at where the
// player is heading and decides whether the button should be down, but never switches faster
// than the spam speed allows, so it still clicks like spam, just level.
struct Leveler {
    double target = 0.0;
    double lastY = 0.0;
    bool held = false;
    int sinceSwitch = 1 << 20;

    void start(double y) {
        target = lastY = y;
        held = false;
        sinceSwitch = 1 << 20;
    }

    // Shared bookkeeping; returns this tick's vertical speed. A big jump in height is a
    // teleport or portal, so the new height becomes the one to hold.
    double observe(double y) {
        double vy = y - lastY;
        lastY = y;
        if (std::abs(vy) > 40.0) {
            target = y;
            vy = 0.0;
        }
        ++sinceSwitch;
        return vy;
    }

    int change(bool want) {
        held = want;
        sinceSwitch = 0;
        return want ? 1 : -1;
    }

    // Ship, wave: hold while heading below the target. `up` is +1 when pressing moves the
    // player up on screen (normal gravity), -1 when flipped. `minTicks` = shortest press/release.
    int stepHold(double y, double up, double lookahead, int minTicks) {
        return stepHoldTo(y, up, target, lookahead, minTicks);
    }

    // The same, but holding a height you pick instead of the target.
    int stepHoldTo(double y, double up, double targetY, double lookahead, int minTicks) {
        double vy = observe(y);
        bool want = (targetY - (y + vy * lookahead)) * up > 0.0;
        if (want != held && sinceSwitch >= minTicks) return change(want);
        return 0;
    }

    // UFO: a short tap whenever it's heading below the target, at most one every `minGap` ticks.
    int stepTap(double y, double up, double lookahead, int minGap) {
        double vy = observe(y);
        if (held) return sinceSwitch >= 1 ? change(false) : 0;
        bool want = (target - (y + vy * lookahead)) * up > 0.0;
        return want && sinceSwitch >= minGap ? change(true) : 0;
    }

    // Swing: a tap flips gravity, so flip whenever it's moving away from the target.
    int stepFlip(double y, double deadzone, int minGap) {
        double vy = observe(y);
        if (held) return sinceSwitch >= 1 ? change(false) : 0;
        bool away = (y < target - deadzone && vy < 0.0) || (y > target + deadzone && vy > 0.0);
        return away && sinceSwitch >= minGap ? change(true) : 0;
    }
};

// The wave rig. A level wave's trail is a zigzag whose two sides are its climb and its fall, so the net
// of a click's hold and release is the trail it leaves. That net is the only thing steered here: it is
// solved from the wave's own measured k rather than from an angle that assumed one, so the trail is the
// angle the setting says on a normal wave and on a mini one alike.
constexpr double kHoldLow = .06;   // a click is never all press or all release: the trail would freeze
constexpr double kHoldHigh = .94;
constexpr double kMaxAngle = 55.0; // the steepest trail a setting can ask for, in degrees
constexpr double kEaseFrom = .6;   // how far along the room the lean starts easing off

// One wave spam. Your spam rate sets the click rate; the rig decides how much of each click is held.
//
// A path is a line to fly, measured from where the takeover began: level holds that height, Up and Down
// lean the trail by the angle you set until the wave has travelled the room it is given, and then it
// levels off. Because the room is a distance and not a timer, a climb ends in a plateau however long you
// keep tapping, and a level path never accumulates height between takeovers. There is nothing to reset
// and nothing to remember.
struct WaveRig {
    // what the path asks for
    double angle = 0.0; // the trail of a climb, in degrees (+ climbs, - falls)
    double room = 60.0; // how far a path may travel from the spawn, in world units

    // the click
    double holdFraction = .5; // how much of each click is held down
    unsigned releaseAt = 0;   // the tick the hold ends
    double nextPress = 0.0;   // the tick the next click starts
    bool held = false;
    double carry = 0.0;       // hold time left by rounding, paid back on the next clicks

    // what the wave is flying at
    double k = 1.0; // vertical speed per unit of run: 1 for a normal wave, more for a mini one
    double lastX = 0.0, lastY = 0.0;
    double y0 = 0.0; // the spawn: every path is measured from here
    int tilt = 0;    // +1 up, -1 down, 0 level

    void start(double x, double y, double angleNow, double roomNow) {
        angle = angleNow;
        room = std::max(1.0, roomNow);
        holdFraction = .5;
        releaseAt = 0;
        nextPress = 0.0;
        held = false;
        carry = 0.0;
        k = 1.0;
        lastX = x;
        lastY = y;
        y0 = y;
        tilt = 0;
    }

    // Learns k from how the wave actually moves. Sliding along a block or through a portal says nothing
    // about it, and pressing on purpose says nothing either: the trail is the wave itself.
    void observe(double x, double y) {
        double dx = x - lastX, dy = y - lastY;
        lastX = x;
        lastY = y;
        if (dx <= .01 || dx > 60.0) return; // a pause or a teleport
        double ady = std::abs(dy);
        if (ady > .3 * dx && ady < 4.0 * dx) k = std::clamp(k + (ady / dx - k) * .1, .35, 4.0);
    }

    // How far along the path it is: 0 at the spawn, 1 at the end of the room it was given.
    double progress(double up) const {
        double travelled = std::abs((lastY - y0) * up);
        return std::clamp(travelled / std::max(1.0, room), 0.0, 1.0);
    }

    // how much of a click to hold for a trail of slope `s` per unit of run (+ climbs, - falls)
    double holdFor(double s) const { return std::clamp(.5 + .5 * s / std::max(.2, k), kHoldLow, kHoldHigh); }

    // How steep the path is this tick, per unit of run, positive when it lifts the wave. The lean holds
    // all the way to the last stretch of the room and then fades to nothing, so the wave levels onto a
    // plateau instead of running off, and a level path asks for nothing at all.
    double ask(double up) const {
        if (tilt == 0) return 0.0;
        double leaned = std::tan(std::clamp(std::abs(angle), 2.0, kMaxAngle) * 3.14159265358979323846 / 180.0);
        double p = progress(up);
        double ease = p <= kEaseFrom ? 1.0 : std::clamp((1.0 - p) / (1.0 - kEaseFrom), 0.0, 1.0);
        return (tilt > 0 ? 1.0 : -1.0) * up * leaned * ease;
    }

    // What the path does this tick: `tilt` +1 climbing, -1 falling, 0 level; `up` +1 when holding lifts
    // the wave on screen, so a gravity-flipped run needs no special case. It also picks the hold for the
    // coming click, eased in so the trail never jerks.
    void steer(int tiltNow, double up) {
        tilt = tiltNow;
        double want = holdFor(ask(up));
        holdFraction = std::clamp(holdFraction + (want - holdFraction) * .3, kHoldLow, kHoldHigh);
    }

    // One tick of the click: +1 press, -1 release, 0 nothing. Every click runs press to release and is
    // finished before the next one starts, so a trail that changes shape never cuts a click in half.
    int step(unsigned tick, double period) {
        if (held && static_cast<long long>(tick) >= static_cast<long long>(releaseAt)) {
            held = false;
            return -1;
        }
        if (!held && static_cast<double>(tick) >= nextPress) {
            int whole = std::max(2, static_cast<int>(period));
            double want = period * holdFraction + carry;
            int downFor = std::clamp(static_cast<int>(std::lround(want)), 1, whole - 1);
            carry = std::clamp(want - downFor, -1.0, 1.0);
            held = true;
            releaseAt = tick + static_cast<unsigned>(downFor);
            nextPress += period;
            if (nextPress <= static_cast<double>(tick)) nextPress = static_cast<double>(tick) + period;
            return 1;
        }
        return 0;
    }
};

// One tick of the wave: +1 press, -1 release, 0 nothing. `down` is what the assist last told the game,
// `tilt` is +1 up, -1 down, 0 level and `up` is +1 when holding lifts the wave on screen. It learns from
// the wave and hands back this tick's action.
inline int waveStep(WaveRig& rig, bool down, unsigned tick, double period, int tilt, double up, double x, double y) {
    (void)down;
    rig.observe(x, y);
    rig.steer(tilt, up);
    return rig.step(tick, period);
}

} // namespace aa
