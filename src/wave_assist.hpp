#pragma once

// Improved controllable-wave controller for Alt Flow.
//
// The wave's average direction is set by how much of the time its button is held: hold half
// of each click and it flies level, hold more and it climbs, hold less and it falls. This
// controller measures the physical hold share straight from the player's real button over a
// sliding window one click long, and turns it into a dithered click train at the chosen Wave
// CPS.
//
// Improvements over the original aa::Control:
//  - works up to 60+ user taps a second (the old 0.02 s window floor / interval floor rippled
//    or froze the window at high tap rates; Wave CPS goes up to 60);
//  - rejects duplicate press/release events and stray releases without dropping real clicks;
//  - estimates the click period with a median of the last three intervals, so one late or
//    early frame does not wobble the window, while a real speed change settles in two clicks;
//  - carries rounding error from the integral of the live hold share over each pulse, not just
//    its value at the pulse boundary, so changes during a pulse do not bias the average;
//  - ignores repeated calls with the same game tick and guards tick rollback / large tick jumps;
//  - exposes requested screen slope and optional motion-based slope/gain telemetry for the
//    calibration panel (different wave sizes and gravity orientations).
//
// No Geode or Cocos headers. C++20, fixed storage, no allocations.

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace aa::wave {

// One press or release of the player's real button.
struct Edge {
    double t = 0.0;
    bool down = false;
};

struct Controller {
    static constexpr int kEdges = 96;          // recent physical edges (64+ was enough, kept margin)
    static constexpr int kIntervals = 3;       // median window for the click period
    static constexpr double kMinInterval = 0.010; // up to 100 clicks a second
    static constexpr double kMaxInterval = 0.600; // a longer gap is a pause

    Edge edges[kEdges]{};
    int edgeCount = 0;
    bool inputDown = false;   // accepted state of the player's real button
    double lastEdge = -1e9;   // time of the newest accepted edge
    double pressAt = -1.0;    // last accepted press time

    double intervals[kIntervals]{};
    int intervalCount = 0;
    int intervalNext = 0;
    double period = 0.0;      // smoothed press-to-press period in seconds

    // Pulse train state.
    bool running = false;
    bool held = false;        // what the assist last told the game
    unsigned lastTick = 0;
    unsigned cycleStart = 0;
    unsigned cycleEnd = 0;
    double nextAt = 0.0;      // where the next pulse starts, in ticks (fractional)
    double carry = 0.0;       // rounding error paid back on the next pulse
    double cycleDemand = 0.0; // integral of the live hold share over this pulse
    int downTicks = 0;        // ticks the button was down in this pulse
    double lastDuty = 0.5;    // last measured hold share (for display/diagnostics)

    // Motion telemetry (optional; never feeds back into the click train).
    bool motionHave = false;
    double motionX0 = 0.0, motionY0 = 0.0;
    int motionTicks = 0, motionDown = 0;
    double motionScreenSlope = 0.0; // measured dy/dx on screen
    double motionGain = 0.0;        // measured |slope| per unit hold bias
    double motionNormalized = 0.0;  // hold-direction slope divided by the size gain hint
    double motionSizeGain = 1.0;
    double motionUp = 1.0;
    int motionWindowTicks = 48;     // whole pulse cycles, at least 48 ticks

    void reset() { *this = Controller{}; }

    // The assist leaves the steered path (hand-back or another gamemode took the button). The
    // pulse train takes the game's button again from whatever state it is in when steering
    // resumes. The measured input timeline is kept, because real presses still update it.
    void pause() {
        running = false;
        held = false;
    }

    // Your real button. Called for every press and release while the mod is loaded, steering
    // or not, so the timeline is always current when the assist takes over.
    void press(double t) {
        if (!std::isfinite(t)) return;
        if (t < lastEdge) clearInputTimeline(); // clock rolled back: start a fresh timeline
        if (inputDown) return; // duplicate press from a second input source
        if (pressAt >= 0.0 && t - pressAt > kMaxInterval) { // a pause: start a fresh rhythm
            edgeCount = 0;
            intervalCount = intervalNext = 0;
            period = 0.0;
        }
        else if (pressAt >= 0.0) {
            double p = t - pressAt;
            if (p >= kMinInterval && p <= kMaxInterval) pushInterval(p);
        }
        pressAt = t;
        inputDown = true;
        addEdge(t, true);
    }

    void release(double t) {
        if (!std::isfinite(t)) return;
        if (t < lastEdge) clearInputTimeline();
        if (!inputDown) return; // stray release: ignore
        inputDown = false;
        addEdge(t, false);
    }

    // The window is one of the player's clicks long, so steady tapping reads exactly the share
    // of time the button was down, at any phase of the click.
    double window() const {
        double p = period > 0.0 ? period : 0.1;
        return std::clamp(p, kMinInterval, kMaxInterval);
    }

    // Share of the last window the player's finger was down, 0..1.
    double duty(double t) const {
        double w = window(), from = t - w;
        bool state = edgeCount > 0 && edges[0].t > from ? !edges[0].down : false; // before oldest edge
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

    // True when the finger has rested in one state long enough that the target has settled to
    // that state and a whole pulse has had time to follow it. Handing the button back then does
    // not change the wave's motion. `cycle` is the pulse period in seconds.
    bool idle(double t, double cycle) const {
        if (lastEdge < -1e8) return true;
        return t - lastEdge >= std::max(0.24, window() + std::max(0.0, cycle));
    }

    // One tick of the steered pulse train: +1 press, -1 release, 0 no change.
    // `periodTicks` is the pulse period, `down` is the game's button right now.
    int step(unsigned tick, double t, double periodTicks, bool down) {
        double d = duty(t);
        lastDuty = d;
        double span = std::isfinite(periodTicks) ? std::max(1.0, periodTicks) : 1.0;
        // Telemetry averages whole pulse cycles (at least 48 ticks) so a level wave reads level
        // at every Wave CPS, including 2 CPS where one pulse is 120 ticks.
        motionWindowTicks = std::max(48, static_cast<int>(std::lround(span * std::ceil(48.0 / span))));

        auto beginCycle = [&](unsigned at) {
            running = true;
            held = down;
            cycleStart = at;
            nextAt = at + span;
            cycleEnd = std::max(at + 1u, static_cast<unsigned>(std::lround(nextAt)));
            carry = 0.0;
            downTicks = held ? 1 : 0;
            cycleDemand = d; // this tick is part of the new pulse
            lastTick = at;
        };

        if (!running) { // takeover or a fresh start after pause
            beginCycle(tick);
            return 0;
        }
        if (tick < lastTick) { // game tick rolled back or restarted: re-anchor without a burst
            beginCycle(tick);
            return 0;
        }
        if (tick == lastTick) return 0; // half-tick duplicate: do not count the same tick twice
        if (held != down) { // the game's button changed under us: take it over again
            beginCycle(tick);
            return 0;
        }
        lastTick = tick;

        if (tick >= cycleEnd) { // new pulse starts on the grid: settle the integral of the last one
            carry = std::clamp(cycleDemand + carry - downTicks, -1.0, 1.0);
            cycleStart = tick;
            nextAt += span;
            if (nextAt <= tick) nextAt = tick + span; // fell behind (lag): do not burst to catch up
            cycleEnd = std::max(tick + 1u, static_cast<unsigned>(std::lround(nextAt)));
            downTicks = 0;
            cycleDemand = 0.0;
        }

        unsigned len = cycleEnd - cycleStart;
        int hold = std::clamp(static_cast<int>(std::lround(len * d + carry)), 0, static_cast<int>(len));
        unsigned elapsed = tick - cycleStart;
        bool want = held;
        if (elapsed == 0) want = hold > 0;                            // pulses start only on the grid
        else if (held && static_cast<int>(elapsed) >= hold) want = false; // ...and end with the target

        cycleDemand += d;
        if (want) ++downTicks;
        if (want != held) {
            held = want;
            return want ? 1 : -1;
        }
        return 0;
    }

    // Requested screen slope from the latest measured hold share: +1 = full climb, -1 = full
    // fall, 0 = level. `up` is +1 with normal gravity, -1 when gravity is flipped (holding then
    // moves the wave down on screen).
    double requestedHoldShare() const { return lastDuty; }
    double requestedScreenSlope(double up = 1.0) const {
        return std::clamp(2.0 * lastDuty - 1.0, -1.0, 1.0) * (up < 0.0 ? -1.0 : 1.0);
    }

    // Optional motion telemetry. Call once per physics tick while the wave is flying. It learns
    // the real screen slope and how steep one unit of hold bias is for the current wave size,
    // without changing any clicks. `sizeGain` is the expected full-angle gain for this size
    // (1.0 for a normal wave; a mini/other size can pass its measured or expected gain).
    void observeMotion(double x, double y, double up, bool down, double sizeGain = 1.0) {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(up)) return;
        double gainHint = std::clamp(std::isfinite(sizeGain) ? sizeGain : 1.0, 0.25, 4.0);
        double upSign = up < 0.0 ? -1.0 : 1.0;
        if (!motionHave || std::abs(gainHint - motionSizeGain) > 1e-6 || upSign != motionUp) {
            // First sample, a wave-size portal or a gravity flip: start a clean measurement stretch
            // so old-size motion is not mixed into the new normalized reading.
            motionHave = true;
            motionX0 = x;
            motionY0 = y;
            motionTicks = 0;
            motionDown = 0;
            motionSizeGain = gainHint;
            motionUp = upSign;
            // Do not carry readings from the old size or gravity direction into the new window.
            motionGain = 0.0;
            motionScreenSlope = 0.0;
            motionNormalized = 0.0;
            return;
        }
        ++motionTicks;
        if (down) ++motionDown;
        if (motionTicks < motionWindowTicks) return;
        double run = std::abs(x - motionX0);
        if (run > 1e-6) {
            double dy = y - motionY0;
            double bias = 2.0 * motionDown / motionTicks - 1.0; // positive when held more than released
            double rawScreen = dy / run;
            double rawHoldDir = rawScreen * (up < 0.0 ? -1.0 : 1.0);
            bool fresh = motionGain <= 0.0; // first complete window after reset or a size/gravity change
            if (std::abs(bias) > 0.03) {
                double gain = rawHoldDir / bias;
                if (std::isfinite(gain) && std::abs(gain) > 0.05 && std::abs(gain) < 8.0) {
                    motionGain = (!fresh && motionGain > 0.0) ? motionGain * 0.85 + gain * 0.15 : gain;
                }
            }
            motionScreenSlope = fresh ? rawScreen : motionScreenSlope * 0.70 + rawScreen * 0.30;
            motionNormalized = fresh ? (rawHoldDir / motionSizeGain) : motionNormalized * 0.70 + (rawHoldDir / motionSizeGain) * 0.30;
        }
        motionX0 = x;
        motionY0 = y;
        motionTicks = 0;
        motionDown = 0;
    }

    bool hasMotion() const { return motionHave; }
    double observedScreenSlope() const { return motionScreenSlope; }
    double observedGain() const { return motionGain; }
    double observedNormalizedSlope() const { return motionNormalized; }

private:
    void clearInputTimeline() {
        edgeCount = 0;
        inputDown = false;
        lastEdge = -1e9;
        pressAt = -1.0;
        intervalCount = intervalNext = 0;
        period = 0.0;
    }

    void pushInterval(double p) {
        intervals[intervalNext] = p;
        intervalNext = (intervalNext + 1) % kIntervals;
        if (intervalCount < kIntervals) ++intervalCount;
        if (intervalCount == 1) {
            period = intervals[0];
        }
        else if (intervalCount == 2) {
            period = (intervals[0] + intervals[1]) * 0.5;
        }
        else {
            double a = intervals[0], b = intervals[1], c = intervals[2];
            if (a > b) std::swap(a, b);
            if (b > c) std::swap(b, c);
            if (a > b) std::swap(a, b);
            period = b; // median of the last three intervals rejects one late/early frame
        }
    }

    void addEdge(double t, bool down) {
        if (edgeCount == kEdges) { // drop the oldest half to make room (keeps the recent window)
            std::copy(edges + kEdges / 2, edges + kEdges, edges);
            edgeCount = kEdges / 2;
        }
        edges[edgeCount++] = {t, down};
        lastEdge = t;
    }
};

} // namespace aa::wave
