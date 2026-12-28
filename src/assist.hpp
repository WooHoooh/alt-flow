#pragma once

// Game-independent half of Alt Flow, kept apart so tests/assist_test.cpp can check it.

#include <algorithm>
#include <cmath>

namespace aa {

// Watches your presses and releases (seconds) and decides when you are spamming.
//
// The history holds more than the four presses the trigger uses. That gives the hand-back
// check a few more intervals to work with, so one late or early click does not make the
// assist hold on too long or let go too soon. Nothing here waits for extra clicks beyond the
// trigger count: the takeover still happens on the same press.
struct Detector {
    static constexpr int kHistory = 8; // recent press timestamps, newest at kHistory - 1
    static constexpr int kHolds = 4;    // recent complete hold durations
    double times[kHistory] = {};
    int count = 0;
    double lastRelease = -1e9;
    double holds[kHolds] = {}; // how long you recently held each click
    int holdN = 0;
    bool holdOpen = false; // true between a press and its matching release
    double eager = 1.3; // how long to wait for your next click, in click intervals (0 = the original fixed 1.5 intervals)

    void press(double t) {
        if (!std::isfinite(t)) return;
        if (count > 0) {
            if (t <= times[kHistory - 1]) return; // duplicate or out-of-order press: do not double-count it
            if (t - times[kHistory - 1] > 0.6) { // a pause starts a fresh rhythm
                count = 0;
                holdN = 0;
                std::fill(holds, holds + kHolds, 0.0);
            }
        }
        std::copy(times + 1, times + kHistory, times);
        times[kHistory - 1] = t;
        count = std::min(count + 1, kHistory);
        holdOpen = true;
    }

    void release(double t) {
        if (!std::isfinite(t)) return;
        // Only a release that follows an accepted press is a real hold. A stray or duplicate
        // release must not overwrite the hold history (it would stretch the held hand-back).
        if (holdOpen && count > 0 && t >= times[kHistory - 1] && t - times[kHistory - 1] < 0.3) {
            holds[holdN++ & (kHolds - 1)] = t - times[kHistory - 1];
            holdOpen = false;
        }
        if (holdOpen && count > 0 && t >= times[kHistory - 1]) holdOpen = false;
        if (t > lastRelease) lastRelease = t;
    }

    double last() const { return times[kHistory - 1]; }

    // presses per second over your last `n` presses (fewer if that's all there is, at least 2)
    double rate(int n = 4) const {
        int k = std::min(n, count);
        if (k < 2) return 0.0;
        double span = times[kHistory - 1] - times[kHistory - k];
        return span > 0.0 ? (k - 1) / span : 0.0;
    }

    // the last `presses` presses came at least `trigger` per second; only the recent ones count,
    // so a slow first click doesn't hold back the takeover
    bool spamming(double trigger, int presses) const {
        return count >= presses && rate(presses) >= trigger;
    }

    // Still spamming? Judged from your own rhythm, so a steady spammer gets control back quickly
    // and a shaky one isn't cut off mid-spam. Never waits longer than the trigger speed allows.
    //  - button up: you stopped once your next click is overdue (`eager` x your typical recent
    //    click interval, counted from your last press). The typical interval is the median of the
    //    recent gaps, so one late click cannot stretch the wait for the rest of the spam.
    //  - button held: you stopped once it has been down clearly longer than your longest recent
    //    hold, so a deliberate longer hold still works.
    // With eager = 0 it uses the original fixed rule.
    bool alive(double now, double trigger) const {
        if (count == 0 || !std::isfinite(now)) return false;
        double r = rate();
        double limit = 1.5 / trigger;
        if (eager <= 0.0) {
            // original rule
        } else if (lastRelease > last()) {
            double interval = typicalInterval();
            if (interval > 0.0) {
                double due = std::max(last() + eager * interval + 0.008, lastRelease + 0.04);
                return now <= due && now - lastRelease <= limit;
            }
        } else {
            double usual = maxHold();
            if (r > 0.0 && usual > 0.0) return now - last() <= std::min({limit, std::max(0.04, (eager + 0.2) * usual + 0.008), 1.4 / r + 0.01});
        }
        double gap = r > 0.0 ? std::clamp(1.5 / r, 0.05, limit) : limit;
        return now - std::max(last(), lastRelease) <= gap;
    }

    void reset() {
        count = 0;
        lastRelease = -1e9;
        std::fill(holds, holds + kHolds, 0.0);
        holdN = 0;
        holdOpen = false;
    }

private:
    // Median of the last few click intervals (at least one). A single late click is ignored
    // instead of stretching the wait for the rest of the spam.
    double typicalInterval() const {
        double gaps[kHistory - 1] = {};
        int n = 0;
        int keep = std::min(count, 5); // last four intervals at most
        for (int i = kHistory - keep + 1; i < kHistory; ++i) {
            double gap = times[i] - times[i - 1];
            if (gap > 0.0) gaps[n++] = gap;
        }
        if (n == 0) return 0.0;
        std::sort(gaps, gaps + n);
        return (n & 1) ? gaps[n / 2] : (gaps[n / 2 - 1] + gaps[n / 2]) * 0.5;
    }

    // Longest recent hold: a deliberate longer hold is allowed, and a pause clears old holds.
    double maxHold() const {
        double longest = 0.0;
        for (double hold : holds) longest = std::max(longest, hold);
        return longest;
    }
};

// Steady press/release rhythm on the 240 tps tick grid.
struct Rhythm {
    double nextPress = 0.0;
    unsigned releaseAt = 0;
    bool held = false;
    double carry = 0.0; // what rounding the hold to whole ticks left over, paid back on the next clicks
    unsigned lastTick = 0;
    bool haveTick = false;

    void start(unsigned tick) {
        nextPress = tick;
        held = false;
        carry = 0.0;
        lastTick = tick;
        haveTick = true;
    }

    // +1 press, -1 release, 0 nothing, for this tick. `holdFraction` of each period is held,
    // always at least one tick pressed and one released so every click registers.
    // With `dither` (the default) the rounding error carries over, so the average hold is exact
    // however few ticks a click has. Pass false only for a fixed integer-rounded hold.
    int step(unsigned tick, double period, double holdFraction, bool dither = true) {
        if (!haveTick) {
            lastTick = tick;
            haveTick = true;
        }
        if (tick < lastTick) { // tick clock restarted or rolled back: release a stale hold and re-anchor
            lastTick = tick;
            nextPress = static_cast<double>(tick) + 1.0; // start fresh on the next tick so the first period is full
            carry = 0.0;
            if (held) {
                held = false;
                return -1;
            }
            return 0;
        }
        lastTick = tick;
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
        double vy = observe(y);
        bool want = (target - (y + vy * lookahead)) * up > 0.0;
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

// Ascending / descending wave spam. The clicks stay as steady as ever, but each one is held longer
// than it is released (or shorter), so the wave's trail tilts up or down at the angle you pick.
struct Tilt {
    double k = 1.0; // vertical speed per unit of horizontal speed: 1 for a normal wave, more for a mini one
    double x0 = 0.0, y0 = 0.0;
    int ticks = 0, heldTicks = 0;
    double sumRise = 3800.0, sumHold = 3800.0; // least-squares sums for k, starting out as "about 1"

    void start(double x, double y) {
        x0 = x;
        y0 = y;
        ticks = heldTicks = 0;
    }

    // Learns k from how far the wave got over a short stretch, given how long the button was held in it. Counting held
    // ticks (not single steps) keeps this right even if the game only moves the player on screen once a frame, and
    // pooling the stretches (weighted by how lopsided each one was) keeps a very slight tilt from being guessed from noise.
    void observe(double x, double y, bool held, double up) {
        ++ticks;
        heldTicks += held ? 1 : 0;
        if (ticks < 96) return;
        double bias = 2.0 * heldTicks / ticks - 1.0; // positive when held more than released
        double run = x - x0, rise = (y - y0) * up;   // rise: how far it went in the direction holding pulls
        double lopsided = bias * run;
        if (run > 1.0 && std::abs(bias) > 0.02) {
            double sample = rise / lopsided;
            if (std::abs(bias) < 0.15 || (sample > 0.8 && sample < 2.6)) { // a clear stretch outside that band was blocked, not flying
                sumRise = sumRise * 0.92 + rise * lopsided;
                sumHold = sumHold * 0.92 + lopsided * lopsided;
                k = std::clamp(sumRise / sumHold, 0.8, 2.6);
            }
        }
        x0 = x;
        y0 = y;
        ticks = heldTicks = 0;
    }

    // How much of each click to hold so the trail rises `slope` per unit of run (negative: it falls).
    // `up` is +1 when holding moves the wave up on screen, -1 when gravity is flipped.
    double holdFraction(double slope, double up) const {
        return std::clamp(0.5 + 0.5 * slope * up / k, 0.12, 0.88);
    }
};

// One tick of tilted wave spam: +1 press, -1 release, 0 nothing. `down` is what the assist last told the game.
inline int tiltStep(Tilt& tilt, Rhythm& rhythm, bool down, unsigned tick, double x, double y, double up, double period, double slope) {
    if (rhythm.held != down) { // the last click came from the leveler
        rhythm.held = down;
        rhythm.releaseAt = tick;
    }
    int action = rhythm.step(tick, period, tilt.holdFraction(slope, up), true);
    tilt.observe(x, y, action > 0 ? true : action < 0 ? false : down, up);
    return action;
}

// Controllable wave: your own button steers the wave directly.
//
// The wave's average direction is set by how much of the time its button is held: hold half of each
// click and it flies level, hold more and it climbs, hold less and it falls, up to a full hold or a
// full release at the true wave angle. This controller measures that hold share straight from your
// real button over a sliding window one of your own clicks long, and turns it into the hold share
// of the assist's pulse train. There are no direction steps, thresholds or streaks to cross: the
// estimate is live, so holding longer starts lifting the wave while your finger is still down and
// letting go starts dropping it at once, and every value between a full fall and a full climb is
// available in proportion. Steady tapping reads its exact hold share, so repeated attempts fly the
// same path.
//
// The pulse train keeps the steady Wave CPS: one pulse per period on the tick grid, with a dither
// on the hold length so the average is exact, and a pulse can grow to a whole period (a continuous
// hold) or shrink to nothing (a continuous release) so the full wave slope is reachable at any CPS.
struct Control {
    struct Edge {
        double t;
        bool down;
    };
    static constexpr int kEdges = 64; // more than the longest window can hold, even at 30 clicks a second
    Edge edges[kEdges] = {};
    int edgeCount = 0;
    double lastEdge = -1e9; // the last press or release
    double pressAt = -1.0;  // your last press
    double period = 0.0;    // your own click period (press to press), smoothed

    bool running = false;
    bool held = false;        // what the assist last told the game
    unsigned lastTick = 0;    // last tick seen, to catch a game tick restart
    unsigned cycleStart = 0;  // the pulse being sent now, in ticks
    unsigned cycleEnd = 0;
    double nextAt = 0.0;      // where the next pulse starts, in ticks (kept fractional for the rate)
    double carry = 0.0;       // the rounding the last pulses left over, paid back on the next ones
    int downTicks = 0;        // ticks the button was down in this pulse

    void reset() { *this = Control{}; }

    // Your real button. Called for every press and release, steering or not, so the timeline is
    // always current when the assist takes over.
    void press(double t) {
        if (pressAt >= 0.0 && t - pressAt > 0.6) { // a pause: start a fresh rhythm
            edgeCount = 0;
            period = 0.0;
        } else if (pressAt >= 0.0) {
            double p = t - pressAt;
            // Follow a change of pace promptly, but keep some smoothing so frame jitter
            // does not make the measuring window wobble.
            if (p > 0.02 && p < 0.6) period = period <= 0.0 ? p : period + (p - period) * 0.65;
        }
        pressAt = t;
        add(t, true);
    }

    void release(double t) { add(t, false); }

    // The assist leaves the steered path (hand-back, or another gamemode took the button). The train
    // takes the game's button again from whatever state it is in when the steered path resumes.
    void pause() { running = false; held = false; }

    // One of your clicks long: steady tapping then reads its exact hold share, whatever the phase.
    double window() const {
        double p = period > 0.0 ? period : 0.1;
        return std::clamp(p, 0.02, 0.6);
    }

    // The share of the last window your finger was down, 0..1: 0.5 for even taps, more while you
    // hold longer, less while you let go sooner.
    double duty(double t) const {
        double w = window(), from = t - w;
        bool state = edgeCount > 0 && edges[0].t > from ? !edges[0].down : false; // before the oldest edge
        for (int i = edgeCount; i-- > 0;) {
            if (edges[i].t <= from) {
                state = edges[i].down;
                break;
            }
        }
        double down = 0.0, seg = from;
        for (int i = 0; i < edgeCount; ++i) {
            Edge const& e = edges[i];
            if (e.t <= from) continue;
            if (e.t >= t) break;
            if (state) down += e.t - seg;
            seg = e.t;
            state = e.down;
        }
        if (state) down += t - seg;
        return std::clamp(down / w, 0.0, 1.0);
    }

    // True when your finger has rested in one state so long that you are no longer steering. By then
    // the target has settled on that state (a full hold or a full release) and a whole pulse has
    // had time to follow, so handing the button back to you does not change the wave's motion.
    // `cycle` is the pulse period in seconds.
    bool idle(double t, double cycle) const {
        return t - lastEdge >= std::max(0.24, window() + cycle);
    }

    // One tick of the steered pulse train: +1 press, -1 release, 0 no change.
    // `periodTicks` is the pulse period, `down` is the game's button right now.
    int step(unsigned tick, double t, double periodTicks, bool down) {
        double d = duty(t);
        double span = std::isfinite(periodTicks) ? std::max(1.0, periodTicks) : 1.0;
        if (!running || held != down) { // takeover (its first click is already down), or a fresh start
            running = true;
            held = down;
            cycleStart = tick;
            nextAt = tick + span;
            cycleEnd = std::max(tick + 1, static_cast<unsigned>(std::lround(nextAt)));
            carry = 0.0;
            downTicks = held ? 1 : 0;
            lastTick = tick;
            return 0;
        }
        if (tick < lastTick) { // game tick rolled back or restarted: re-anchor without a burst
            cycleStart = tick;
            nextAt = tick + span;
            cycleEnd = std::max(tick + 1, static_cast<unsigned>(std::lround(nextAt)));
            carry = 0.0;
            downTicks = held ? 1 : 0;
            lastTick = tick;
            return 0;
        }
        lastTick = tick;
        if (tick >= cycleEnd) { // a new pulse starts on the grid: pay back what the last one rounded off
            unsigned len = cycleEnd - cycleStart;
            carry = std::clamp(len * d + carry - downTicks, -1.0, 1.0);
            cycleStart = tick;
            nextAt += span;
            if (nextAt <= tick) nextAt = tick + span; // fell behind (lag): don't burst to catch up
            cycleEnd = std::max(tick + 1, static_cast<unsigned>(std::lround(nextAt)));
            downTicks = 0;
        }
        unsigned len = cycleEnd - cycleStart;
        int hold = std::clamp(static_cast<int>(std::lround(len * d + carry)), 0, static_cast<int>(len));
        unsigned elapsed = tick - cycleStart;
        bool want = held;
        if (elapsed == 0) want = hold > 0;                           // a pulse starts only on the grid
        else if (held && static_cast<int>(elapsed) >= hold) want = false; // ...and ends early or late with the target
        if (want) ++downTicks;
        if (want != held) {
            held = want;
            return want ? 1 : -1;
        }
        return 0;
    }

private:
    void add(double t, bool down) {
        if (edgeCount == kEdges) { // drop the oldest half to make room
            std::copy(edges + kEdges / 2, edges + kEdges, edges);
            edgeCount = kEdges / 2;
        }
        edges[edgeCount++] = {t, down};
        lastEdge = t;
    }
};

// Ticks per real second, learned from the game itself: 240 normally, more with a physics bypass.
// Clicks are scheduled in ticks, so this is what keeps "cps" meaning clicks per real second.
struct TickClock {
    double tps = 240.0;
    unsigned tick0 = 0;
    double time0 = 0.0, last = 0.0;
    bool have = false;
    unsigned lastTick = 0;

    void observe(unsigned tick, double t) {
        if (!std::isfinite(t)) return;
        // First look, a pause, a backwards wall clock, or any tick rollback: begin a new stretch.
        // Checking lastTick catches a rollback even when it stays above the old sample origin.
        if (!have || t < last || t - last > 0.25 || tick < lastTick || tick < tick0) {
            tick0 = tick;
            time0 = last = t;
            lastTick = tick;
            have = true;
            return;
        }
        lastTick = tick;
        last = t;
        if (t - time0 < 0.75) return;
        double rate = (tick - tick0) / (t - time0);
        // within 5% of 240 is just frame jitter: stay exactly on 240. Anything else is a different tick rate.
        if (rate > 30.0 && rate < 4000.0) tps = std::abs(rate - 240.0) < 12.0 ? 240.0 : tps + (rate - tps) * 0.7;
        tick0 = tick;
        time0 = t;
    }
};

// How many clicks the assist really sent in the last second, to show on the panel.
struct RateMeter {
    static constexpr int kMaxClicks = 128; // plenty of headroom above the 60 CPS setting
    double times[kMaxClicks] = {};
    int count = 0, next = 0;
    double began = 0.0;

    void reset(double t) {
        count = next = 0;
        began = t;
    }

    void click(double t) {
        times[next] = t;
        next = (next + 1) % kMaxClicks;
        count = std::min(count + 1, kMaxClicks);
    }

    double rate(double t) const {
        double age = t - began;
        if (age < 0.5) return 0.0;
        int n = 0;
        for (int i = 0; i < count; ++i) n += (times[i] <= t && t - times[i] <= 1.0) ? 1 : 0;
        return n / std::min(1.0, age);
    }
};

} // namespace aa
