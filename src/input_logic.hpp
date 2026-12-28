#pragma once

// Input reliability and calibration sampling for Alt Flow.
//
// This header has no Geode or Cocos dependency, so tests/input_test.cpp can check it.
// ButtonTracker keeps one physical button state clean: duplicate presses/releases and
// out-of-order timestamps are ignored, but fast taps (up to and beyond 60 CPS) pass through
// with no debounce delay. InputMonitor adds bounded timing/hold/hand-back/sync samples that
// match the fields in aa::CalibrationView (src/shared.hpp).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace aa {

// One physical player button (Player 1 Jump). It never adds a delay: a state change at a
// valid timestamp is accepted at once. Only a repeated state or a timestamp before the last
// accepted event is ignored.
struct ButtonTracker {
    enum class Event { Ignored, Press, Release };

    void reset() {
        held_ = false;
        hasTime_ = false;
        lastTime_ = 0.0;
        presses_ = 0;
        releases_ = 0;
        duplicates_ = 0;
        outOfOrder_ = 0;
    }

    Event press(double t) {
        if (!validTime(t)) {
            ++outOfOrder_;
            return Event::Ignored;
        }
        if (held_) {
            ++duplicates_;
            return Event::Ignored; // an ignored duplicate must not move the time base
        }
        acceptTime(t);
        held_ = true;
        ++presses_;
        return Event::Press;
    }

    Event release(double t) {
        if (!validTime(t)) {
            ++outOfOrder_;
            return Event::Ignored;
        }
        if (!held_) {
            ++duplicates_;
            return Event::Ignored; // an ignored release must not move the time base
        }
        acceptTime(t);
        held_ = false;
        ++releases_;
        return Event::Release;
    }

    bool held() const { return held_; }
    bool hasTime() const { return hasTime_; }
    double lastTime() const { return lastTime_; }
    std::uint64_t acceptedPresses() const { return presses_; }
    std::uint64_t acceptedReleases() const { return releases_; }
    std::uint64_t ignoredDuplicates() const { return duplicates_; }
    std::uint64_t ignoredOutOfOrder() const { return outOfOrder_; }

private:
    bool validTime(double t) const {
        if (!std::isfinite(t)) return false;
        // Equal timestamps are allowed for a real press/release pair (for example a frame
        // callback with coarse clock resolution). Only moving backwards is rejected.
        return !hasTime_ || t >= lastTime_;
    }

    void acceptTime(double t) {
        hasTime_ = true;
        lastTime_ = t;
    }

    bool held_ = false;
    bool hasTime_ = false;
    double lastTime_ = 0.0;
    std::uint64_t presses_ = 0;
    std::uint64_t releases_ = 0;
    std::uint64_t duplicates_ = 0;
    std::uint64_t outOfOrder_ = 0;
};

// The calibration fields produced by input sampling. Field names match
// aa::CalibrationView in src/shared.hpp; the lead copies them across during integration.
struct InputCalibrationStats {
    bool timingReady = false;
    int taps = 0;
    double meanIntervalMs = 0.0;
    double jitterMs = 0.0;
    double stability = 0.0; // 0..1, 1 = every interval equal

    bool holdReady = false;
    double meanHoldMs = 0.0;

    bool handBackReady = false;
    double handBackMs = 0.0;

    bool syncReady = false;
    double targetCps = 0.0;
    double sentCps = 0.0;
};

// Physical input state plus bounded calibration windows. Everything is fixed-size storage;
// no allocation happens after construction.
class InputMonitor {
public:
    static constexpr int kTapWindow = 16;          // up to 15 intervals
    static constexpr int kHoldWindow = 16;
    static constexpr int kHandBackWindow = 8;
    static constexpr int kAssistClickWindow = 128; // > 60 CPS for one second

    static constexpr int kMinIntervals = 4;        // 5 taps before rhythm numbers are shown
    static constexpr int kMinHolds = 5;
    static constexpr int kMinHandBacks = 2;
    static constexpr double kMaxRhythmGap = 1.0;   // a longer pause starts a fresh rhythm
    static constexpr double kMaxValidHold = 1.0;
    static constexpr double kMaxValidHandBack = 3.0;
    static constexpr double kSyncWarmup = 0.5;
    static constexpr double kSyncWindow = 1.0;

    // Physical press/release. Returns true only when the event was accepted, so the caller
    // updates the detector/controller exactly once.
    bool press(double t) {
        if (button_.press(t) != ButtonTracker::Event::Press) return false;
        if (hasPrevPress_ && t - prevPressTime_ >= kMaxRhythmGap) clearTaps();
        addTap(t);
        prevPressTime_ = t;
        hasPrevPress_ = true;
        pressTime_ = t;
        holdOpen_ = true;
        return true;
    }

    bool release(double t) {
        if (button_.release(t) != ButtonTracker::Event::Release) return false;
        if (holdOpen_) {
            double hold = t - pressTime_;
            if (hold > 0.0 && hold <= kMaxValidHold) addHold(hold);
            holdOpen_ = false;
        }
        return true;
    }

    // Full reset: level restart, completion, quit or exit. No state is sent to the game.
    void reset() {
        button_.reset();
        resetInput();
        resetAssist();
        clearHandBacks();
    }

    // Physical input samples only.
    void resetInput() {
        button_.reset();
        clearTaps();
        holdCount_ = 0;
        holdNext_ = 0;
        hasPrevPress_ = false;
        prevPressTime_ = 0.0;
        pressTime_ = 0.0;
        holdOpen_ = false;
    }

    // Assist takeover/stop and click history used for the target vs sent CPS check.
    void resetAssist() {
        assistRunning_ = false;
        hasAssistStart_ = false;
        assistStart_ = 0.0;
        clickCount_ = 0;
        clickNext_ = 0;
        lastClickTime_ = 0.0;
        hasClickTime_ = false;
        targetCps_ = 0.0;
    }

    void setTargetCps(double cps) {
        targetCps_ = (std::isfinite(cps) && cps > 0.0) ? cps : 0.0;
    }

    void assistStart(double t) {
        if (!std::isfinite(t)) {
            resetAssist();
            return;
        }
        assistRunning_ = true;
        hasAssistStart_ = true;
        assistStart_ = t;
        clickCount_ = 0;
        clickNext_ = 0;
        lastClickTime_ = 0.0;
        hasClickTime_ = false;
    }

    void assistClick(double t) {
        if (!std::isfinite(t)) return;
        if (!hasAssistStart_) {
            assistStart(t);
        }
        if (!assistRunning_) {
            assistRunning_ = true;
            hasAssistStart_ = true;
            assistStart_ = t;
        }
        if (t < assistStart_) return; // tick clock moved back: ignore this click
        if (hasClickTime_ && t <= lastClickTime_) return; // duplicate or out of order
        lastClickTime_ = t;
        hasClickTime_ = true;
        clicks_[clickNext_] = t;
        clickNext_ = (clickNext_ + 1) % kAssistClickWindow;
        clickCount_ = std::min(clickCount_ + 1, kAssistClickWindow);
    }

    void assistStop() { assistRunning_ = false; }

    void noteHandBack(double seconds) {
        if (!std::isfinite(seconds) || seconds < 0.0 || seconds > kMaxValidHandBack) return;
        handBacks_[handBackNext_] = seconds;
        handBackNext_ = (handBackNext_ + 1) % kHandBackWindow;
        handBackCount_ = std::min(handBackCount_ + 1, kHandBackWindow);
    }

    bool held() const { return button_.held(); }
    ButtonTracker const& button() const { return button_; }

    InputCalibrationStats snapshot(double now) const {
        InputCalibrationStats stats;
        stats.taps = tapCount_;

        if (tapCount_ >= 2) {
            double intervals[kTapWindow] = {};
            int count = 0;
            int start = (tapNext_ - tapCount_ + kTapWindow) % kTapWindow;
            for (int i = 1; i < tapCount_; ++i) {
                int a = (start + i - 1) % kTapWindow;
                int b = (start + i) % kTapWindow;
                double dt = taps_[b] - taps_[a];
                if (std::isfinite(dt) && dt > 0.0 && dt < kMaxRhythmGap) intervals[count++] = dt;
            }
            if (count >= kMinIntervals) {
                double sum = 0.0;
                for (int i = 0; i < count; ++i) sum += intervals[i];
                double mean = sum / count;
                double var = 0.0;
                for (int i = 0; i < count; ++i) {
                    double d = intervals[i] - mean;
                    var += d * d;
                }
                double stddev = std::sqrt(var / count);
                stats.timingReady = mean > 0.0;
                stats.meanIntervalMs = mean * 1000.0;
                stats.jitterMs = stddev * 1000.0;
                stats.stability = mean > 0.0 ? std::clamp(1.0 - stddev / mean, 0.0, 1.0) : 0.0;
            }
        }

        if (holdCount_ >= kMinHolds) {
            double sum = 0.0;
            for (int i = 0; i < holdCount_; ++i) sum += holds_[i];
            stats.holdReady = true;
            stats.meanHoldMs = sum / holdCount_ * 1000.0;
        }

        if (handBackCount_ >= kMinHandBacks) {
            double sum = 0.0;
            for (int i = 0; i < handBackCount_; ++i) sum += handBacks_[i];
            stats.handBackReady = true;
            stats.handBackMs = sum / handBackCount_ * 1000.0;
        }

        stats.targetCps = targetCps_;
        if (assistRunning_ && hasAssistStart_ && hasClickTime_ && std::isfinite(now) && now >= assistStart_ && targetCps_ > 0.0) {
            double age = now - assistStart_;
            double staleGap = std::max(0.75, 2.5 / targetCps_);
            bool fresh = now - lastClickTime_ <= staleGap;
            if (age >= kSyncWarmup && fresh) {
                // Half-open window: count clicks in (from, now]. During warm-up, skip the click
                // exactly at the takeover timestamp; otherwise short windows read high.
                double from = age < kSyncWindow ? assistStart_ : now - kSyncWindow;
                int recent = 0;
                for (int i = 0; i < clickCount_; ++i) {
                    double t = clicks_[i];
                    if (std::isfinite(t) && t > from && t <= now) ++recent;
                }
                stats.syncReady = true;
                stats.sentCps = recent / std::min(1.0, age);
            }
        }
        return stats;
    }

private:
    void clearTaps() {
        tapCount_ = 0;
        tapNext_ = 0;
    }

    void addTap(double t) {
        taps_[tapNext_] = t;
        tapNext_ = (tapNext_ + 1) % kTapWindow;
        tapCount_ = std::min(tapCount_ + 1, kTapWindow);
    }

    void addHold(double seconds) {
        holds_[holdNext_] = seconds;
        holdNext_ = (holdNext_ + 1) % kHoldWindow;
        holdCount_ = std::min(holdCount_ + 1, kHoldWindow);
    }

    void clearHandBacks() {
        handBackCount_ = 0;
        handBackNext_ = 0;
    }

    ButtonTracker button_;

    double taps_[kTapWindow] = {};
    int tapCount_ = 0;
    int tapNext_ = 0;
    bool hasPrevPress_ = false;
    double prevPressTime_ = 0.0;
    double pressTime_ = 0.0;
    bool holdOpen_ = false;

    double holds_[kHoldWindow] = {};
    int holdCount_ = 0;
    int holdNext_ = 0;

    double handBacks_[kHandBackWindow] = {};
    int handBackCount_ = 0;
    int handBackNext_ = 0;

    double clicks_[kAssistClickWindow] = {};
    int clickCount_ = 0;
    int clickNext_ = 0;
    double assistStart_ = 0.0;
    double lastClickTime_ = 0.0;
    double targetCps_ = 0.0;
    bool hasAssistStart_ = false;
    bool assistRunning_ = false;
    bool hasClickTime_ = false;
};

} // namespace aa
