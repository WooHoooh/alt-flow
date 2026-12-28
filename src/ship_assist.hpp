#pragma once

// Ship Assist 2.0: a game-independent ship height controller for Alt Flow.
//
// The old Leveler decided whether to hold by looking a fixed 10 ticks ahead at the raw
// screen position. That ignores how long the ship really needs to brake, so a ship that
// enters the assist while climbing or falling overshoots the target and takes a long
// time to settle. This controller uses:
//
//   * the measured vertical velocity (position delta, or a velocity passed by the caller),
//   * braking-distance prediction for the current velocity,
//   * online estimates of hold and release acceleration (so normal, mini and physics
//     bypass rates adapt instead of using a hard-coded lookahead),
//   * a small projection through the input latency queue, and
//   * a minimum press/release dwell tied to the configured click period.
//
// It does not move the ship or force a position. It only answers, once per tick, whether
// the jump button should be pressed, released or left alone. The caller keeps control of
// when the assist starts and stops, so handing the button back to the player is unchanged.
//
// Coordinates: all positions and velocities are in screen units (or whatever units the
// caller reads from the player). `up` is +1 when pressing moves the player up on screen
// and -1 when gravity is flipped. The controller works in the press-positive frame
// `e = (y - targetY) * up`, so it never needs gravity-specific branches.
//
// `step()` takes the time derivative of y as `vy` in screen units per tick. Pass NaN to
// let the controller measure it from consecutive `y` values. `tps` is the tick rate
// (normally 240). `periodTicks` is `tps / CPS`.
//
// No Geode or Cocos headers are used here. C++20, 32/64-bit portable.

#include <algorithm>
#include <cmath>
#include <limits>

namespace aa::ship {

class Controller {
public:
    // Measured Geometry Dash ship acceleration, converted from vy units per tick to
    // screen units per tick^2 (yScale = 0.225), at 240 ticks per second. These are only
    // starting guesses: the controller learns the real values from the ship's motion.
    static constexpr double kHoldAccelNormal = 0.108 * 0.225;    // ~0.024300 units/tick^2
    static constexpr double kReleaseAccelNormal = 0.103 * 0.225; // ~0.023175 units/tick^2
    static constexpr double kHoldAccelMini = 0.127 * 0.225;      // ~0.028575 units/tick^2
    static constexpr double kReleaseAccelMini = 0.122 * 0.225;   // ~0.027450 units/tick^2
    static constexpr double kMiniScale = 0.85;

    Controller() = default;

    void reset() { *this = Controller{}; }

    // Begin holding `y` steady. `alreadyDown` matches the click that triggered the
    // takeover (the game already has the button down), so the first step can release it
    // immediately without sending a duplicate press. Pass false when starting released.
    // `latencyTicks` is the delay between a command and its physical effect; Geometry
    // Dash's input pipeline is about two ticks, and callers may pass 0 for a direct
    // simulation.
    void start(double y, double up, double periodTicks, double tps,
               bool mini = false, bool alreadyDown = true, double latencyTicks = 2.0) {
        m_valid = std::isfinite(y);
        if (!m_valid) return;

        m_targetY = y;
        m_lastY = y;
        m_up = up < 0.0 ? -1.0 : 1.0;
        m_lastUp = m_up;
        m_periodTicks = std::max(2.0, std::isfinite(periodTicks) ? periodTicks : 12.0);
        m_tps = clampTps(tps);
        m_mini = mini;
        m_minDwell = minDwellFor(m_periodTicks);
        m_latency = std::clamp(static_cast<int>(std::lround(std::isfinite(latencyTicks) ? latencyTicks : 2.0)), 0, kMaxLatency);

        m_held = alreadyDown;
        m_sinceSwitch = 1 << 20; // the takeover click may be released immediately
        m_vy = 0.0;
        m_prevObs = 0.0;
        m_havePrevObs = false;
        m_haveLastY = true;
        m_nextApplied = alreadyDown;
        for (bool& pending : m_pending) pending = alreadyDown;

        resetAccelDefaults();
    }

    // Optional convenience setter for tests/tools that change the command latency.
    void setLatencyTicks(double latencyTicks) {
        m_latency = std::clamp(static_cast<int>(std::lround(std::isfinite(latencyTicks) ? latencyTicks : 0.0)), 0, kMaxLatency);
        for (bool& pending : m_pending) pending = m_held;
        m_nextApplied = m_held;
    }

    // One tick of control. Returns +1 to press, -1 to release, 0 to keep the button
    // where it is. `vy` is screen y units per tick; pass quiet_NaN() to measure it from
    // `y`. `periodTicks`, `tps`, `up` and `mini` may change during a flight (CPS change,
    // physics bypass, gravity or size portal); the controller adopts them without a jump.
    int step(double y, double vy, double up, double periodTicks, double tps, bool mini) {
        if (!m_valid) return 0;
        if (!std::isfinite(y)) return 0;

        updateMode(up, periodTicks, tps, mini);
        if (!m_haveLastY) {
            m_lastY = y;
            m_haveLastY = true;
            return 0;
        }

        const double dy = y - m_lastY;
        const double teleportThreshold = 40.0 * (240.0 / m_tps);
        if (!std::isfinite(dy) || std::abs(dy) > teleportThreshold) {
            // A portal, respawn or teleport moved the player: hold the new height and
            // throw away the stale velocity sample instead of treating it as real speed.
            m_targetY = y;
            m_lastY = y;
            m_vy = 0.0;
            m_prevObs = 0.0;
            m_havePrevObs = false;
            m_lastUp = m_up;
            return 0;
        }

        const bool upChanged = m_lastUp != m_up;
        m_lastUp = m_up;

        const double observed = std::isfinite(vy) ? vy : dy;
        // Use the real position derivative for prediction; a light blend with the
        // previous sample keeps frame-quantised positions from producing a velocity spike.
        m_vy = m_havePrevObs ? m_vy * 0.30 + observed * 0.70 : observed;

        // ---- acceleration learning (screen units / tick^2) ----
        if (m_havePrevObs && !upChanged) {
            const double aHoldBase = m_mini ? kHoldAccelMini : kHoldAccelNormal;
            const double aReleaseBase = m_mini ? kReleaseAccelMini : kReleaseAccelNormal;
            const double tpsScale = (240.0 / m_tps) * (240.0 / m_tps);
            const double baseHold = aHoldBase * tpsScale;
            const double baseRelease = aReleaseBase * tpsScale;
            const double cap = (m_mini ? 9.412 * 0.225 : 8.0 * 0.225) * (240.0 / m_tps);
            const bool saturated = std::abs(observed) >= cap * 0.985;

            if (!saturated) {
                const double dv = observed - m_prevObs;
                const double accel = (m_nextApplied ? dv : -dv) * m_up; // positive = speed-up in press direction
                const double base = m_nextApplied ? baseHold : baseRelease;
                if (std::isfinite(accel) && accel > 0.0 && accel >= base * 0.20 && accel <= base * 5.0) {
                    double& estimate = m_nextApplied ? m_aHold : m_aRelease;
                    estimate += (accel - estimate) * 0.25;
                }
            }
        }
        m_prevObs = observed;
        m_havePrevObs = true;
        m_lastY = y;

        // ---- project through the already-issued commands, then decide the next one ----
        double e = (y - m_targetY) * m_up; // positive = on the pressing side of the target
        double v = m_vy * m_up;            // positive = moving in the pressing direction
        for (int i = 0; i < m_latency; ++i) advance(e, v, m_pending[i]);

        const bool wantPress = shouldPress(e, v);
        ++m_sinceSwitch;
        if (m_sinceSwitch > (1 << 20)) m_sinceSwitch = 1 << 20;

        int action = 0;
        if (wantPress != m_held && m_sinceSwitch >= m_minDwell) {
            m_held = wantPress;
            m_sinceSwitch = 0;
            action = m_held ? 1 : -1;
        }

        // The command seen by the next physics transition is the oldest command already
        // in flight, or this tick's command when the game applies input immediately.
        const bool appliedThisTick = m_latency > 0 ? m_pending[0] : m_held;
        m_nextApplied = appliedThisTick;
        if (m_latency > 0) {
            for (int i = 0; i + 1 < m_latency; ++i) m_pending[i] = m_pending[i + 1];
            m_pending[m_latency - 1] = m_held;
        }
        return action;
    }

    // Convenience overload: measure velocity from consecutive positions.
    int step(double y, double up, double periodTicks, double tps, bool mini) {
        return step(y, std::numeric_limits<double>::quiet_NaN(), up, periodTicks, tps, mini);
    }

    double targetY() const { return m_targetY; }
    double drift(double y) const { return y - m_targetY; } // screen units; positive = above target
    bool held() const { return m_held; }
    bool valid() const { return m_valid; }
    int minDwellTicks() const { return m_minDwell; }
    double holdAccelEstimate() const { return m_aHold; }
    double releaseAccelEstimate() const { return m_aRelease; }

private:
    static constexpr int kMaxLatency = 8;

    static double clampTps(double tps) {
        if (!std::isfinite(tps)) return 240.0;
        return std::clamp(tps, 30.0, 4000.0);
    }

    static int minDwellFor(double periodTicks) {
        double safe = std::clamp(std::isfinite(periodTicks) ? periodTicks : 12.0, 2.0, 100000.0);
        return std::max(1, static_cast<int>(std::lround(safe * 0.5)));
    }

    void resetAccelDefaults() {
        const double tpsScale = (240.0 / m_tps) * (240.0 / m_tps);
        m_aHold = (m_mini ? kHoldAccelMini : kHoldAccelNormal) * tpsScale;
        m_aRelease = (m_mini ? kReleaseAccelMini : kReleaseAccelNormal) * tpsScale;
    }

    void updateMode(double up, double periodTicks, double tps, bool mini) {
        m_up = up < 0.0 ? -1.0 : 1.0;
        m_periodTicks = std::clamp(std::isfinite(periodTicks) ? periodTicks : 12.0, 2.0, 100000.0);
        m_minDwell = minDwellFor(m_periodTicks);

        const double newTps = clampTps(tps);
        if (std::abs(newTps - m_tps) > 0.5) {
            const double scale = m_tps / newTps;
            m_aHold *= scale * scale;
            m_aRelease *= scale * scale;
            // Velocity samples are per tick: rescale the current velocity and throw away the
            // previous-sample delta so the next acceleration estimate is not mixed across rates.
            m_vy *= scale;
            m_prevObs = 0.0;
            m_havePrevObs = false;
            m_tps = newTps;
        }
        if (mini != m_mini) {
            const double ratio = (mini ? kHoldAccelMini : kHoldAccelNormal) / (m_mini ? kHoldAccelMini : kHoldAccelNormal);
            const double releaseRatio = (mini ? kReleaseAccelMini : kReleaseAccelNormal) / (m_mini ? kReleaseAccelMini : kReleaseAccelNormal);
            m_aHold *= ratio;
            m_aRelease *= releaseRatio;
            m_mini = mini;
        }
    }

    // Advance the press-positive state by one tick with a held or released button.
    void advance(double& e, double& v, bool held) const {
        v += held ? m_aHold : -m_aRelease;
        e += v;
    }

    // True when the near-optimal braking decision is to press. For a rising ship, a
    // release is enough when braking under release reaches the target; for a falling
    // ship, press only when braking under hold would still stop below the target.
    bool shouldPress(double e, double v) const {
        if (v >= 0.0) {
            const double stop = e + (v * v) / (2.0 * m_aRelease);
            return stop <= 0.0;
        }
        const double stop = e - (v * v) / (2.0 * m_aHold);
        return stop <= 0.0;
    }

    bool m_valid = false;
    double m_targetY = 0.0;
    double m_lastY = 0.0;
    bool m_haveLastY = false;
    double m_vy = 0.0;
    double m_prevObs = 0.0;
    bool m_havePrevObs = false;
    double m_up = 1.0;
    double m_lastUp = 1.0;
    double m_periodTicks = 12.0;
    double m_tps = 240.0;
    bool m_mini = false;
    int m_minDwell = 6;
    int m_latency = 2;
    bool m_held = false;
    bool m_nextApplied = false;
    int m_sinceSwitch = 0;
    bool m_pending[kMaxLatency] = {};
    double m_aHold = kHoldAccelNormal;
    double m_aRelease = kReleaseAccelNormal;
};

} // namespace aa::ship
