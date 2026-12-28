// Checks for input state tracking and calibration samples (src/input_logic.hpp).
//
//     c++ -std=c++20 tests/input_test.cpp -o input_test && ./input_test
//     prints: input_test: ok

#include "../src/input_logic.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("input_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

void checkNear(double got, double want, double tol, char const* what) {
    if (!(std::fabs(got - want) <= tol)) {
        std::printf("input_test: FAILED - %s (got %.6f, wanted %.6f)\n", what, got, want);
        ++g_failed;
    }
}

using Event = aa::ButtonTracker::Event;

void testButtonTracker() {
    aa::ButtonTracker b;
    check(!b.held(), "a new tracker is released");
    check(b.press(1.0) == Event::Press, "the first press is accepted");
    check(b.held(), "the tracker is held after a press");
    check(b.press(1.001) == Event::Ignored, "a duplicate press is ignored");
    check(b.ignoredDuplicates() == 1, "a duplicate press is counted");
    check(b.release(1.010) == Event::Release, "the matching release is accepted");
    check(!b.held(), "the tracker is released");
    check(b.release(1.020) == Event::Ignored, "a duplicate release is ignored");
    check(b.ignoredDuplicates() == 2, "a duplicate release is counted");
    check(b.acceptedPresses() == 1 && b.acceptedReleases() == 1, "only real transitions are counted");

    // A press and release can share a coarse frame timestamp, but duplicates still do not.
    aa::ButtonTracker same;
    check(same.press(2.0) == Event::Press, "press at a timestamp is accepted");
    check(same.release(2.0) == Event::Release, "release at the same timestamp is accepted");
    check(same.press(2.0) == Event::Press, "next press at the same timestamp is accepted");

    // Clock rollback must never change the held state.
    aa::ButtonTracker roll;
    check(roll.press(2.0) == Event::Press, "press before rollback is accepted");
    check(roll.release(2.01) == Event::Release, "release before rollback is accepted");
    check(roll.press(1.99) == Event::Ignored, "an older press is ignored");
    check(roll.ignoredOutOfOrder() == 1, "the rollback is counted");
    check(!roll.held(), "a rolled-back press does not change the held state");
    check(roll.release(1.98) == Event::Ignored, "an older release is ignored");
    check(roll.ignoredOutOfOrder() == 2, "the second rollback is counted");
    check(roll.press(2.02) == Event::Press, "a later press is accepted again");

    // Invalid timestamps are ignored and never poison the state.
    aa::ButtonTracker bad;
    check(bad.press(std::numeric_limits<double>::quiet_NaN()) == Event::Ignored, "NaN press is ignored");
    check(bad.press(std::numeric_limits<double>::infinity()) == Event::Ignored, "infinite press is ignored");
    check(!bad.held() && bad.ignoredOutOfOrder() == 2, "invalid timestamps do not press or poison time");

    // Reset clears state and counters and starts a fresh time base.
    aa::ButtonTracker reset;
    reset.press(10.0);
    reset.reset();
    check(!reset.held() && reset.acceptedPresses() == 0 && reset.ignoredDuplicates() == 0,
          "reset clears state and counters without a stray release");
    check(reset.press(0.001) == Event::Press, "a fresh time base works after reset");

    // 60 CPS is 16.67 ms per click; every transition must pass with no debounce.
    aa::ButtonTracker fast;
    int accepted = 0;
    constexpr double period = 1.0 / 60.0;
    for (int i = 0; i < 120; ++i) {
        double t = 1.0 + i * period;
        if (fast.press(t) == Event::Press) ++accepted;
        if (fast.release(t + period * 0.4) == Event::Release) ++accepted;
    }
    check(accepted == 240, "all 60 CPS presses and releases are accepted");
    check(fast.ignoredDuplicates() == 0 && fast.ignoredOutOfOrder() == 0, "60 CPS creates no ignored events");
}

void testTimingAndHoldStats() {
    aa::InputMonitor m;
    // 10 CPS, 40 ms holds, 8 taps.
    for (int i = 0; i < 8; ++i) {
        double t = 1.0 + i * 0.1;
        check(m.press(t), "a timed press is accepted");
        check(m.release(t + 0.04), "a timed release is accepted");
    }
    auto s = m.snapshot(2.0);
    check(s.taps == 8, "eight taps are counted in the recent window");
    check(s.timingReady, "eight taps provide enough intervals");
    checkNear(s.meanIntervalMs, 100.0, 0.001, "mean tap interval is 100 ms");
    checkNear(s.jitterMs, 0.0, 0.001, "steady taps have zero jitter");
    checkNear(s.stability, 1.0, 0.001, "steady taps have full stability");
    check(s.holdReady, "eight holds provide enough holds");
    checkNear(s.meanHoldMs, 40.0, 0.001, "mean hold is 40 ms");
    check(!s.handBackReady, "no hand-back samples yet");
    check(!s.syncReady, "no assist sync yet");
    check(s.targetCps == 0.0 && s.sentCps == 0.0, "sync rates start at zero");

    // Fewer than 5 taps / 4 holds: values exist internally but readiness stays false.
    aa::InputMonitor small;
    for (int i = 0; i < 4; ++i) {
        double t = 1.0 + i * 0.1;
        small.press(t);
        small.release(t + 0.04);
    }
    auto ss = small.snapshot(2.0);
    check(ss.taps == 4, "four taps are shown in the count");
    check(!ss.timingReady, "four taps are not enough for timing (needs 5)");
    check(ss.meanIntervalMs == 0.0 && ss.jitterMs == 0.0, "not-ready timing reports no misleading averages");
    check(!ss.holdReady && ss.meanHoldMs == 0.0, "four holds are not enough for hold average (needs 5)");
    small.press(1.5);
    small.release(1.54);
    auto ready = small.snapshot(2.0);
    check(ready.timingReady && ready.holdReady, "the fifth tap and fifth hold make both ready");
}

void testJitterAndRecovery() {
    // Intervals 80, 120, 80, 120, ... have mean 100 ms, std-dev 20 ms and stability 0.8.
    aa::InputMonitor m;
    double t = 1.0;
    for (int i = 0; i < 5; ++i) {
        m.press(t);
        m.release(t + 0.03);
        t += (i % 2 == 0) ? 0.08 : 0.12;
    }
    auto s = m.snapshot(3.0);
    check(s.timingReady, "alternating intervals are ready");
    checkNear(s.meanIntervalMs, 100.0, 0.001, "alternating intervals average 100 ms");
    checkNear(s.jitterMs, 20.0, 0.001, "alternating intervals have 20 ms std-dev");
    checkNear(s.stability, 0.8, 0.001, "stability maps 20% variation to 0.8");

    // One late outlier raises jitter and lowers stability; it is not hidden.
    aa::InputMonitor out;
    double ot = 1.0;
    for (double gap : {0.1, 0.1, 0.1, 0.3}) {
        out.press(ot);
        out.release(ot + 0.03);
        ot += gap;
    }
    out.press(ot);
    out.release(ot + 0.03);
    auto os = out.snapshot(ot + 0.1);
    check(os.timingReady, "outlier series is ready");
    checkNear(os.meanIntervalMs, 150.0, 0.001, "outlier raises mean interval to 150 ms");
    checkNear(os.jitterMs, std::sqrt(7500.0), 0.001, "outlier raises jitter to the true std-dev");
    checkNear(os.stability, 1.0 - std::sqrt(7500.0) / 150.0, 0.001, "outlier lowers stability");

    // After a full window of steady taps, the outlier no longer affects the numbers.
    for (int i = 0; i < 16; ++i) {
        out.press(ot);
        out.release(ot + 0.03);
        ot += 0.1;
    }
    auto recovered = out.snapshot(ot + 0.1);
    check(recovered.taps == aa::InputMonitor::kTapWindow, "the tap window stays bounded");
    checkNear(recovered.meanIntervalMs, 100.0, 0.001, "the window recovers to steady 100 ms taps");
    checkNear(recovered.jitterMs, 0.0, 0.001, "after recovery jitter is zero again");
    checkNear(recovered.stability, 1.0, 0.001, "after recovery stability is full again");

    // A rest longer than one second starts a fresh rhythm instead of mixing old intervals.
    aa::InputMonitor rest;
    for (int i = 0; i < 6; ++i) {
        double rt = 1.0 + i * 0.1;
        rest.press(rt);
        rest.release(rt + 0.04);
    }
    rest.press(2.5);
    rest.release(2.54);
    auto rs = rest.snapshot(3.0);
    check(rs.taps == 1 && !rs.timingReady, "a long pause resets the tap window");
}

void testDuplicatesAndRollbackInMonitor() {
    aa::InputMonitor m;
    check(m.press(1.0), "first monitor press is accepted");
    check(!m.press(1.001), "a duplicate monitor press is rejected");
    check(m.release(1.02), "the monitor release is accepted");
    check(!m.release(1.03), "a duplicate monitor release is rejected");
    check(!m.press(0.9), "a rolled-back monitor press is rejected");
    check(!m.release(1.5), "a release without a held press is rejected");
    check(m.held() == false, "rejected events leave the monitor released");

    // Add enough real taps; only accepted presses count.
    double t = 1.1;
    for (int i = 0; i < 5; ++i) {
        check(m.press(t), "real monitor press is accepted");
        check(m.release(t + 0.04), "real monitor release is accepted");
        t += 0.1;
    }
    auto s = m.snapshot(t);
    check(s.taps == 6, "only accepted presses enter the calibration window");
    check(s.holdReady, "only accepted releases create complete hold samples");
    checkNear(s.meanIntervalMs, 100.0, 0.001, "rejected events do not disturb tap timing");

    // 60 CPS through the monitor.
    aa::InputMonitor fast;
    int accepted = 0;
    constexpr double period = 1.0 / 60.0;
    for (int i = 0; i < 60; ++i) {
        double ft = 1.0 + i * period;
        if (fast.press(ft)) ++accepted;
        if (fast.release(ft + period * 0.4)) ++accepted;
    }
    auto fs = fast.snapshot(2.1);
    check(accepted == 120, "the monitor accepts every 60 CPS input");
    check(fs.timingReady, "60 CPS taps are enough for timing");
    checkNear(fs.meanIntervalMs, 1000.0 / 60.0, 0.001, "60 CPS reads a 16.667 ms interval");
    checkNear(fs.jitterMs, 0.0, 0.001, "60 CPS steady taps have zero jitter");

    // Reset clears all samples and leaves no button held.
    fast.reset();
    auto rs = fast.snapshot(2.2);
    check(!fast.held(), "reset releases the internal state");
    check(rs.taps == 0 && !rs.timingReady && !rs.holdReady && !rs.syncReady,
          "reset clears all calibration samples");
}

void testHandBackAndSync() {
    aa::InputMonitor m;
    m.noteHandBack(-0.1);
    m.noteHandBack(9.0);
    m.noteHandBack(std::numeric_limits<double>::quiet_NaN());
    auto none = m.snapshot(1.0);
    check(!none.handBackReady && none.handBackMs == 0.0, "invalid hand-back samples are ignored");
    m.noteHandBack(0.060);
    auto one = m.snapshot(1.0);
    check(!one.handBackReady, "one hand-back sample is not enough to show an average");
    m.noteHandBack(0.080);
    auto two = m.snapshot(1.0);
    check(two.handBackReady, "two hand-back samples are enough");
    checkNear(two.handBackMs, 70.0, 0.001, "hand-back average is 70 ms");

    // Target 20 CPS, assist starts at 10.0 s, clicks every 50 ms.
    m.setTargetCps(20.0);
    m.assistStart(10.0);
    for (int i = 0; i <= 21; ++i) m.assistClick(10.0 + i * 0.05);
    auto warm = m.snapshot(10.4);
    check(!warm.syncReady, "sync is not ready during the half-second warm-up");
    check(warm.targetCps == 20.0, "target CPS is reported");

    // Click times from 10.0 through 11.05. At 11.025, the last second holds 20 clicks
    // (10.05 through 11.00), so sent CPS is exactly 20 while the assist is on.
    auto synced = m.snapshot(11.025);
    check(synced.syncReady, "sync is ready after warm-up");
    checkNear(synced.sentCps, 20.0, 0.001, "20 clicks in the last second read as 20 CPS");

    // A second fewer click rate is reported honestly, not as the target.
    aa::InputMonitor slow;
    slow.setTargetCps(20.0);
    slow.assistStart(10.0);
    for (int i = 0; i <= 10; ++i) slow.assistClick(10.0 + i * 0.1); // 10 CPS
    auto slowS = slow.snapshot(11.025);
    check(slowS.syncReady, "slow assist still reports sync");
    checkNear(slowS.sentCps, 10.0, 0.001, "10 clicks in the last second read as 10 CPS");

    // Stopped assist and reset assist do not report a live send rate.
    slow.assistStop();
    auto stopped = slow.snapshot(11.025);
    check(!stopped.syncReady, "a stopped assist is not shown as currently sending");
    slow.assistStart(20.0);
    slow.assistClick(20.01);
    slow.assistClick(19.99); // rollback click must not count
    slow.assistClick(20.01); // duplicate at same time must not count
    auto roll = slow.snapshot(20.6);
    check(roll.syncReady, "sync is ready after a fresh start");
    checkNear(roll.sentCps, 1.0 / 0.6, 0.001, "rolled-back and duplicate sent clicks do not inflate the rate");
    slow.resetAssist();
    auto gone = slow.snapshot(20.6);
    check(!gone.syncReady && gone.targetCps == 0.0, "resetAssist clears sync state");
}

void testWindowBounds() {
    aa::InputMonitor m;
    double t = 1.0;
    for (int i = 0; i < 100; ++i) {
        m.press(t);
        m.release(t + 0.03);
        t += 0.05;
    }
    auto s = m.snapshot(t);
    check(s.taps == aa::InputMonitor::kTapWindow, "tap history never grows past its fixed window");
    checkNear(s.meanIntervalMs, 50.0, 0.001, "a full window keeps the true 50 ms interval");
    check(s.holdReady, "hold history stays valid at the cap");
    checkNear(s.meanHoldMs, 30.0, 0.001, "hold window average stays true");

    // Bad holds are ignored, but valid holds still build up.
    aa::InputMonitor bad;
    bad.press(1.0);
    bad.release(3.0); // held too long: not a tap
    for (int i = 0; i < 4; ++i) {
        double bt = 4.0 + i * 0.1;
        bad.press(bt);
        bad.release(bt);
    }
    auto bs = bad.snapshot(5.0);
    check(!bs.holdReady, "zero-length holds are not treated as real holds");
}

void testSyncEdges() {
    aa::InputMonitor m;
    m.setTargetCps(20.0);
    m.assistStart(10.0);
    auto noClicks = m.snapshot(10.6);
    check(!noClicks.syncReady, "sync needs at least one sent click");
    for (int i = 1; i <= 10; ++i) m.assistClick(10.0 + i * 0.05); // 10.05 through 10.50
    auto warmEnd = m.snapshot(10.50);
    check(warmEnd.syncReady, "sync is ready at the end of warm-up");
    checkNear(warmEnd.sentCps, 20.0, 0.001, "warm-up excludes the takeover click and reads the target rate");
    auto stale = m.snapshot(11.30);
    check(!stale.syncReady, "sync hides a stale send rate after a long click gap");

    aa::InputMonitor fast;
    fast.setTargetCps(80.0);
    fast.assistStart(0.0);
    for (int i = 0; i < 80; ++i) fast.assistClick(0.02 + i * 0.0125);
    auto fs = fast.snapshot(1.01);
    check(fs.syncReady, "high-rate sync is ready");
    checkNear(fs.sentCps, 80.0, 0.01, "80 CPS does not overflow the sent click ring");
}

} // namespace

int main() {
    testButtonTracker();
    testTimingAndHoldStats();
    testJitterAndRecovery();
    testDuplicatesAndRollbackInMonitor();
    testHandBackAndSync();
    testSyncEdges();
    testWindowBounds();

    if (g_failed) {
        std::printf("input_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("input_test: ok\n");
    return 0;
}
