#pragma once

// What the game half (main.cpp) and the control panel (panel.cpp) share.

#include "localization.hpp"

#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace aa {

// Live calibration numbers. Each `has*`/`*Ready` flag says the sample is large enough to show;
// the panel must show a placeholder instead of a misleading zero when it is false.
struct CalibrationView {
    bool timingReady = false;   // enough recent taps for rhythm numbers
    int taps = 0;               // taps counted in the recent window
    double meanIntervalMs = 0.0;
    double jitterMs = 0.0;      // standard deviation of tap intervals
    double stability = 0.0;     // 0..1, 1 = very steady
    bool holdReady = false;     // enough complete presses to estimate hold time
    double meanHoldMs = 0.0;
    bool driftReady = false;    // assist is holding a ship at a target height
    double shipDrift = 0.0;     // screen units from target, positive = above it
    bool syncReady = false;     // assist has been sending long enough to compare rates
    double targetCps = 0.0;
    double sentCps = 0.0;
    bool waveReady = false;     // controllable wave is active
    double waveHold = 0.5;      // measured physical hold share, 0..1
    double waveSlope = 0.0;     // requested screen slope, -1..1
    bool handBackReady = false; // enough clicks to estimate the hand-back delay
    double handBackMs = 0.0;

    bool operator==(CalibrationView const&) const = default;
};

struct LiveView {
    bool enabled = true;
    bool active = false;   // the assist has the button right now
    bool straight = false; // ...and is flying level
    bool inLevel = false;
    bool modeOn = false;   // the current gamemode is one it helps in
    double cps = 0.0;      // what it's spamming at
    double sent = 0.0;     // what it is really sending, clicks per real second (0 until it has been going for half a second)
    double yourCps = 0.0;  // how fast you're clicking
    char const* mode = "cube";
    char const* path = nullptr; // "Climbing" or "Falling" while the wave spam is tilted
    CalibrationView calib;
};

LiveView liveView();
std::deque<std::string> const& eventLog(); // newest at the back
unsigned eventCount();                     // total ever logged, to notice new lines
void clearLog();
void toggleAssist();
void togglePanel();
bool panelOpen(); // the control panel is on screen (the draggable pause button ignores touches then)

// The language picked in the mod's Language setting (main.cpp reads the setting).
Lang currentLanguage();

// A short message shown in Geode's notification style, in the bundled Inter font so accents
// and Cyrillic draw cleanly in every language.
enum class ToastKind { Info, Success, Warning };
void toast(TextId id, ToastKind kind, float seconds);
bool toastInPanel(TextId id, ToastKind kind, float seconds); // in the panel's own style; false while it is closed

// Put a bitmap font on a label whatever its Geode version calls the setter.
// Geode 6 uses geode::Label::setFont; Geode 5 uses CCLabelBMFont's font file setter.
template <class LabelT>
inline void setLabelFont(LabelT* label, char const* font) {
    if (!label || !font) return;
    if constexpr (requires { label->setFont(font); }) label->setFont(font);
    else if constexpr (requires { label->setFntFile(font); }) label->setFntFile(font);
    else if constexpr (requires { label->setFNTFile(font); }) label->setFNTFile(font);
}

// Per-level profiles (main.cpp). A level with its own profile loads it; a level without one uses
// the settings you used last. Leaving a level keeps your settings and makes them the default.
// The panel calls these when it saves, resets or closes.
constexpr float kProfileSaveInterval = .75f; // seconds between checks for changed settings
bool levelProfileAvailable();
bool saveLevelProfileNow();
void flushLevelProfile();
bool resetLevelProfileToDefault();
void refreshDefaultProfile();

struct SavedLevelProfile {
    std::string key;
    std::string name;
    int trigger = 8;
};
std::vector<SavedLevelProfile> savedLevelProfiles(); // sorted by level name
bool deleteSavedLevelProfile(std::string const& key);
std::size_t clearSavedLevelProfiles();

} // namespace aa
