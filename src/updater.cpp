// Alt Flow updater. When the game reaches the main menu it looks for a newer release on GitHub. If there is one it
// offers it ("Alt Flow out of date": Dismiss / Update), and Update shows a progress screen while the new .geode is
// downloaded over this mod's own file, then restarts the game.
//
// This file stands alone: nothing else in the mod uses it, so deleting it leaves everything else unchanged.

#include "update_logic.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>

#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace {

constexpr char const* kLatestRelease = "https://api.github.com/repos/WooHoooh/alt-flow/releases/latest";
constexpr char const* kAssetName = "lumin.altflow.geode";

// the version this copy of the mod is, as text; empty if it can't be read (then it never nags)
std::string installedVersion() {
    auto from = [](auto const& mod) -> std::string {
        if constexpr (requires { mod.getVersion().toVString(); }) return mod.getVersion().toVString();
        else if constexpr (requires { mod.getVersion().toString(); }) return mod.getVersion().toString();
        else return "";
    };
    return from(*Mod::get());
}

// restart the game, whichever way this Geode asks for it
bool restartGame() {
    auto attempt = [](auto... args) {
        if constexpr (requires { utils::game::restart(args...); }) {
            utils::game::restart(args...);
            return true;
        }
        else {
            return false;
        }
    };
    return attempt() || attempt(true) || attempt(true, false);
}

float lineHeight(char const* font) {
    static float cache = 0.f;
    if (cache <= 0.f) {
        cache = CCLabelBMFont::create("Ag", font)->getContentSize().height;
        if (cache <= 1.f) cache = 40.f;
    }
    return cache;
}

// The progress screen: the game dimmed, a dark band across the middle, a title, the numbers and a bar.
class AAUpdateLayer : public CCLayer {
public:
    static AAUpdateLayer* create() {
        auto l = new AAUpdateLayer();
        if (l->init()) {
            l->autorelease();
            return l;
        }
        delete l;
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        m_win = CCDirector::get()->getWinSize();
        auto d = CCDrawNode::create();
        d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        rect(d, 0, 0, m_win.width, m_win.height, ccc4f(0, 0, 0, .6f));
        rect(d, 0, m_win.height * .255f, m_win.width, m_win.height * .49f, ccc4f(.094f, .129f, .176f, 1.f));
        this->addChild(d);

        m_title = text("Updating Alt Flow", 22.f, ccc3(255, 255, 255), m_win.height * .66f);
        m_status = text("Starting...", 13.f, ccc3(255, 255, 255), m_win.height * .565f);
        m_hint = text("Do not close the game", 12.f, ccc3(185, 128, 255), m_win.height * .335f);
        m_barX = m_win.width * .09f;
        m_barW = m_win.width * .82f;
        m_barY = m_win.height * .44f;
        m_bar = CCDrawNode::create();
        this->addChild(m_bar);
        drawBar(0.f);
        this->setTouchEnabled(true);
        this->scheduleUpdate();
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -1000, true); // nothing behind it can be tapped
    }

    bool ccTouchBegan(CCTouch*, CCEvent*) override {
        if (m_failed) this->removeFromParent(); // after an error a tap closes it
        return true;
    }

    void show() {
        if (auto scene = CCDirector::get()->getRunningScene()) scene->addChild(this, 99999);
    }

    // the download made progress
    void progress(double done, double total) {
        double now = m_clock;
        if (now - m_speedAt >= 0.25) {
            double instant = (done - m_speedBytes) / std::max(0.001, now - m_speedAt);
            m_speed = m_speed <= 0.0 ? instant : m_speed * 0.6 + instant * 0.4;
            m_speedAt = now;
            m_speedBytes = done;
        }
        m_status->setString(aa::update::progressText(done, total, m_speed).c_str());
        fit(m_status);
        drawBar(total > 0 ? static_cast<float>(std::min(1.0, done / total)) : 0.f);
    }

    // everything is in place: count down, then restart
    void finished() {
        m_done = true;
        m_countdown = 3.f;
        drawBar(1.f);
        m_hint->setString("The game will reopen");
        showCountdown();
    }

    void failed(std::string const& why) {
        m_failed = true;
        m_title->setString("Update failed");
        m_status->setString(why.c_str());
        fit(m_status);
        m_hint->setString("Tap to close");
    }

    void update(float dt) override {
        m_clock += dt;
        if (!m_done) return;
        m_countdown -= dt;
        if (m_countdown <= 0.f) {
            m_done = false;
            if (!restartGame()) {
                m_status->setString("Restart the game to finish the update");
                m_hint->setString("");
                m_failed = true;
            }
            return;
        }
        showCountdown();
    }

protected:
    CCSize m_win;
    CCLabelBMFont* m_title = nullptr;
    CCLabelBMFont* m_status = nullptr;
    CCLabelBMFont* m_hint = nullptr;
    CCDrawNode* m_bar = nullptr;
    float m_barX = 0.f, m_barW = 0.f, m_barY = 0.f;
    float m_clock = 0.f, m_countdown = 0.f;
    double m_speed = 0.0, m_speedAt = 0.0, m_speedBytes = 0.0;
    bool m_done = false, m_failed = false;

    static void rect(CCDrawNode* d, float x, float y, float w, float h, ccColor4F color) {
        CCPoint pts[4] = {CCPoint(x, y), CCPoint(x + w, y), CCPoint(x + w, y + h), CCPoint(x, y + h)};
        d->drawPolygon(pts, 4, color, 0, color);
    }

    CCLabelBMFont* text(char const* s, float size, ccColor3B color, float y) {
        auto l = CCLabelBMFont::create(s, "bigFont.fnt");
        l->setScale(size / lineHeight("bigFont.fnt"));
        l->setColor(color);
        l->setPosition(CCPoint(m_win.width / 2, y));
        this->addChild(l, 2);
        return l;
    }

    // never wider than the screen
    void fit(CCLabelBMFont* l) {
        float want = (l == m_title ? 22.f : 13.f) / lineHeight("bigFont.fnt");
        limitNodeWidth(l, m_win.width * .9f, want, .02f);
    }

    void drawBar(float fraction) {
        m_bar->clear();
        rect(m_bar, m_barX, m_barY, m_barW, 17.f, ccc4f(1.f, 1.f, 1.f, .96f));
        rect(m_bar, m_barX, m_barY, m_barW * std::clamp(fraction, 0.f, 1.f), 17.f, ccc4f(.533f, .847f, .722f, 1.f));
    }

    void showCountdown() {
        int seconds = std::max(1, static_cast<int>(std::ceil(m_countdown)));
        m_status->setString(aa::update::restartText(seconds).c_str());
        fit(m_status);
    }
};

// offers the update and runs the download
class AAUpdater : public FLAlertLayerProtocol {
public:
    static AAUpdater& get() {
        static AAUpdater instance;
        return instance;
    }

    // look for a newer release; shows the offer only if there is one
    void check() {
        m_checking.bind([this](web::WebTask::Event* e) {
            auto* res = e->getValue();
            if (!res || res->code() < 200 || res->code() >= 300) return; // no answer, or no release: stay quiet
            auto body = res->string();
            if (!body) return;
            std::string tag = aa::update::field(body.unwrap(), "tag_name");
            std::string url = aa::update::assetUrl(body.unwrap(), kAssetName);
            std::string mine = installedVersion();
            if (url.empty() || !aa::update::newer(tag, mine)) return;
            m_url = url;
            auto text = fmt::format("v{} installed, latest is {}", aa::update::plain(mine), aa::update::plain(tag));
            FLAlertLayer::create(this, "Alt Flow Out of Date", text, "Dismiss", "Update")->show();
        });
        auto req = web::WebRequest();
        req.header("User-Agent", "AltFlow-Updater");
        req.header("Accept", "application/vnd.github+json");
        m_checking.setFilter(req.get(kLatestRelease));
    }

    void FLAlert_Clicked(FLAlertLayer*, bool update) override {
        if (update) start();
    }

private:
    EventListener<web::WebTask> m_checking;
    EventListener<web::WebTask> m_download;
    std::string m_url;
    AAUpdateLayer* m_screen = nullptr;

    void start() {
        m_screen = AAUpdateLayer::create();
        if (!m_screen) return;
        m_screen->retain();
        m_screen->show();
        m_download.bind([this](web::WebTask::Event* e) {
            if (auto* res = e->getValue()) {
                if (res->code() < 200 || res->code() >= 300) return end("The download failed (code " + std::to_string(res->code()) + ")");
                auto const& bytes = res->data();
                // a .geode file is a zip: refuse anything else rather than break the mod
                if (bytes.size() < 1000 || bytes[0] != 'P' || bytes[1] != 'K') return end("The download was not a mod file");
                auto written = utils::file::writeBinary(Mod::get()->getPackagePath(), bytes);
                if (!written) return end("Could not save the update");
                m_screen->finished();
                m_screen->release();
                m_screen = nullptr;
            }
            else if (auto* progress = e->getProgress()) {
                m_screen->progress(static_cast<double>(progress->downloaded()), static_cast<double>(progress->downloadTotal()));
            }
            else if (e->isCancelled()) {
                end("The download was cancelled");
            }
        });
        auto req = web::WebRequest();
        req.header("User-Agent", "AltFlow-Updater");
        m_download.setFilter(req.get(m_url));
    }

    void end(std::string const& why) {
        if (!m_screen) return;
        m_screen->failed(why);
        m_screen->release();
        m_screen = nullptr;
    }
};

} // namespace

class $modify(AAUpdateMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool asked = false; // once per launch
        if (!asked) {
            asked = true;
            if (Mod::get()->getSettingValue<bool>("check-updates")) AAUpdater::get().check();
        }
        return true;
    }
};
