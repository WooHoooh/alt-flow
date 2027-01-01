// The Alt Flow control panel: six pages of plain rows, made with Afterflow UI (external/afterflow-ui).
// Opened from the pause menu, or with the panel key on PC.
//
// Every gameplay value lives in the mod's Geode settings, because main.cpp and the level profiles
// read them there. So the rows here have no save key of their own: they show the setting and write
// it back. Only the theme and the animations switch are saved values of the kit.

#include "shared.hpp"
#include "discord/presence.hpp"

#include <afterflow-ui/afterflow-ui.hpp>

#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace {

using T = aa::TextId;

enum PageIndex : size_t { LivePage, SpeedPage, ModesPage, SavedPage, StatsPage, SettingsPage };

constexpr float kGap = 5.f;           // the kit's space between two rows
constexpr float kRefresh = .1f;       // seconds between looks at the live numbers
constexpr ccColor3B kGood{52, 211, 153}; // green always means: the assist has the button

aa::Lang g_lang = aa::Lang::English;
bool g_ownChange = false; // a row is writing its setting, so the panel already shows it
bool g_stale = false;     // a setting changed somewhere else, so the panel has to be built again
int g_savedPage = 0;

Mod* mod() {
    return Mod::get();
}

// ---- words ----

// The kit writes everything in small letters. That suits English; German nouns and the like stay as they are.
std::string styled(std::string text) {
    if (g_lang == aa::Lang::English) {
        for (char& c : text) {
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text;
}

std::string say(T id) {
    return styled(aa::text(g_lang, id));
}

template <class... Args>
std::string sayWith(T id, Args&&... args) {
    return fmt::format(fmt::runtime(say(id)), std::forward<Args>(args)...);
}

// Take the picked language. The kit's own fonts have every letter of English and Spanish; the other
// languages use the bundled Inter fonts.
void useLanguage() {
    g_lang = aa::currentLanguage();
    if (g_lang == aa::Lang::English || g_lang == aa::Lang::Spanish) afui::fonts() = {};
    else afui::fonts() = {aa::fontFor(g_lang, false), aa::fontFor(g_lang, true)};
    afui::keyTexts() = {say(T::KeyWaiting), say(T::KeyNone)};
}

// ---- settings ----

bool flag(char const* key) {
    return mod()->getSettingValue<bool>(key);
}

int num(char const* key) {
    return static_cast<int>(mod()->getSettingValue<int64_t>(key));
}

std::string choice(char const* key) {
    return mod()->getSettingValue<std::string>(key);
}

template <class F>
void asOwnChange(F&& write) {
    g_ownChange = true;
    write();
    g_ownChange = false;
}

template <class Value>
void change(char const* key, Value const& value) {
    asOwnChange([&] { mod()->setSettingValue<Value>(key, value); });
}

std::string statusText() {
    return say(flag("enabled") ? T::On : T::Off);
}

// Show everything again as it is now.
void refresh(afui::Panel& panel) {
    g_stale = false;
    useLanguage();
    panel.setPanelScale(static_cast<float>(num("ui-panel-size")));
    panel.setStatus(statusText());
    panel.rebuild();
}

void ask(T title, std::string const& text, T action, std::function<void()> run) {
    afui::Dialog::open(say(title), text, say(T::Cancel), say(action), std::move(run), afui::ButtonStyle::Danger);
}

// ---- rows ----

void toggleRow(afui::Page& page, T name, char const* key, std::function<void()> then = {}) {
    page.toggle(say(name), "", flag(key), [key, then = std::move(then)](bool on) {
        change<bool>(key, on);
        if (then) then();
    });
}

// A slider for quick changes with a minus and a plus next to it for exact ones. The limits are those
// of the setting. `onRelease` runs once the value is final, not on every step of a drag.
void numberRow(afui::Page& page, T name, char const* key, int step, char const* unit = "", std::function<void(int)> onRelease = {}) {
    constexpr float side = 18.f, gap = 7.f, height = 18.f;
    float const width = page.width() * .64f;
    afui::Range range{0.f, 100.f, static_cast<float>(step), unit};
    if (auto setting = geode::cast::typeinfo_pointer_cast<IntSettingV3>(mod()->getSetting(key))) {
        range.min = static_cast<float>(setting->getMinValue().value_or(0));
        range.max = static_cast<float>(setting->getMaxValue().value_or(100));
    }
    auto* node = CCNode::create();
    node->setContentSize({width, height});
    node->setAnchorPoint({.5f, .5f});
    auto* slider = afui::Slider::create(
        width - 2.f * (side + gap), range, {"", static_cast<double>(num(key))},
        [key](float value) { change<int64_t>(key, std::lround(value)); },
        [onRelease = std::move(onRelease)](float value) {
            if (onRelease) onRelease(static_cast<int>(std::lround(value)));
        });
    slider->setPosition({width / 2.f, height / 2.f});
    node->addChild(slider);
    for (int dir : {-1, 1}) {
        auto* nudge = afui::button("", {side, height}, [slider, by = static_cast<float>(dir * step)] {
            slider->setValue(slider->value() + by);
        }, afui::ButtonStyle::Plain, dir < 0 ? "minus" : "plus");
        nudge->setPosition({dir < 0 ? side / 2.f : width - side / 2.f, height / 2.f});
        node->addChild(nudge);
    }
    page.row(say(name), node);
}

struct Option {
    std::string value; // what the setting holds
    std::string label; // what the player reads
};

void choiceRow(afui::Page& page, T name, char const* key, std::vector<Option> options, float width, std::function<void()> then = {}) {
    std::vector<std::string> labels;
    std::string shown;
    for (auto const& option : options) {
        labels.push_back(option.label);
        if (option.value == choice(key)) shown = option.label;
    }
    page.row(say(name), afui::Choice::create(width, std::move(labels), {"", shown},
        [key, options = std::move(options), then = std::move(then)](std::string const& picked) {
            for (auto const& option : options) {
                if (option.label == picked) change<std::string>(key, option.value);
            }
            if (then) then();
        }));
}

// The look of the kit's rows, for the cards that show live numbers.
CCDrawNode* cardArt(CCSize const& size) {
    auto* art = afui::draw::createNode();
    CCRect const area{0.f, 0.f, size.width, size.height};
    float const radius = 8.f * afui::style().corners;
    afui::draw::roundedRect(art, area, radius, afui::veil(.05f), afui::veil(.1f * afui::style().borders), .7f);
    afui::draw::gradientRect(art, area, radius, afui::accent(), afui::accentEnd(), .09f * afui::style().tint);
    return art;
}

// A label that changes while the page is open: it keeps its size and still fits its room.
struct LiveLabel {
    CCLabelBMFont* node = nullptr;
    float scale = 1.f;
    float room = 0.f;
    std::string shown;

    void add(CCNode* parent, float size, ccColor3B color, bool bold, CCPoint const& at, CCPoint const& anchor, float maxWidth) {
        node = afui::label("", size, color, bold);
        node->setAnchorPoint(anchor);
        node->setPosition(at);
        parent->addChild(node, 1);
        scale = node->getScale();
        room = maxWidth;
    }

    void set(std::string const& text, ccColor3B color) {
        node->setColor(color);
        if (text == shown) return;
        shown = text;
        node->setString(text.c_str());
        node->setScale(scale);
        afui::fitWidth(node, room);
    }
};

// A node that looks at the live numbers ten times a second, only while its page is open.
class LiveNode : public CCNode {
public:
    void update(float dt) override {
        m_wait -= dt;
        if (m_wait > 0.f) return;
        m_wait = kRefresh;
        look();
    }

protected:
    float m_wait = 0.f;

    virtual void look() = 0;

    void start(CCSize const& size) {
        CCNode::init();
        this->autorelease();
        this->setContentSize(size);
        this->scheduleUpdate();
    }
};

// ---- live ----

// Your CPS (or the assist's) in big, and in words what the assist is doing.
class StatusCard : public LiveNode {
public:
    static StatusCard* create(CCSize const& size) {
        auto* card = new StatusCard();
        card->build(size);
        return card;
    }

protected:
    static constexpr float kNumberWidth = 112.f;
    LiveLabel m_number, m_caption, m_state, m_detail;

    void build(CCSize const& size) {
        this->start(size);
        this->addChild(cardArt(size));
        float const cy = size.height / 2.f, left = kNumberWidth + 16.f, room = size.width - left - 12.f;
        auto* line = afui::draw::createNode();
        afui::draw::roundedRect(line, {kNumberWidth, 12.f, .7f, size.height - 24.f}, 0.f, afui::veil(.14f));
        this->addChild(line);
        m_number.add(this, 27.f, afui::textStrong(), true, {kNumberWidth / 2.f, cy + 8.f}, {.5f, .5f}, kNumberWidth - 16.f);
        m_caption.add(this, 8.f, afui::textFaint(), false, {kNumberWidth / 2.f, 13.f}, {.5f, .5f}, kNumberWidth - 12.f);
        m_state.add(this, 11.f, afui::textStrong(), true, {left, cy + 8.f}, {0.f, .5f}, room);
        m_detail.add(this, 8.5f, afui::textSoft(), false, {left, cy - 9.f}, {0.f, .5f}, room);
        this->look();
    }

    void look() override {
        auto const live = aa::liveView();
        std::string caption = say(live.active ? T::AssistCps : T::YourCps);
        // only when what it really sends is far from what you set, so a problem can't hide
        if (live.active && live.sent > 0.0 && std::abs(live.sent - live.cps) > std::max(2.0, live.cps * .2)) {
            caption = sayWith(T::AssistCpsSending, live.sent);
        }
        auto const mode = styled(aa::modeKeyText(g_lang, live.mode));
        std::string state, detail;
        if (!live.enabled) state = say(T::AssistOff);
        else if (live.active) {
            state = say(T::Spamming);
            detail = mode + ", " + (live.path ? styled(live.path) : say(live.straight ? T::FlyingStraight : T::SteadyRhythm));
        }
        else if (live.inLevel && !live.modeOn) {
            state = sayWith(T::ModeIsOff, mode);
            detail = say(T::TurnItOnInModes);
        }
        else {
            state = sayWith(T::SpamCps, num("trigger-cps"));
            detail = say(T::ToHandItOver);
        }
        m_number.set(fmt::format("{:.0f}", live.active ? live.cps : live.yourCps), live.active ? kGood : afui::textStrong());
        m_caption.set(caption, afui::textFaint());
        m_state.set(state, live.active ? kGood : live.enabled ? afui::textStrong() : afui::textFaint());
        m_detail.set(detail, afui::textSoft());
    }
};

// Every takeover and hand-back, the newest on top.
class ActivityCard : public LiveNode {
public:
    static ActivityCard* create(CCSize const& size) {
        auto* card = new ActivityCard();
        card->build(size);
        return card;
    }

protected:
    CCNode* m_lines = nullptr;
    afui::Pressable* m_clear = nullptr;
    unsigned m_seen = 0;

    void build(CCSize const& size) {
        this->start(size);
        this->addChild(cardArt(size));
        m_lines = CCNode::create();
        this->addChild(m_lines, 1);
        m_clear = afui::button(say(T::Clear), {48.f, 16.f}, [] { aa::clearLog(); });
        m_clear->setPosition({size.width - 31.f, size.height - 14.f});
        this->addChild(m_clear, 2);
        this->fill();
    }

    void look() override {
        if (m_seen != aa::eventCount()) this->fill();
    }

    void fill() {
        constexpr float pitch = 12.5f, top = 14.f;
        m_seen = aa::eventCount();
        m_lines->removeAllChildren();
        auto const& log = aa::eventLog();
        auto const size = this->getContentSize();
        m_clear->setVisible(!log.empty());
        m_clear->setEnabled(!log.empty());
        auto line = [&](std::string const& text, ccColor3B color, float y, float room) {
            auto* node = afui::label(text, 8.5f, color);
            node->setAnchorPoint({0.f, .5f});
            node->setPosition({10.f, y});
            afui::fitWidth(node, room);
            m_lines->addChild(node);
        };
        if (log.empty()) {
            line(say(T::NothingYet), afui::textStrong(), size.height / 2.f + 7.f, size.width - 20.f);
            line(say(T::SpamShipSection), afui::textFaint(), size.height / 2.f - 7.f, size.width - 20.f);
            return;
        }
        float y = size.height - top;
        for (auto it = log.rbegin(); it != log.rend() && y > 7.f; ++it, y -= pitch) {
            bool const newest = it == log.rbegin();
            // the first two lines share their height with the clear button
            bool const beside = y > size.height - 28.f;
            line(styled(*it), newest ? afui::textStrong() : afui::textSoft(), y, size.width - (beside ? 76.f : 20.f));
        }
    }
};

void livePage(afui::Panel& panel) {
    constexpr float status = 60.f, activity = 84.f;
    auto& page = panel.page(say(T::TabLive), "terminal");
    page.toggle("Alt Flow", "", flag("enabled"), [&panel](bool) {
        asOwnChange([] { aa::toggleAssist(); });
        panel.setStatus(statusText());
    });
    page.custom(StatusCard::create({page.width(), status}), status)
        .heading(say(T::Activity))
        .custom(ActivityCard::create({page.width(), activity}), activity);
}

// ---- speed ----

// The settings the recommended preset puts back. Their defaults are the recommended values.
constexpr char const* kPresetKeys[] = {
    "trigger-cps", "quick-start", "go-straight", "look-ahead", "rhythm", "hold-percent", "cps-ship", "cps-wave", "cps-ufo", "cps-swing",
    "target-cps", "mode-ship", "mode-wave", "mode-ufo", "mode-swing", "mode-cube", "mode-ball", "mode-robot", "mode-spider",
};

void speedPage(afui::Panel& panel) {
    auto& page = panel.page(say(T::TabSpeed), "gauge");
    page.heading(say(T::Behavior));
    numberRow(page, T::TriggerCps, "trigger-cps", 1);
    numberRow(page, T::Hold, "hold-percent", 5, "%");
    toggleRow(page, T::DodgeWalls, "look-ahead");
    page.columns(2);
    toggleRow(page, T::GoStraight, "go-straight");
    toggleRow(page, T::QuickStart, "quick-start");
    page.toggle(say(T::MatchMySpeed), "", choice("rhythm") == "match your speed", [](bool on) {
        change<std::string>("rhythm", on ? "match your speed" : "fixed");
    });
    choiceRow(page, T::DiagHandBack, "hand-back", {{"quick", say(T::HandBackQuick)}, {"original", say(T::HandBackOriginal)}}, 82.f);
    page.columns(1).heading(say(T::CpsByMode));
    numberRow(page, T::ModeShip, "cps-ship", 1);
    numberRow(page, T::ModeWave, "cps-wave", 1);
    numberRow(page, T::ModeUfo, "cps-ufo", 1);
    numberRow(page, T::ModeSwing, "cps-swing", 1);
    numberRow(page, T::OtherModes, "target-cps", 1);
    page.buttons({{say(T::Recommended), [&panel] {
        for (auto key : kPresetKeys) {
            if (auto setting = mod()->getSetting(key)) setting->reset();
        }
        refresh(panel);
        aa::toast(T::NotifRecommendedApplied, aa::ToastKind::Success, 1.2f);
    }, "sparkles", afui::ButtonStyle::Tinted}});
}

// ---- modes and the wave ----

void modesPage(afui::Panel& panel) {
    auto& page = panel.page(say(T::TabModes), "layout-grid");
    page.text(say(T::HintModes)).columns(2);
    // the four it is made for come first
    toggleRow(page, T::ModeShip, "mode-ship");
    toggleRow(page, T::ModeWave, "mode-wave");
    toggleRow(page, T::ModeUfo, "mode-ufo");
    toggleRow(page, T::ModeSwing, "mode-swing");
    toggleRow(page, T::ModeCube, "mode-cube");
    toggleRow(page, T::ModeBall, "mode-ball");
    toggleRow(page, T::ModeRobot, "mode-robot");
    toggleRow(page, T::ModeSpider, "mode-spider");
    page.columns(1).heading(say(T::ModeWave));
    auto const rebuild = [&panel] { panel.rebuild(); };
    toggleRow(page, T::ControllableWave, "wave-control", rebuild);
    if (flag("wave-control")) {
        page.text(say(T::HintWaveControl));
        return;
    }
    // the automatic path, and the angle only where it does something
    choiceRow(page, T::TutWavePathTitle, "wave-path",
        {{"straight", say(T::PathLevel)}, {"up", say(T::PathUp)}, {"down", say(T::PathDown)}}, 120.f, rebuild);
    if (choice("wave-path") != "straight") numberRow(page, T::AngleDegrees, "wave-angle", 5);
}

// ---- saved levels ----

void savedPage(afui::Panel& panel) {
    constexpr int perPage = 20;
    auto& page = panel.page(say(T::TabSaved), "bookmark");
    if (aa::levelProfileAvailable()) {
        page.heading(say(T::ThisLevel)).buttons({
            {say(T::Save), [&panel] {
                bool const saved = aa::saveLevelProfileNow();
                refresh(panel);
                if (saved) aa::toast(T::NotifLevelSaved, aa::ToastKind::Success, 1.2f);
                else aa::toast(T::NotifCouldNotSave, aa::ToastKind::Warning, 1.6f);
            }, "download"},
            {say(T::ResetLevel), [] {
                ask(T::ResetLevel, say(T::ResetLevelText), T::ResetLevel, [] {
                    bool const done = aa::resetLevelProfileToDefault();
                    g_stale = true;
                    if (done) aa::toast(T::NotifLevelReset, aa::ToastKind::Success, 1.2f);
                    else aa::toast(T::NotifCouldNotReset, aa::ToastKind::Warning, 1.6f);
                });
            }, "trash-2", afui::ButtonStyle::Danger},
        });
    }
    auto const levels = aa::savedLevelProfiles();
    int const count = static_cast<int>(levels.size());
    int const pages = std::max(1, (count + perPage - 1) / perPage);
    g_savedPage = std::clamp(g_savedPage, 0, pages - 1);
    page.heading(sayWith(T::SavedLevels, count));
    if (levels.empty()) {
        page.text(say(T::NoSavedLevels)).text(say(T::ChangeSettingToSave));
        return;
    }
    for (int i = g_savedPage * perPage; i < std::min(count, (g_savedPage + 1) * perPage); ++i) {
        auto const& level = levels[static_cast<size_t>(i)];
        auto const name = level.name.empty() ? level.key : level.name;
        auto* control = CCNode::create();
        control->setContentSize({84.f, 17.f});
        control->setAnchorPoint({.5f, .5f});
        auto* cps = afui::label(sayWith(T::SavedCps, level.trigger), 8.f, afui::textFaint());
        cps->setAnchorPoint({1.f, .5f});
        cps->setPosition({52.f, 8.5f});
        afui::fitWidth(cps, 52.f);
        control->addChild(cps);
        auto* remove = afui::button("", {24.f, 17.f}, [name, key = level.key] {
            ask(T::Delete, name, T::Delete, [key] {
                bool const done = aa::deleteSavedLevelProfile(key);
                g_stale = true;
                if (done) aa::toast(T::NotifSavedDeleted, aa::ToastKind::Success, 1.2f);
                else aa::toast(T::NotifCouldNotDelete, aa::ToastKind::Warning, 1.6f);
            });
        }, afui::ButtonStyle::Danger, "trash-2");
        remove->setPosition({72.f, 8.5f});
        control->addChild(remove);
        page.row(name, control);
    }
    if (pages > 1) {
        auto turn = [&panel, pages](int by) {
            return [&panel, pages, by] {
                g_savedPage = std::clamp(g_savedPage + by, 0, pages - 1);
                panel.rebuild();
            };
        };
        page.buttons({{"<", turn(-1)}, {fmt::format("{} / {}", g_savedPage + 1, pages), {}}, {">", turn(1)}});
    }
    page.buttons({{say(T::ClearAll), [] {
        ask(T::ClearAll, say(T::ClearAllText), T::ClearAll, [] {
            aa::clearSavedLevelProfiles();
            g_savedPage = 0;
            g_stale = true;
            aa::toast(T::NotifAllCleared, aa::ToastKind::Success, 1.2f);
        });
    }, "trash-2", afui::ButtonStyle::Danger}});
}

// ---- stats ----

// One reading. Without enough data it shows a dash and what is missing, never a wrong zero.
struct Reading {
    T name;
    bool ready;
    std::string value;
    std::string caption;
    float fill = -1.f;    // 0..1 of the bar, below zero for no bar
    float from = 0.f;     // where the bar starts: .5 for readings with a middle
};

std::vector<Reading> readings(aa::CalibrationView const& c) {
    auto share = [](double value) { return static_cast<float>(std::clamp(value, 0.0, 1.0)); };
    auto const needTaps = say(T::DiagNeedTaps), inactive = say(T::DiagInactive);
    return {
        {T::DiagTapInterval, c.timingReady, fmt::format("{:.1f} ms", c.meanIntervalMs),
            c.timingReady ? sayWith(T::DiagTapCount, c.taps) : needTaps},
        {T::DiagConsistency, c.timingReady, fmt::format("{:.0f}%", c.stability * 100.0),
            c.timingReady ? sayWith(T::DiagJitterValue, c.jitterMs) : needTaps, share(c.stability)},
        {T::DiagHoldTime, c.holdReady, fmt::format("{:.0f} ms", c.meanHoldMs),
            c.holdReady ? say(T::DiagHoldHint) : needTaps, share(c.meanHoldMs / 250.0)},
        {T::DiagShipDrift, c.driftReady, fmt::format("{:+.1f} px", c.shipDrift),
            c.driftReady ? say(T::DiagDriftHint) : inactive, share(.5 + c.shipDrift / 80.0), .5f},
        {T::DiagOutputRate, c.syncReady, fmt::format("{:.1f}", c.sentCps),
            c.syncReady ? sayWith(T::DiagTargetCps, c.targetCps) : inactive, share(c.targetCps > 0.0 ? c.sentCps / c.targetCps : 0.0)},
        {T::DiagWaveSteer, c.waveReady, fmt::format("{:.0f}%  {:+.2f}", c.waveHold * 100.0, c.waveSlope),
            c.waveReady ? say(T::DiagWaveHint) : inactive, share(c.waveHold), .5f},
        {T::DiagHandBack, c.handBackReady, fmt::format("{:.0f} ms", c.handBackMs),
            c.handBackReady ? say(T::DiagHandBackHint) : inactive, share(c.handBackMs / 250.0)},
    };
}

class StatsGrid : public LiveNode {
public:
    static constexpr float kCard = 45.f;
    static constexpr float kHeight = 4.f * kCard + 3.f * kGap;

    static StatsGrid* create(float width) {
        auto* grid = new StatsGrid();
        grid->build(width);
        return grid;
    }

protected:
    struct Cell {
        LiveLabel value, caption;
        CCDrawNode* bar = nullptr;
    };
    std::vector<Cell> m_cells;
    aa::CalibrationView m_seen;
    float m_cellWidth = 0.f;

    void build(float width) {
        this->start({width, kHeight});
        m_cellWidth = (width - kGap) / 2.f;
        m_seen = aa::liveView().calib;
        auto const list = readings(m_seen);
        m_cells.resize(list.size());
        for (size_t i = 0; i <= list.size(); ++i) {
            auto* card = CCNode::create();
            card->setPosition({static_cast<float>(i % 2) * (m_cellWidth + kGap), kHeight - kCard - static_cast<float>(i / 2) * (kCard + kGap)});
            card->addChild(cardArt({m_cellWidth, kCard}));
            this->addChild(card);
            if (i == list.size()) { // the last card explains the dashes
                this->explain(card);
                break;
            }
            auto* name = afui::label(say(list[i].name), 8.5f, afui::textSoft());
            name->setAnchorPoint({0.f, .5f});
            name->setPosition({10.f, kCard - 13.f});
            afui::fitWidth(name, m_cellWidth - 88.f);
            card->addChild(name, 1);
            auto& cell = m_cells[i];
            cell.value.add(card, 10.f, afui::textStrong(), true, {m_cellWidth - 10.f, kCard - 13.f}, {1.f, .5f}, 66.f);
            cell.caption.add(card, 7.5f, afui::textFaint(), false, {10.f, kCard - 27.f}, {0.f, .5f}, m_cellWidth - 20.f);
            cell.bar = afui::draw::createNode();
            card->addChild(cell.bar, 1);
        }
        this->show(list);
    }

    void explain(CCNode* card) {
        float y = kCard - 13.f;
        for (auto const& line : afui::detail::wrap(say(T::DiagTipPlay) + " " + say(T::DiagTipDashes), 7.5f, m_cellWidth - 20.f)) {
            auto* node = afui::label(line, 7.5f, afui::textFaint());
            node->setAnchorPoint({0.f, .5f});
            node->setPosition({10.f, y});
            card->addChild(node, 1);
            y -= 10.f;
        }
    }

    void look() override {
        auto const calib = aa::liveView().calib;
        if (calib == m_seen) return;
        m_seen = calib;
        this->show(readings(calib));
    }

    void show(std::vector<Reading> const& list) {
        for (size_t i = 0; i < list.size(); ++i) {
            auto const& reading = list[i];
            auto& cell = m_cells[i];
            cell.value.set(reading.ready ? reading.value : "-", reading.ready ? afui::textStrong() : afui::textFaint());
            cell.caption.set(reading.caption, afui::textFaint());
            cell.bar->clear();
            if (reading.fill < 0.f) continue;
            float const room = m_cellWidth - 20.f;
            afui::draw::roundedRect(cell.bar, {10.f, 7.f, room, 3.f}, 1.5f, afui::veil(.12f));
            if (!reading.ready) continue;
            float const from = std::min(reading.fill, reading.from), to = std::max(reading.fill, reading.from);
            afui::draw::gradientRect(cell.bar, {10.f + room * from, 7.f, std::max(room * (to - from), 3.f), 3.f}, 1.5f, afui::accent(), afui::accentEnd());
        }
    }
};

void statsPage(afui::Panel& panel) {
    auto& page = panel.page(say(T::TabStats), "chart-column");
    page.custom(StatsGrid::create(page.width()), StatsGrid::kHeight);
}

// ---- the tour ----

struct TourStep {
    PageIndex page;
    T title;
    T text;
    T mobileText = T::None; // None: the same as text
};

constexpr TourStep kTour[] = {
    {LivePage, T::TutQuickTourTitle, T::TutQuickTourText},
    {LivePage, T::TutLiveTitle, T::TutLiveText},
    {SpeedPage, T::TutTriggerTitle, T::TutTriggerText},
    {SpeedPage, T::TutCpsModeTitle, T::TutCpsModeText},
    {ModesPage, T::TutModesTitle, T::TutModesText},
    {ModesPage, T::TutWavePathTitle, T::TutWavePathText},
    {LivePage, T::TutDoneTitle, T::TutDoneText, T::TutDoneMobile},
};

void showTour(size_t index) {
    auto* panel = afui::Panel::current();
    if (!panel || index >= std::size(kTour)) return;
    auto const& step = kTour[index];
    bool const last = index + 1 == std::size(kTour);
    auto text = step.text;
#ifdef GEODE_IS_MOBILE
    if (step.mobileText != T::None) text = step.mobileText;
#endif
    // the line breaks in these texts were made for a smaller card
    auto words = say(text);
    std::replace(words.begin(), words.end(), '\n', ' ');
    panel->showPage(step.page);
    afui::Dialog::open(say(step.title), words, say(last ? T::TutDone : T::TutSkip), last ? "" : say(T::TutNext),
        [index] { showTour(index + 1); });
}

void startTour() {
    mod()->setSavedValue<bool>("tutorial-done", true);
    change<bool>("replay-tutorial", false);
    showTour(0);
}

// ---- settings ----

#ifdef GEODE_IS_DESKTOP
void keyRow(afui::Page& page, T name, char const* key) {
    auto const keys = mod()->getSettingValue<std::vector<Keybind>>(key);
    auto const shown = keys.empty() ? Keybind{} : keys.front();
    page.row(say(name), afui::KeyField::create(130.f, {"", shown}, [key](Keybind const& picked) {
        auto setting = geode::cast::typeinfo_pointer_cast<KeybindSettingV3>(mod()->getSetting(key));
        if (!setting) return;
        asOwnChange([&] { setting->setValue(picked.key == KEY_None ? std::vector<Keybind>{} : std::vector<Keybind>{picked}); });
    }));
}
#endif

void resetEverything() {
    for (auto const& key : mod()->getSettingKeys()) {
        if (auto setting = mod()->getSetting(key)) setting->reset();
    }
    mod()->setSavedValue<bool>(afui::ANIMATIONS_KEY, true);
    afui::setTheme(afui::presets().front());
    g_stale = true;
}

void optionsPage(afui::Panel& panel) {
    auto& page = panel.page(say(T::TabSettings), "settings");
    page.heading(say(T::Theme));
    afui::themePicker(panel, page);

    page.heading(say(T::PanelTitle));
    numberRow(page, T::PanelSize, "ui-panel-size", 5, "%", [&panel](int percent) { panel.setPanelScale(static_cast<float>(percent)); });
    std::vector<Option> languages;
    for (auto const& option : aa::kLangOptions) languages.push_back({option.name, styled(option.name)});
    choiceRow(page, T::Language, "language", std::move(languages), 150.f, [&panel] { refresh(panel); });
    page.columns(2).toggle(say(T::Animations), afui::ANIMATIONS_KEY, true);
    toggleRow(page, T::CpsOnScreen, "show-cps");
    page.columns(1);
    toggleRow(page, T::CheckUpdates, "check-updates");

#ifdef GEODE_IS_DESKTOP
    page.heading(say(T::Keys));
    keyRow(page, T::KeyPanel, "panel-key");
    keyRow(page, T::KeyToggle, "toggle-key");
#endif

    page.heading("Alt Flow").buttons({
        {say(T::TutQuickTourTitle), [] { startTour(); }, "sparkles"},
        {say(T::AllSettings), [] { openSettingsPopup(mod()); }, "settings"},
    });
    page.buttons({{say(T::ResetAll), [] {
        ask(T::ResetAll, say(T::ResetAllText), T::ResetAll, resetEverything);
    }, "trash-2", afui::ButtonStyle::Danger}});
}

// ---- opening ----

// Lives as long as the panel is open. It picks up changes from outside (the toggle key, Geode's own
// settings window, a level profile) and keeps that profile in step with what the panel shows.
class Keeper : public CCNode {
public:
    static Keeper* create() {
        auto* node = new Keeper();
        node->init();
        node->autorelease();
        node->scheduleUpdate();
        return node;
    }

    void update(float dt) override {
        if (g_stale) {
            if (auto* panel = afui::Panel::current()) refresh(*panel);
        }
        m_untilSave -= dt;
        if (m_untilSave > 0.f) return;
        m_untilSave = aa::kProfileSaveInterval;
        keepProfile();
    }

    static void keepProfile() {
        if (aa::levelProfileAvailable()) aa::flushLevelProfile();
        else aa::refreshDefaultProfile(); // an edit made in a level must never become the default
    }

private:
    float m_untilSave = aa::kProfileSaveInterval;
};

// A question on top belongs to the panel, so it goes when the panel goes.
void closeDialogs() {
    std::vector<Ref<FLAlertLayer>> open;
    if (auto* scene = CCDirector::get()->getRunningScene()) {
        for (auto* child : CCArrayExt<CCNode*>(scene->getChildren())) {
            if (auto* dialog = typeinfo_cast<afui::Dialog*>(child)) open.push_back(dialog);
        }
    }
    for (auto const& dialog : open) dialog->keyBackClicked();
}

void openPanel() {
    g_stale = false;
    useLanguage();
    mod()->setSavedValue<double>(afui::SCALE_KEY, num("ui-panel-size"));
    afui::PanelOptions options;
    options.title = "Alt Flow";
    options.logo = "logo.png"_spr;
    options.status = statusText();
    options.onClose = [] {
        aa::discord::setPanelOpen(false);
        Keeper::keepProfile();
    };
    auto* panel = afui::Panel::open(std::move(options), [](afui::Panel& built) {
        livePage(built); // the order of PageIndex
        speedPage(built);
        modesPage(built);
        savedPage(built);
        statsPage(built);
        optionsPage(built);
    });
    if (!panel) return;
    aa::discord::setPanelOpen(true);
    panel->addChild(Keeper::create());
    if (!mod()->getSavedValue<bool>("tutorial-done", false) || flag("replay-tutorial")) startTour();
}

} // namespace

$on_mod(Loaded) {
    // violet is the color of the Alt Flow logo, so it is the theme the panel starts with
    auto& themes = afui::presets();
    auto violet = std::find_if(themes.begin(), themes.end(), [](afui::Theme const& theme) { return theme.name == "violet"; });
    if (violet != themes.end()) std::rotate(themes.begin(), violet, violet + 1);

    // up to v2.15.0 the panel had four looks of its own. Christmas still exists, the rest is violet now
    if (!mod()->hasSavedValue(afui::THEME_KEY) && mod()->getSavedValue<std::string>("theme", "") == "christmas") {
        mod()->setSavedValue<std::string>(afui::THEME_KEY, "christmas");
    }

    listenForAllSettingChanges([](std::string_view, std::shared_ptr<SettingV3>) {
        if (!g_ownChange) g_stale = true;
    });
}

void aa::togglePanel() {
    if (auto* panel = afui::Panel::current()) {
        closeDialogs();
        return panel->close();
    }
    if (auto pl = PlayLayer::get(); pl && !pl->m_isPaused) pl->pauseGame(false); // don't fly blind behind the panel
    openPanel();
}

bool aa::panelOpen() {
    return afui::Panel::current() != nullptr;
}

bool aa::toastInPanel(TextId id, ToastKind kind, float seconds) {
    if (!panelOpen()) return false;
    afui::toast(say(id), kind == ToastKind::Warning ? "x" : "sparkles", seconds);
    return true;
}
