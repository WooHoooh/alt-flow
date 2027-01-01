// Alt Flow: while you spam the jump button at or above the trigger rate, it takes the
// button over and clicks at a steady rate on the tick grid (240 per second, measured from the game).
// Stop spamming and control goes straight back to you.

#include "assist.hpp"
#include "input_logic.hpp"
#include "level_profiles.hpp"
#include "shared.hpp"
#include "terrain.hpp"
#include "wave_assist.hpp"
#include "discord/presence.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Notification.hpp>

#include <chrono>
#include <cstdint>
#include <string_view>

using namespace geode::prelude;

namespace {

enum Mode { Cube, Ship, Ball, Ufo, Wave, Robot, Spider, Swing, ModeCount };
constexpr char const* kModeKeys[ModeCount] = {"cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"};
constexpr char const* kModeSettingKeys[ModeCount] = {
    "mode-cube", "mode-ship", "mode-ball", "mode-ufo", "mode-wave", "mode-robot", "mode-spider", "mode-swing",
};
constexpr char const* kCpsSettingKeys[ModeCount] = {
    "target-cps", "cps-ship", "target-cps", "cps-ufo", "cps-wave", "target-cps", "target-cps", "cps-swing",
};

Mode modeOf(PlayerObject* p) {
    if (!p) return Cube;
    if (p->m_isShip) return Ship;
    if (p->m_isBall) return Ball;
    if (p->m_isBird) return Ufo;
    if (p->m_isDart) return Wave;
    if (p->m_isRobot) return Robot;
    if (p->m_isSpider) return Spider;
    if (p->m_isSwing) return Swing;
    return Cube;
}

// settings, refreshed on every press of yours (the assist only runs while you press)
struct Config {
    bool enabled = true;
    double trigger = 8.0;
    bool quickStart = false;
    bool matchYou = false;
    bool straight = true;
    bool lookAhead = true; // see walls and slopes coming and fly around them
    double hold = .5;
    int wavePath = 0;        // wave spam: 0 level, +1 climbing, -1 falling
    double waveAngle = 20.0; // degrees, for climbing and falling
    bool waveControl = false; // Controllable wave: how you click steers it
    bool modeOn[ModeCount] = {};
    double modeCps[ModeCount] = {};
    bool showCps = true;
    aa::Lang language = aa::Lang::English;
} g_cfg;

aa::Detector g_detector;
aa::Rhythm g_rhythm;
aa::pilot::Pilot g_pilot; // flies the wave, ship, ufo and swing
aa::pilot::Guard g_guard; // watches the clicks that are not the pilot's
aa::Terrain g_terrain;    // the walls of the level being played
void* g_terrainOwner = nullptr;
aa::wave::Controller g_wave;
aa::InputMonitor g_input;
aa::TickClock g_clock; // counts of m_currentProgress per real second, for the steady rhythm
aa::TickClock g_steps; // physics steps per real second, for the pilot: 240 unless the game runs another tick rate
unsigned g_step = 0;
unsigned g_tickGap = 1; // how far m_currentProgress moves in one physics step
aa::RateMeter g_sent;  // clicks the assist really sent
unsigned g_clockTick = ~0u;
int g_sinceSwitch = 1 << 16; // physics steps since the game's button last changed

// How the player moved in the last physics step.
struct Motion {
    double x = 0.0, y = 0.0, dx = 0.0, dy = 0.0;
    bool known = false;  // there is a step before this one
    bool jumped = false; // a teleport, so the old height means nothing
    void see(double nx, double ny) {
        double const stepX = nx - x, stepY = ny - y;
        jumped = known && (std::abs(stepX) > 30.0 || std::abs(stepY) > 40.0);
        dy = known && !jumped ? stepY : 0.0;
        if (known && !jumped && std::abs(stepX) > .1) dx = stepX;
        x = nx;
        y = ny;
        known = true;
    }
} g_motion;
bool g_active = false;
bool g_down = false;     // what the assist last told the game
bool g_sending = false;
bool g_userHeld = false; // your finger, so control is handed back in the right state
unsigned g_lastTick = ~0u;
double g_cps = 0.0;      // what the assist is spamming at right now
double g_since = 0.0;    // when it took over
double g_stoppedAt = -1e9;
int g_clicks = 0;        // clicks it made since then
int g_lastMode = -1;
bool g_pausing = false;  // the game is opening its pause menu right now

// per-level profiles
aa::ProfileStore g_profiles;
aa::ProfileValues g_profileSaved; // what is already stored for the level being played
std::string g_profileKey;
std::string g_profileName;
void* g_profileOwner = nullptr; // the PlayLayer that opened this profile; set means a level is open
float g_profilePoll = aa::kProfileSaveInterval;
bool g_profileWarnedFull = false;
bool g_profilesLoaded = false;

std::deque<std::string> g_log;
unsigned g_logCount = 0;

template <class... Args>
void note(aa::TextId id, Args&&... args) {
    auto lang = aa::currentLanguage();
    g_log.push_back(fmt::format(fmt::runtime(aa::text(lang, id)), std::forward<Args>(args)...));
    if (g_log.size() > 40) g_log.pop_front();
    ++g_logCount;
}

double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

void readSettings() {
    auto mod = Mod::get();
    g_cfg.enabled = mod->getSettingValue<bool>("enabled");
    g_cfg.trigger = static_cast<double>(mod->getSettingValue<int64_t>("trigger-cps"));
    g_cfg.quickStart = mod->getSettingValue<bool>("quick-start");
    g_cfg.matchYou = mod->getSettingValue<std::string>("rhythm") == "match your speed";
    auto handBack = mod->getSettingValue<std::string>("hand-back");
    g_detector.eager = handBack == "original" ? 0.0 : 1.3;
    g_cfg.straight = mod->getSettingValue<bool>("go-straight");
    g_cfg.lookAhead = mod->getSettingValue<bool>("look-ahead");
    g_cfg.hold = mod->getSettingValue<int64_t>("hold-percent") / 100.0;
    auto path = mod->getSettingValue<std::string>("wave-path");
    g_cfg.wavePath = path == "up" ? 1 : path == "down" ? -1 : 0;
    g_cfg.waveAngle = static_cast<double>(mod->getSettingValue<int64_t>("wave-angle"));
    g_cfg.waveControl = mod->getSettingValue<bool>("wave-control");
    g_cfg.showCps = mod->getSettingValue<bool>("show-cps");
    g_cfg.language = aa::langFromKey(mod->getSettingValue<std::string>("language"));
    double other = static_cast<double>(mod->getSettingValue<int64_t>("target-cps"));
    for (int m = 0; m < ModeCount; ++m) {
        g_cfg.modeOn[m] = mod->getSettingValue<bool>(kModeSettingKeys[m]);
        g_cfg.modeCps[m] = other;
    }
    for (int m : {Ship, Wave, Ufo, Swing}) {
        g_cfg.modeCps[m] = static_cast<double>(mod->getSettingValue<int64_t>(kCpsSettingKeys[m]));
    }
}

// Let panel or Geode-settings changes reach the assist and its labels without waiting for a
// real Jump press, without reading every setting on every tick.
void refreshSettingsIfDue(double t) {
    constexpr double interval = 0.1;
    static double last = -1e9;
    if (t - last < interval) return;
    last = t;
    readSettings();
}

// ---- per-level profiles ----
// A profile is the set of gameplay settings the panel edits. Theme, panel size, the CPS label and
// the keys stay global; they describe the mod, not how a level is played.

aa::ProfileValues captureProfileValues() {
    auto* mod = Mod::get();
    aa::ProfileValues v;
    v.enabled = mod->getSettingValue<bool>("enabled");
    v.trigger = static_cast<int>(mod->getSettingValue<int64_t>("trigger-cps"));
    v.quickStart = mod->getSettingValue<bool>("quick-start");
    v.handBack = mod->getSettingValue<std::string>("hand-back");
    v.goStraight = mod->getSettingValue<bool>("go-straight");
    v.rhythm = mod->getSettingValue<std::string>("rhythm");
    v.hold = static_cast<int>(mod->getSettingValue<int64_t>("hold-percent"));
    v.cpsShip = static_cast<int>(mod->getSettingValue<int64_t>("cps-ship"));
    v.cpsWave = static_cast<int>(mod->getSettingValue<int64_t>("cps-wave"));
    v.cpsUfo = static_cast<int>(mod->getSettingValue<int64_t>("cps-ufo"));
    v.cpsSwing = static_cast<int>(mod->getSettingValue<int64_t>("cps-swing"));
    v.targetCps = static_cast<int>(mod->getSettingValue<int64_t>("target-cps"));
    v.waveControl = mod->getSettingValue<bool>("wave-control");
    v.wavePath = mod->getSettingValue<std::string>("wave-path");
    v.waveAngle = static_cast<int>(mod->getSettingValue<int64_t>("wave-angle"));
    for (int i = 0; i < aa::kProfileModeCount; ++i) v.modes[i] = mod->getSettingValue<bool>(aa::kProfileModeKeys[i]);
    return v;
}

template <class T>
void setProfileSetting(char const* key, T const& value) {
    auto* mod = Mod::get();
    if (mod->getSettingValue<T>(key) != value) mod->setSettingValue<T>(key, value);
}

void applyProfileValues(aa::ProfileValues const& v) {
    setProfileSetting<bool>("enabled", v.enabled);
    setProfileSetting<int64_t>("trigger-cps", static_cast<int64_t>(v.trigger));
    setProfileSetting<bool>("quick-start", v.quickStart);
    setProfileSetting<std::string>("hand-back", v.handBack);
    setProfileSetting<bool>("go-straight", v.goStraight);
    setProfileSetting<std::string>("rhythm", v.rhythm);
    setProfileSetting<int64_t>("hold-percent", static_cast<int64_t>(v.hold));
    setProfileSetting<int64_t>("cps-ship", static_cast<int64_t>(v.cpsShip));
    setProfileSetting<int64_t>("cps-wave", static_cast<int64_t>(v.cpsWave));
    setProfileSetting<int64_t>("cps-ufo", static_cast<int64_t>(v.cpsUfo));
    setProfileSetting<int64_t>("cps-swing", static_cast<int64_t>(v.cpsSwing));
    setProfileSetting<int64_t>("target-cps", static_cast<int64_t>(v.targetCps));
    setProfileSetting<bool>("wave-control", v.waveControl);
    setProfileSetting<std::string>("wave-path", v.wavePath);
    setProfileSetting<int64_t>("wave-angle", static_cast<int64_t>(v.waveAngle));
    for (int i = 0; i < aa::kProfileModeCount; ++i) setProfileSetting<bool>(aa::kProfileModeKeys[i], v.modes[i]);
    readSettings();
}

void saveLevelProfiles() {
    Mod::get()->setSavedValue<std::string>("level-profiles-v1", g_profiles.serialize());
}

void loadLevelProfiles() {
    if (g_profilesLoaded) return;
    g_profilesLoaded = true;
    auto* mod = Mod::get();
    auto raw = mod->getSavedValue<std::string>("level-profiles-v1", "");
    bool ok = false;
    g_profiles = aa::ProfileStore::parse(raw, ok);
    if (!raw.empty() && !ok) {
        if (raw.size() <= aa::ProfileStore::kMaxText) {
            mod->setSavedValue<std::string>("level-profiles-v1-backup", raw);
            note(aa::TextId::LogProfilesReadFailed);
        }
        else note(aa::TextId::LogProfilesTooLarge);
    }
    if (!g_profiles.hasDefaults()) {
        g_profiles.setDefaults(captureProfileValues());
        saveLevelProfiles();
    }
    // The game closed while a level was running (or crashed). Clear the flag but keep the
    // settings on disk: they are the ones the player was using, so the next level uses them too.
    if (mod->getSavedValue<bool>("level-profile-active", false)) {
        mod->setSavedValue<bool>("level-profile-active", false);
    }
}

std::uint64_t profileHash(std::string_view text, std::uint64_t hash = 14695981039346656037ull) {
    for (unsigned char c : text) { // FNV-1a: small, fast and stable across builds
        hash ^= c;
        hash *= 1099511628211ull;
    }
    return hash;
}

// A level is identified by its own ID, never by its name. A level saved on the device gets its ID
// from the save file, so it gets its own name space: it can have the same number as an online
// level. Levels without an ID key on a hash of their name and level data. The platformer flag is
// part of every key, so classic and platformer cannot share a profile.
std::string profileKeyFor(GJGameLevel* level) {
    if (!level) return {};
    bool platformer = level->isPlatformer();
    bool local = level->m_levelType == GJLevelType::Saved || level->m_levelType == GJLevelType::Editor;
    int id = static_cast<int>(level->m_levelID);
    if (id > 0) return fmt::format("{}-{}{}", local ? "localid" : "id", id, platformer ? "-p" : "-c");
    auto hash = profileHash(level->m_levelName);
    hash = profileHash(level->m_levelString, hash);
    return fmt::format("local-{:016x}{}", hash, platformer ? "-p" : "-c");
}

bool profileFlush(void* owner, bool force) {
    if (!g_profileOwner || owner != g_profileOwner) return false;
    auto values = captureProfileValues();
    if (!force && values == g_profileSaved) return false;
    if (values == g_profiles.defaults()) { // the default needs no profile of its own
        if (g_profiles.remove(g_profileKey)) saveLevelProfiles();
        g_profileSaved = values;
        return true;
    }
    if (!g_profiles.put({g_profileKey, g_profileName, values})) {
        if (!g_profileWarnedFull) {
            g_profileWarnedFull = true;
            note(aa::TextId::LogTooManyProfiles);
            aa::toast(aa::TextId::NotifProfileLimit, aa::ToastKind::Warning, 2.f);
        }
        return false;
    }
    g_profileSaved = values;
    saveLevelProfiles();
    return true;
}

void profileBegin(GJGameLevel* level, void* owner) {
    if (!level) return;
    if (g_profileOwner == owner) return; // this level already has its profile
    if (!g_profilesLoaded) loadLevelProfiles();
    // A level that is still open saves itself first. The settings in use now (set in the menu or
    // in the last level) become the default before this level's own profile, if any, applies.
    if (g_profileOwner) {
        profileFlush(g_profileOwner, false);
        g_profileOwner = nullptr;
        g_profileKey.clear();
        g_profileName.clear();
    }
    aa::refreshDefaultProfile();
    g_profileOwner = owner;
    g_profileKey = profileKeyFor(level);
    g_profileName = aa::cleanProfileName(level->m_levelName);
    if (g_profileName.empty()) g_profileName = g_profileKey;
    auto const* saved = g_profiles.find(g_profileKey);
    auto values = saved ? saved->values : g_profiles.defaults();
    applyProfileValues(values);
    g_profileSaved = values;
    g_profilePoll = aa::kProfileSaveInterval;
    g_profileWarnedFull = false;
    Mod::get()->setSavedValue<bool>("level-profile-active", true);
}

void profileEnd(void* owner) {
    if (!g_profileOwner || owner != g_profileOwner) return;
    profileFlush(owner, false);
    g_profileOwner = nullptr; // no longer a level: a late flush must not touch this profile
    g_profileKey.clear();
    g_profileName.clear();
    // Keep the settings the player was using and save them as the default, so a change made in one
    // level carries over to the next instead of going back to an older default.
    aa::refreshDefaultProfile();
    Mod::get()->setSavedValue<bool>("level-profile-active", false);
    aa::discord::leaveLevel();
}

void profilePollTick(float dt, void* owner) {
    if (!g_profileOwner || owner != g_profileOwner) return;
    g_profilePoll -= dt;
    if (g_profilePoll > 0.f) return;
    g_profilePoll = aa::kProfileSaveInterval;
    profileFlush(owner, false);
}

void send(GJBaseGameLayer* layer, bool down, bool countAsAssist = true) {
    if (down != g_down) g_sinceSwitch = 0;
    g_down = down;
    auto queued = layer->m_queuedButtons.size();
    g_sending = true;
    layer->handleButton(down, static_cast<int>(PlayerButton::Jump), true);
    g_sending = false;
    if (countAsAssist) {
        g_clicks += down;
        if (down) {
            double t = now();
            g_sent.click(t);
            g_input.assistClick(t);
        }
    }
    // GD's queued input modes stamp inputs with wall-clock time; pin ours to this tick
    if (layer->m_queuedButtons.size() > queued) layer->m_queuedButtons.back().m_timestamp = layer->m_timestamp;
}

// Forget everything about the attempt. Used when a level ends, restarts or leaves the scene:
// nothing is sent to the layer, so a teardown cannot receive a stray release.
void clearAssistState() {
    g_active = false;
    g_down = false;
    g_sending = false;
    g_userHeld = false;
    g_detector.reset();
    g_rhythm = aa::Rhythm{};
    g_wave.reset();
    g_pilot.reset();
    g_guard.reset();
    g_input.reset();
    g_motion = Motion{};
    g_sinceSwitch = 1 << 16;
    g_lastTick = ~0u;
    g_clockTick = ~0u;
    g_cps = 0.0;
    g_since = 0.0;
    g_stoppedAt = -1e9;
    g_clicks = 0;
    g_lastMode = -1;
    g_sent.reset(now());
}

// The objects go away with the level, so nothing may point at them after it.
void forgetTerrain() {
    g_terrain.clear();
    g_terrainOwner = nullptr;
}

void stop(GJBaseGameLayer* layer, std::string const& why) {
    if (!g_active) return;
    double t = now();
    g_active = false;
    g_wave.pause(); // the steered pulse train starts fresh next time
    g_pilot.reset();
    g_guard.reset();
    g_input.assistStop();
    g_stoppedAt = t;
    if (why.empty() && !g_input.held() && g_input.button().hasTime()) {
        g_input.noteHandBack(t - g_input.button().lastTime());
    }
    note(aa::TextId::LogHandedBack, why, t - g_since, g_clicks);
    if (g_down != g_userHeld) send(layer, g_userHeld, false);
}

bool flyingMode(Mode m) {
    return m == Ship || m == Wave || m == Ufo || m == Swing;
}

// Which way an automatic wave path is set: +1 climbing, -1 falling, 0 level. Only ever for the wave.
int autoTilt(Mode m) {
    return m == Wave ? g_cfg.wavePath : 0;
}

// Which way the steered wave is bending right now, from the hold share your clicks ask for:
// +1 climbing, -1 falling, 0 level. Only for the display: the motion comes from the pulse train.
// With flipped gravity, holding moves the wave down on screen, so the sign is reversed.
int steerDir(PlayerObject* p) {
    // Use the last measured hold share, so the path display stays stable while the game is paused.
    double d = g_wave.requestedHoldShare();
    int dir = d > 0.56 ? 1 : d < 0.44 ? -1 : 0;
    return p && p->m_isUpsideDown ? -dir : dir;
}

// Which way the assist is flying the wave right now, for the CPS label and the Live page.
int waveDir(PlayerObject* p) {
    Mode mode = modeOf(p);
    if (mode == Wave && g_cfg.waveControl) return steerDir(p);
    return autoTilt(mode);
}

// True while the assist holds a wave level: a steered wave in the middle of its range, or an
// automatic wave with Go straight on.
bool flyingLevel(Mode mode, int dir) {
    if (dir != 0) return false;
    if (mode == Wave && g_cfg.waveControl) return true;
    return g_cfg.straight && flyingMode(mode);
}

// the rise per run that tilt asks for
double tiltSlope(int tilt) {
    return tilt * std::tan(g_cfg.waveAngle * 3.14159265358979323846 / 180.0);
}

aa::pilot::Craft craftOf(Mode mode) {
    switch (mode) {
        case Ship: return aa::pilot::Craft::Ship;
        case Ufo: return aa::pilot::Craft::Ufo;
        case Swing: return aa::pilot::Craft::Swing;
        default: return aa::pilot::Craft::Wave;
    }
}

// What the pilot and the guard see of the game in one step.
struct Sight {
    aa::pilot::State state;
    aa::pilot::Craftwork craft;
    aa::pilot::Course course;
    std::vector<aa::pilot::Wall> const* walls = nullptr;
    double lo = -1e6, hi = 1e6;
    bool mirrored = false; // a player that runs to the left sees a mirrored level
};

Sight sightOf(PlayerObject* p, Mode mode, float dt, double slope) {
    static std::vector<aa::pilot::Wall> const open;
    Sight s;
    s.walls = &open;
    s.mirrored = g_motion.dx < 0.0;
    s.craft.craft = craftOf(mode);
    s.craft.mini = p->m_vehicleSize < .85f;
    s.craft.up = p->m_isUpsideDown ? -1.0 : 1.0;
    s.craft.dx = std::max(.1, std::abs(g_motion.dx));
    s.craft.rise = s.craft.dx * (s.craft.mini ? 2.0 : 1.0);
    s.craft.half = p->getObjectRect().size.height * .5;
    s.craft.tps = dt > 0.f ? 1.0 / dt : 240.0;
    s.state = {s.mirrored ? -g_motion.x : g_motion.x, g_motion.y, g_motion.dy, g_down, g_sinceSwitch};
    s.course.slope = slope;
    s.course.period = g_steps.tps / g_cps;
    return s;
}

// Adds the walls ahead.
void lookAhead(Sight& s, GJBaseGameLayer* layer, PlayerObject* p) {
    if (g_terrainOwner != layer) {
        g_terrain.load(layer->m_objects);
        g_terrainOwner = layer;
    }
    float const x = p->getPositionX(), back = 40.f;
    float const ahead = static_cast<float>(s.craft.dx * (aa::pilot::kHorizon + aa::pilot::Guard::kAhead + 4));
    s.walls = &g_terrain.around(s.mirrored ? x - ahead : x - back, s.mirrored ? x + back : x + ahead, p->getPositionY(), s.mirrored);
    double const lo = layer->getMinPortalY() + s.craft.half, hi = layer->getMaxPortalY() - s.craft.half;
    if (hi > lo) s.lo = lo, s.hi = hi;
}

// The pilot has the button: a line to fly on, and the clicks that stay on it without touching anything.
int flyTick(GJBaseGameLayer* layer, PlayerObject* p, Mode mode, float dt, double slope) {
    if (!g_pilot.running() || g_motion.jumped) g_pilot.start(g_motion.y);
    auto s = sightOf(p, mode, dt, slope);
    if (g_cfg.lookAhead && g_pilot.needsLook(s.state, s.craft, s.course)) lookAhead(s, layer, p);
    bool const want = g_pilot.step(s.state, s.craft, s.course, *s.walls, s.lo, s.hi);
    return want == g_down ? 0 : want ? 1 : -1;
}

// Clicks that are not the pilot's (`action`): they pass while they leave a way through the walls
// ahead. `later(i, down)` plays them on: what they do i steps from now. `slope` is where they lead.
template <class Later>
int guardTick(GJBaseGameLayer* layer, PlayerObject* p, Mode mode, float dt, int action, double slope, Later later) {
    if (!g_cfg.lookAhead) {
        g_guard.reset();
        g_pilot.reset();
        return action;
    }
    if (g_guard.tick()) {
        auto s = sightOf(p, mode, dt, slope);
        lookAhead(s, layer, p);
        auto clicks = [&](int i, bool down) {
            int const act = i == 0 ? action : later(i, down);
            return act ? act > 0 : down;
        };
        g_guard.look(s.state, s.craft, s.course, clicks, *s.walls, s.lo, s.hi, mode == Wave && g_cfg.waveControl);
        if (!g_guard.taken()) g_pilot.reset(); // the next time it starts from the height it finds
    }
    return g_guard.taken() ? flyTick(layer, p, mode, dt, g_guard.slope()) : action;
}

// One tick of the assist: +1 press, -1 release, 0 nothing. Your own steering, the pilot, or a
// steady rhythm.
int stepAssist(GJBaseGameLayer* layer, PlayerObject* p, unsigned tick, double t, float dt) {
    Mode mode = modeOf(p);
    double period = g_clock.tps / g_cps; // in ticks
    // Controllable wave: your own clicks set the target hold share and the pulse train follows it.
    if (mode == Wave && g_cfg.waveControl) {
        double const up = p->m_isUpsideDown ? -1.0 : 1.0;
        g_wave.observeMotion(p->getPositionX(), p->getPositionY(), up, g_down); // optional readings only; they never change clicks
        int const action = g_wave.step(tick, t, period, g_down);
        double const share = g_wave.requestedHoldShare(), steep = p->m_vehicleSize < .85f ? 2.0 : 1.0;
        return guardTick(layer, p, mode, dt, action, (2.0 * share - 1.0) * steep * up, [=, wave = g_wave](int i, bool down) mutable {
            return wave.step(tick + g_tickGap * i, t + i / g_steps.tps, period, down);
        });
    }
    g_wave.pause(); // any other mode uses the automatic paths below
    if (flyingMode(mode) && (g_cfg.straight || autoTilt(mode))) return flyTick(layer, p, mode, dt, tiltSlope(autoTilt(mode)));
    if (g_rhythm.held != g_down) { // the last click came from somewhere else
        g_rhythm.held = g_down;
        g_rhythm.releaseAt = tick;
    }
    int const action = g_rhythm.step(tick, period, g_cfg.hold);
    if (flyingMode(mode)) {
        return guardTick(layer, p, mode, dt, action, 0.0, [=, rhythm = g_rhythm](int i, bool) mutable {
            return rhythm.step(tick + g_tickGap * i, period, g_cfg.hold);
        });
    }
    g_pilot.reset();
    return action;
}

double cpsFor(Mode mode) {
    return g_cfg.matchYou ? std::clamp(g_detector.rate(), 2.0, 60.0) : g_cfg.modeCps[mode];
}

bool helpsHere(PlayLayer* pl) {
    return pl && pl->m_player1 && g_cfg.enabled && g_cfg.modeOn[modeOf(pl->m_player1)];
}

} // namespace

aa::LiveView aa::liveView() {
    double t = now();
    refreshSettingsIfDue(t);
    LiveView v;
    v.enabled = g_cfg.enabled;
    v.active = g_active;
    v.cps = g_cps;
    v.sent = g_active ? g_sent.rate(t) : 0.0;
    v.yourCps = g_detector.alive(t, 1.0) ? g_detector.rate() : 0.0;

    auto stats = g_input.snapshot(t);
    v.calib.timingReady = stats.timingReady;
    v.calib.taps = stats.taps;
    v.calib.meanIntervalMs = stats.meanIntervalMs;
    v.calib.jitterMs = stats.jitterMs;
    v.calib.stability = stats.stability;
    v.calib.holdReady = stats.holdReady;
    v.calib.meanHoldMs = stats.meanHoldMs;
    v.calib.handBackReady = stats.handBackReady;
    v.calib.handBackMs = stats.handBackMs;
    v.calib.targetCps = stats.targetCps > 0.0 ? stats.targetCps : (g_active ? g_cps : 0.0);
    v.calib.sentCps = stats.sentCps;
    v.calib.syncReady = g_active && stats.syncReady;

    if (auto pl = PlayLayer::get(); pl && pl->m_player1) {
        PlayerObject* p = pl->m_player1;
        Mode m = modeOf(p);
        v.inLevel = true;
        v.mode = kModeKeys[m];
        v.modeOn = g_cfg.modeOn[m];
        if (g_active) {
            int dir = waveDir(p);
            v.straight = flyingLevel(m, dir);
            if (dir != 0) v.path = aa::text(g_cfg.language, dir > 0 ? aa::TextId::PathClimbing : aa::TextId::PathFalling);
            if (m == Wave && g_cfg.waveControl) {
                v.calib.waveReady = true;
                v.calib.waveHold = g_wave.requestedHoldShare(); // last stepped value, stable while paused
                v.calib.waveSlope = g_wave.requestedScreenSlope(p->m_isUpsideDown ? -1.0 : 1.0);
            }
            if (m == Ship && g_pilot.running()) {
                v.calib.driftReady = true;
                v.calib.shipDrift = p->getPositionY() - g_pilot.line();
            }
        }
    }
    return v;
}

std::deque<std::string> const& aa::eventLog() { return g_log; }
unsigned aa::eventCount() { return g_logCount; }
void aa::clearLog() { g_log.clear(); ++g_logCount; }

bool aa::levelProfileAvailable() {
    // The panel only needs a level to offer the buttons. Some builds never run the level setup that
    // starts a profile, so a level that is open counts too: Save and Reset take the profile then.
    return g_profileOwner != nullptr || PlayLayer::get() != nullptr;
}

bool aa::saveLevelProfileNow() {
    if (g_profileOwner) return profileFlush(g_profileOwner, true);
    auto pl = PlayLayer::get();
    if (!pl || !pl->m_level) return false;
    auto values = captureProfileValues(); // what the panel shows now
    profileBegin(pl->m_level, pl);        // take the level; this loads the profile it has
    applyProfileValues(values);           // ...so put the panel's values back before saving them
    return profileFlush(pl, true);
}

void aa::flushLevelProfile() {
    if (g_profileOwner) profileFlush(g_profileOwner, false);
}

bool aa::resetLevelProfileToDefault() {
    if (!g_profileOwner) {
        if (auto pl = PlayLayer::get(); pl && pl->m_level) profileBegin(pl->m_level, pl);
    }
    if (!g_profileOwner) return false;
    if (g_profiles.remove(g_profileKey)) saveLevelProfiles();
    applyProfileValues(g_profiles.defaults());
    g_profileSaved = g_profiles.defaults();
    return true;
}

void aa::refreshDefaultProfile() {
    if (!g_profilesLoaded || g_profileOwner) return; // an open level owns its own settings
    auto values = captureProfileValues();
    if (values == g_profiles.defaults()) return;
    g_profiles.setDefaults(values);
    saveLevelProfiles();
}

std::vector<aa::SavedLevelProfile> aa::savedLevelProfiles() {
    if (!g_profilesLoaded) loadLevelProfiles();
    std::vector<SavedLevelProfile> out;
    out.reserve(g_profiles.size());
    for (auto const& [key, profile] : g_profiles.levels()) out.push_back({key, profile.name, profile.values.trigger});
    auto lower = [](std::string s) {
        for (char& c : s) {
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }
        return s;
    };
    std::sort(out.begin(), out.end(), [&](SavedLevelProfile const& a, SavedLevelProfile const& b) {
        std::string an = lower(a.name), bn = lower(b.name);
        if (an != bn) return an < bn;
        return a.key < b.key;
    });
    return out;
}

bool aa::deleteSavedLevelProfile(std::string const& key) {
    if (!g_profilesLoaded) loadLevelProfiles();
    if (!g_profileOwner) {
        if (auto pl = PlayLayer::get(); pl && pl->m_level) profileBegin(pl->m_level, pl);
    }
    if (!g_profiles.remove(key)) return false;
    saveLevelProfiles();
    if (g_profileOwner && key == g_profileKey) {
        applyProfileValues(g_profiles.defaults());
        g_profileSaved = g_profiles.defaults();
    }
    return true;
}

std::size_t aa::clearSavedLevelProfiles() {
    if (!g_profilesLoaded) loadLevelProfiles();
    if (!g_profileOwner) {
        if (auto pl = PlayLayer::get(); pl && pl->m_level) profileBegin(pl->m_level, pl);
    }
    std::size_t removed = g_profiles.clearLevels();
    if (removed == 0) return 0;
    saveLevelProfiles();
    if (g_profileOwner) {
        applyProfileValues(g_profiles.defaults());
        g_profileSaved = g_profiles.defaults();
    }
    return removed;
}

void aa::toggleAssist() {
    bool on = !Mod::get()->getSettingValue<bool>("enabled");
    Mod::get()->setSettingValue<bool>("enabled", on);
    g_cfg.enabled = on;
    note(on ? aa::TextId::LogAssistOn : aa::TextId::LogAssistOff);
    aa::toast(on ? aa::TextId::NotifAltFlowOn : aa::TextId::NotifAltFlowOff, aa::ToastKind::Info, .8f);
}

aa::Lang aa::currentLanguage() {
    return aa::langFromKey(Mod::get()->getSettingValue<std::string>("language"));
}

$on_mod(Loaded) {
    loadLevelProfiles();
}

#ifdef GEODE_IS_DESKTOP
// Desktop hotkeys. If a Geode release changes how keybind settings are listened to, the mod still builds
// (just without the hotkeys) instead of failing; the panel still opens from the pause menu.
template <class Probe>
void installHotkeys(Probe probe) {
    if constexpr (requires { listenForKeybindSettingPresses("toggle-key", probe); }) {
        listenForKeybindSettingPresses("toggle-key", [](auto const&, bool down, bool repeat, double) {
            if (down && !repeat) aa::toggleAssist();
        });
        listenForKeybindSettingPresses("panel-key", [](auto const&, bool down, bool repeat, double) {
            if (down && !repeat) aa::togglePanel();
        });
    }
}

$on_mod(Loaded) { // phones have no keyboard: the panel opens from the pause menu there
    installHotkeys([](auto const&, bool, bool, double) {});
}
#endif

// The assist takes the button. `clicked`: a press of yours started it and counts as its first click, so
// there is no gap. Otherwise a portal brought you into a mode it helps in while you were spamming.
void takeOver(PlayerObject* p, unsigned tick, double t, int needed, bool clicked) {
    Mode mode = modeOf(p);
    g_active = true;
    g_cps = cpsFor(mode);
    bool steer = mode == Wave && g_cfg.waveControl;
    int tilt = autoTilt(mode);
    g_rhythm.start(tick);
    if (steer) g_wave.pause(); // the first steered tick takes the button from the click
    else if (clicked) g_rhythm.step(tick, g_clock.tps / g_cps, g_cfg.hold);
    g_pilot.reset();
    g_guard.reset();
    g_sent.reset(t);
    g_input.assistStart(t);
    if (clicked) {
        g_sent.click(t);
        g_input.assistClick(t);
    }
    g_input.setTargetCps(g_cps);
    g_down = clicked || g_userHeld;
    g_sinceSwitch = 1 << 16; // the pilot may let go of your click at once
    g_lastTick = ~0u;
    g_since = t;
    g_clicks = clicked ? 1 : 0;
    g_lastMode = mode;
    bool level = !steer && tilt == 0 && g_cfg.straight && flyingMode(mode);
    auto lang = g_cfg.language;
    auto suffix = steer ? aa::TextId::LogSteering : tilt > 0 ? aa::TextId::LogClimbing : tilt < 0 ? aa::TextId::LogFalling
                : level ? aa::TextId::LogFlyingStraight : aa::TextId::None;
    note(aa::TextId::LogTookOver, g_detector.rate(needed), aa::modeText(lang, static_cast<int>(mode)), aa::text(lang, suffix));
}

class $modify(AAGameLayer, GJBaseGameLayer) {
    static void onModify(auto& self) {
        // see your raw clicks before input buffers (like afterflow) do anything with them
        (void)self.setHookPriority("GJBaseGameLayer::handleButton", Priority::VeryEarly);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto pl = PlayLayer::get();
        // Player 2 Jumps are not part of the assist state: pass them through untouched, even
        // while the assist is active for Player 1.
        if (g_sending || !pl || static_cast<GJBaseGameLayer*>(pl) != this || button != static_cast<int>(PlayerButton::Jump) || !isPlayer1) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        double t = now();
        bool accepted = down ? g_input.press(t) : g_input.release(t);
        if (accepted) {
            g_userHeld = g_input.held();
            if (down) {
                readSettings();
                g_detector.press(t);
                g_wave.press(t);
                // right after a hand-back (a stumble in your spam), two quick clicks pick it straight back up
                int needed = g_cfg.quickStart || t - g_stoppedAt < .4 ? 2 : 3;
                PlayerObject* p = pl->m_player1;
                if (!g_active && p && helpsHere(pl) && g_detector.spamming(g_cfg.trigger, needed)) {
                    takeOver(p, m_gameState.m_currentProgress, t, needed, true);
                    return GJBaseGameLayer::handleButton(down, button, isPlayer1);
                }
            }
            else {
                g_detector.release(t);
                g_wave.release(t);
            }
        }
        if (g_active) return; // the assist owns the button while you spam
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto pl = PlayLayer::get();
        double t = now();
        refreshSettingsIfDue(t); // panel changes reach an active assist without another press
        unsigned tick = m_gameState.m_currentProgress;
        bool isPlay = pl && static_cast<GJBaseGameLayer*>(pl) == this;
        if (isPlay && tick != g_clockTick) {
            if (tick > g_clockTick && tick - g_clockTick <= 16) g_tickGap = tick - g_clockTick;
            g_clockTick = tick;
            g_clock.observe(tick, t); // keeps "cps" meaning clicks per real second (once per tick)
            if (auto* p = pl->m_player1) {
                g_steps.observe(++g_step, t);
                g_motion.see(p->getPositionX(), p->getPositionY());
                if (g_sinceSwitch < 1 << 16) ++g_sinceSwitch;
                // you are spamming already and a portal puts you into a mode it helps in: no need to wait for more clicks
                if (!g_active && g_detector.spamming(g_cfg.trigger, 3) && g_detector.alive(t, g_cfg.trigger) && helpsHere(pl)) {
                    takeOver(p, tick, t, 3, false);
                }
            }
        }
        if (g_active && isPlay && pl->m_player1) {
            if (tick != g_lastTick) { // once per tick (half-tick calls share one)
                g_lastTick = tick;
                Mode mode = modeOf(pl->m_player1);
                auto lang = g_cfg.language;
                if (!g_cfg.enabled) stop(this, aa::text(lang, aa::TextId::LogSwitchedOff));
                else if (!g_cfg.modeOn[mode]) stop(this, fmt::format(fmt::runtime(aa::text(lang, aa::TextId::LogModeOff)), aa::modeText(lang, static_cast<int>(mode))));
                else {
                    g_cps = cpsFor(mode);
                    g_input.setTargetCps(g_cps);
                    if (mode != g_lastMode) {
                        note(aa::TextId::LogModeSwitch, aa::modeText(lang, g_lastMode), aa::modeText(lang, static_cast<int>(mode)), g_cps);
                        g_lastMode = mode;
                    }
                    bool steer = mode == Wave && g_cfg.waveControl;
                    // A steered wave hands back when your finger rests in one state; by then the wave
                    // already flies the way that state asks for, so nothing jumps. Every other mode
                    // hands back when you stop spamming.
                    bool rest = steer && g_wave.idle(t, 1.0 / std::max(1.0, g_cps));
                    bool stopped = !steer && !g_detector.alive(t, g_cfg.trigger);
                    if (rest || stopped) stop(this, "");
                    else if (int action = stepAssist(this, pl->m_player1, tick, t, dt)) send(this, action > 0);
                }
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(AAPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* label = nullptr; // your live CPS, green while the assist has the button
        bool started = false;            // the level setup below has run for this level
        int labelMode = -1;              // cached label inputs: -1 unset, 0 watching, 1 active
        int labelDir = 0;
        int labelCps = 0;
        int labelOff = 0;                // 0 none, 1 assist off, 2 mode off
        bool labelLevel = false;
        aa::Lang labelLang = aa::Lang::English; // language the label font was built for
    };

    // The level setup: take this level's profile and add the CPS label. Some builds do not call
    // setupHasCompleted, or call it before the level is ready, so this also runs on the first frame
    // of the level. The flag keeps it to once per level.
    void levelSetup() {
        if (m_fields->started || !m_level || !m_uiLayer) return;
        m_fields->started = true;
        profileBegin(m_level, this);
        readSettings();
        aa::discord::enterLevel(std::string(std::string_view(m_level->m_levelName)));
        g_terrain.load(m_objects);
        g_terrainOwner = this;
        // the mod used to be called alternate.altflow: if that copy is still installed too, both would click at once
        if (auto old = Loader::get()->getLoadedMod("alternate.altflow"); old && old->isOrWillBeEnabled()) {
            note(aa::TextId::LogOldCopy);
            aa::toast(aa::TextId::NotifOldCopy, aa::ToastKind::Warning, 4.f);
        }
        auto lang = aa::currentLanguage();
        auto text = fmt::format(fmt::runtime(aa::text(lang, aa::TextId::HudCps)), 0, "");
        auto label = CCLabelBMFont::create(text.c_str(), aa::fontFor(lang, true));
        if (!label) { // a missing atlas must never crash the level: fall back to the game's font
            log::warn("Alt Flow: custom font failed to load, using bigFont.fnt for the CPS label");
            label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        }
        if (!label) return;
        m_fields->labelLang = lang;
        label->setScale(.4f);
        label->setAnchorPoint({0.f, 0.f});
        label->setPosition({6.f, 6.f});
        label->setID("cps-label"_spr);
        m_uiLayer->addChild(label, 1000);
        m_fields->label = label;
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        levelSetup();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        levelSetup();
        profilePollTick(dt, this);
        double t = now();
        refreshSettingsIfDue(t);
        if (m_player1) aa::discord::setGameplay(g_active, kModeKeys[modeOf(m_player1)], g_cfg.waveControl);
        auto label = m_fields->label;
        if (!label) return;
        label->setVisible(g_cfg.showCps);
        if (!m_player1) return;
        int shown = g_active ? 1 : 0;
        int dir = 0, off = 0, cps = 0;
        bool level = false;
        auto lang = g_cfg.language;
        if (m_fields->labelLang != lang) {
            m_fields->labelLang = lang;
            aa::setLabelFont(label, aa::fontFor(lang, true));
            m_fields->labelMode = -1; // rebuild the text with the new font and words
        }
        if (g_active) {
            Mode mode = modeOf(m_player1);
            dir = waveDir(m_player1);
            level = flyingLevel(mode, dir);
            cps = static_cast<int>(std::lround(g_cps));
        }
        else {
            double rate = g_detector.alive(t, 1.0) ? g_detector.rate() : 0.0;
            cps = static_cast<int>(std::lround(rate));
            off = !g_cfg.enabled ? 1 : !g_cfg.modeOn[modeOf(m_player1)] ? 2 : 0;
        }
        if (m_fields->labelMode != shown || m_fields->labelDir != dir || m_fields->labelLevel != level || m_fields->labelCps != cps || m_fields->labelOff != off) {
            if (shown) {
                auto pathId = dir > 0 ? aa::TextId::HudClimbing : dir < 0 ? aa::TextId::HudFalling : level ? aa::TextId::HudStraight : aa::TextId::HudAssist;
                label->setString(fmt::format(fmt::runtime(aa::text(lang, pathId)), cps).c_str());
            }
            else {
                auto suffixId = off == 1 ? aa::TextId::HudOffAssist : off == 2 ? aa::TextId::HudOffMode : aa::TextId::None;
                label->setString(fmt::format(fmt::runtime(aa::text(lang, aa::TextId::HudCps)), cps, aa::text(lang, suffixId)).c_str());
            }
            m_fields->labelMode = shown;
            m_fields->labelDir = dir;
            m_fields->labelLevel = level;
            m_fields->labelCps = cps;
            m_fields->labelOff = off;
        }
        if (g_active) {
            label->setColor({90, 255, 140});
            label->setOpacity(255);
        }
        else {
            label->setColor({255, 255, 255});
            label->setOpacity(150);
        }
    }

    void resetLevel() {
        profileFlush(this, false); // keep the last settings before the attempt starts again
        if (g_active) note(aa::TextId::LogRestart, g_clicks);
        clearAssistState();
        PlayLayer::resetLevel();
    }

    void levelComplete() {
        profileFlush(this, false); // the level is over: save its settings before the end screen
        if (g_active) note(aa::TextId::LogComplete, g_clicks);
        clearAssistState();
        PlayLayer::levelComplete();
    }

    void onQuit() {
        clearAssistState();
        forgetTerrain();
        profileEnd(this); // save this level, then put the default settings back
        PlayLayer::onQuit();
    }

    void pauseGame(bool unfocused) {
        g_pausing = true;
        PlayLayer::pauseGame(unfocused);
        g_pausing = false;
    }

    void onExit() {
        clearAssistState();
        // The game also calls this for a pause. The level is still open then and keeps its profile,
        // or the panel in the pause menu would have no level to save to.
        if (!g_pausing) {
            profileEnd(this); // a level that leaves the scene must not leave its settings behind
            forgetTerrain();
        }
        PlayLayer::onExit();
    }
};

// The Alt Flow logo as a small square button in the pause menu (the way in on phones). Tap it to open the
// panel, drag it anywhere you like; it stays where you leave it.
class AADragButton : public CCLayer {
public:
    static constexpr float kSize = 36.f; // how big the square is, in screen units

    static AADragButton* create() {
        auto b = new AADragButton();
        if (b->init()) {
            b->autorelease();
            return b;
        }
        delete b;
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        CCNode* face = nullptr;
        if (auto logo = CCSprite::create("logo.png"_spr)) {
            logo->setScale(kSize / std::max(1.f, logo->getContentSize().width)); // whatever the picture's own size
            if (auto texture = logo->getTexture()) texture->setAntiAliasTexParameters();
            face = logo;
        }
        else { // the picture isn't in the package: draw the mark instead
            auto d = CCDrawNode::create();
            float h = kSize / 2;
            CCPoint tile[4] = {{-h, -h}, {h, -h}, {h, h}, {-h, h}};
            d->drawPolygon(tile, 4, ccc4f(.075f, .063f, .11f, 1.f), 1.5f, ccc4f(.545f, .36f, .965f, 1.f));
            CCPoint tri[3] = {{-9.f, -8.f}, {-9.f, 8.f}, {0.f, 0.f}};
            d->drawPolygon(tri, 3, ccc4f(.725f, .643f, 1.f, 1.f), 0, ccc4f(.725f, .643f, 1.f, 1.f));
            d->drawSegment({3.f, 8.f}, {10.f, 0.f}, 1.4f, ccc4f(.725f, .643f, 1.f, 1.f));
            d->drawSegment({10.f, 0.f}, {3.f, -8.f}, 1.4f, ccc4f(.725f, .643f, 1.f, 1.f));
            face = d;
        }
        m_face = face;
        m_faceScale = face->getScale();
        this->addChild(face);

        // where you left it last time, as a share of the screen so a different screen size still shows it
        auto win = CCDirector::get()->getWinSize();
        float fx = static_cast<float>(Mod::get()->getSavedValue<double>("pause-btn-x", -1.0));
        float fy = static_cast<float>(Mod::get()->getSavedValue<double>("pause-btn-y", -1.0));
        float edge = kSize / 2 + 3.f;
        CCPoint start = fx >= 0.f && fy >= 0.f ? CCPoint(fx * win.width, fy * win.height) : CCPoint(edge + 4.f, win.height - edge - 4.f);
        this->setPosition(keepOnScreen(start));
        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -600, true); // ahead of the pause menu
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!this->isVisible() || !this->getParent() || aa::panelOpen()) return false; // behind the panel it just sits there
        auto local = this->convertToNodeSpace(touch->getLocation());
        float reach = kSize / 2 + 4.f;
        if (std::abs(local.x) > reach || std::abs(local.y) > reach) return false;
        m_down = true;
        m_dragging = false;
        m_touchStart = this->getParent()->convertToNodeSpace(touch->getLocation());
        m_posStart = this->getPosition();
        m_face->setScale(m_faceScale * 1.1f);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_down) return;
        CCPoint delta = this->getParent()->convertToNodeSpace(touch->getLocation()) - m_touchStart;
        if (!m_dragging && std::abs(delta.x) + std::abs(delta.y) > 8.f) m_dragging = true; // a tap that wobbles a little is still a tap
        if (m_dragging) this->setPosition(keepOnScreen(m_posStart + delta));
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (m_down) finish(!m_dragging);
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        if (m_down) finish(false);
    }

protected:
    CCNode* m_face = nullptr;
    float m_faceScale = 1.f;
    bool m_down = false, m_dragging = false;
    CCPoint m_touchStart, m_posStart;

    CCPoint keepOnScreen(CCPoint p) const {
        auto win = CCDirector::get()->getWinSize();
        float edge = kSize / 2 + 3.f;
        return CCPoint(std::clamp(p.x, edge, win.width - edge), std::clamp(p.y, edge, win.height - edge));
    }

    void finish(bool tap) {
        bool moved = m_dragging;
        m_down = false;
        m_dragging = false;
        m_face->setScale(m_faceScale);
        if (moved) { // remember where it was left
            auto win = CCDirector::get()->getWinSize();
            auto at = this->getPosition();
            Mod::get()->setSavedValue<double>("pause-btn-x", at.x / win.width);
            Mod::get()->setSavedValue<double>("pause-btn-y", at.y / win.height);
        }
        if (tap) aa::togglePanel();
    }
};

class $modify(AAPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        // The panel opens from here and it needs the level's profile. Take it now if the level has not
        // done it: this is the one path every phone uses, and it cannot be skipped.
        if (auto pl = PlayLayer::get(); pl && pl->m_level) profileBegin(pl->m_level, pl);
        if (auto button = AADragButton::create()) {
            button->setID("assist-button"_spr);
            this->addChild(button, 100);
        }
    }
};
