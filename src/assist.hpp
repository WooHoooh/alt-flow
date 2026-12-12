#pragma once

// Game-independent half of Alt Flow, kept apart so tests/assist_test.cpp can check it.

#include <algorithm>
#include <cmath>

namespace aa {

// Watches your presses and releases (seconds) and decides when you are spamming.
struct Detector {
    double times[4] = {};
    int count = 0;
    double lastRelease = -1e9;
    double holds[4] = {};   // how long you recently held each click
    int holdN = 0;
    double eager = 1.3;     // how long to wait for your next click, in click intervals (0 = the original fixed 1.5 intervals)

    void press(double t) {
        std::copy(times + 1, times + 4, times);
        times[3] = t;
        count = std::min(count + 1, 4);
    }

    void release(double t) {
        if (count > 0 && t >= times[3] && t - times[3] < 0.3) holds[holdN++ & 3] = t - times[3];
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

    // Still spamming? Judged from your own rhythm, so a steady spammer gets control back quickly
    // and a shaky one isn't cut off mid-spam. Never waits longer than the trigger speed allows.
    //  - button up: you stopped once your next click is overdue (`eager` x your longest recent click
    //    interval, counted from your last press)
    //  - button held: you stopped once it has been down clearly longer than you usually hold a click
    // Until it has seen a few clicks (or with eager = 0) it uses 1.5 click intervals.
    bool alive(double now, double trigger) const {
        if (count == 0) return false;
        double r = rate();
        double limit = 1.5 / trigger;
        if (eager <= 0.0) {
            // original rule
        } else if (lastRelease > last()) {
            double interval = longestInterval();
            if (interval > 0.0) {
                double due = std::max(last() + eager * interval + 0.008, lastRelease + 0.04);
                return now <= due && now - lastRelease <= limit;
            }
        } else {
            double usual = std::max(std::max(holds[0], holds[1]), std::max(holds[2], holds[3]));
            if (r > 0.0 && usual > 0.0) return now - last() <= std::min({limit, std::max(0.04, (eager + 0.2) * usual + 0.008), 1.4 / r + 0.01});
        }
        double gap = r > 0.0 ? std::clamp(1.5 / r, 0.05, limit) : limit;
        return now - std::max(last(), lastRelease) <= gap;
    }

    void reset() {
        count = 0;
        lastRelease = -1e9;
        std::fill(holds, holds + 4, 0.0);
        holdN = 0;
    }

private:
    // the longest gap between two of your last few presses (0 until there are two)
    double longestInterval() const {
        double m = 0.0;
        for (int i = 4 - count + 1; i < 4; ++i) m = std::max(m, times[i] - times[i - 1]);
        return m;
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

// Controllable wave: the wave spam follows how YOU click. Hold each click a bit longer than you release it and the
// assist climbs; a bit shorter and it falls; about even and it stays level. Needs a couple of clicks to be sure.
struct Control {
    double pressAt = -1.0, prevPress = -1.0;
    double duty = 0.5; // the share of each click you hold the button, smoothed over the last few clicks
    bool have = false;
    int state = 0;     // +1 hold-heavy, -1 release-heavy, 0 even
    int streak = 0;    // clicks in a row that point away from the current state

    void reset() {
        pressAt = prevPress = -1.0;
        duty = 0.5;
        have = false;
        state = streak = 0;
    }

    void press(double t) {
        if (pressAt >= 0.0 && t - pressAt > 0.6) reset(); // you stopped; start fresh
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

// Ticks per real second, learned from the game itself: 240 normally, more with a physics bypass.
// Clicks are scheduled in ticks, so this is what keeps "cps" meaning clicks per real second.
struct TickClock {
    double tps = 240.0;
    unsigned tick0 = 0;
    double time0 = 0.0, last = 0.0;
    bool have = false;

    void observe(unsigned tick, double t) {
        if (!have || t - last > 0.25 || tick < tick0) { // first look, a pause or a restart: begin a new stretch
            tick0 = tick;
            time0 = last = t;
            have = true;
            return;
        }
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
    double times[64] = {};
    int count = 0, next = 0;
    double began = 0.0;

    void reset(double t) {
        count = next = 0;
        began = t;
    }

    void click(double t) {
        times[next] = t;
        next = (next + 1) % 64;
        count = std::min(count + 1, 64);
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
