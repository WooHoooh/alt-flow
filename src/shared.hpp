#pragma once

// What the game half (main.cpp) and the control panel (panel.cpp) share.

#include <cstddef>
#include <deque>
#include <string>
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
