#pragma once

// What the game half (main.cpp) and the control panel (panel.cpp) share.

#include "localization.hpp"

#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace aa {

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

// A short message shown in Geode's notification style. English uses Geode's own font;
// other languages swap in the bundled Noto Sans font so accents and Cyrillic draw cleanly.
enum class ToastKind { Info, Success, Warning };
void toast(TextId id, ToastKind kind, float seconds);

// Put a bitmap font on a label whatever its Geode version calls the setter.
// Geode 6 uses geode::Label::setFont; Geode 5 uses CCLabelBMFont's font file setter.
template <class LabelT>
inline void setLabelFont(LabelT* label, char const* font) {
    if (!label || !font) return;
    if constexpr (requires { label->setFont(font); }) label->setFont(font);
    else if constexpr (requires { label->setFntFile(font); }) label->setFntFile(font);
    else if constexpr (requires { label->setFNTFile(font); }) label->setFNTFile(font);
}

// Per-level profiles (main.cpp). A level keeps its own gameplay settings; a level without one
// uses the default. The panel calls these when it saves, resets or closes.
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
