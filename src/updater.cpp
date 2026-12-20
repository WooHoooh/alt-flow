// Alt Flow updater. When the game reaches the main menu it looks for a newer release on GitHub. If there is one it
// offers it ("Alt Flow out of date": Dismiss / Update), and Update shows a progress screen while the new .geode is
// downloaded over this mod's own file, then restarts the game.
//
// This file stands alone: nothing else in the mod uses it, so deleting it leaves everything else unchanged.

#include "update_logic.hpp"
#include "shared.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <functional>
#include <string>
#include <system_error>
#include <utility>

using namespace geode::prelude;

namespace {

constexpr char const* kLatestRelease = "https://api.github.com/repos/WooHoooh/alt-flow/releases/latest";
// No API rate limit: used when kLatestRelease fails or is rate-limited (60 calls an hour per address).
constexpr char const* kReleasesFeed = "https://github.com/WooHoooh/alt-flow/releases.atom";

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
    static std::string cachedFont;
    static float cache = 0.f;
    if (cache <= 0.f || cachedFont != font) {
        cachedFont = font;
        cache = CCLabelBMFont::create("Ag", font)->getContentSize().height;
        if (cache <= 1.f) cache = 40.f;
    }
    return cache;
}

std::string errorWord(aa::TextId id) {
    return aa::text(aa::currentLanguage(), id);
}

constexpr int kCheckTimeoutSeconds = 20;
constexpr int kDownloadTimeoutSeconds = 120;

// Geode 5 takes std::chrono::seconds; Geode 6 takes asp::Duration.
template <class Request>
void setRequestTimeout(Request& req, int seconds) {
    if constexpr (requires { req.timeout(std::chrono::seconds(seconds)); }) {
        req.timeout(std::chrono::seconds(seconds));
    }
    else if constexpr (requires { req.timeout(asp::Duration::fromSecs(seconds)); }) {
        req.timeout(asp::Duration::fromSecs(seconds));
    }
}

// Geode 5 paths are std::filesystem::path; Geode 6 paths are asp::fs::Path.
std::filesystem::path toStdPath(auto const& path) {
#ifdef _WIN32
    if constexpr (requires { path.wstring(); }) return std::filesystem::path(path.wstring());
    auto text = path.string();
    std::u8string utf8(reinterpret_cast<char8_t const*>(text.data()), text.size());
    return std::filesystem::path(utf8);
#else
    return std::filesystem::path(path.string());
#endif
}

void removeQuietly(std::filesystem::path const& path) {
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

// Write and check a temporary copy next to the package, then put it in place. The old package
// is kept as .backup until the new one is in place, and put back if the second rename fails.
bool installPackage(ByteVector const& bytes, std::string& why) {
    auto package = Mod::get()->getPackagePath();
    if (package.empty()) {
        why = errorWord(aa::TextId::UpdErrFindMod);
        return false;
    }
    auto temp = package;
    temp += ".update";
    auto backup = package;
    backup += ".backup";
    auto packagePath = toStdPath(package);
    auto tempPath = toStdPath(temp);
    auto backupPath = toStdPath(backup);

    removeQuietly(tempPath);
    auto written = utils::file::writeBinary(temp, bytes);
    if (!written) {
        removeQuietly(tempPath);
        why = errorWord(aa::TextId::UpdErrSave);
        return false;
    }
    auto saved = utils::file::readBinary(temp);
    if (!saved) {
        removeQuietly(tempPath);
        why = errorWord(aa::TextId::UpdErrSavedCheck);
        return false;
    }
    auto const& savedBytes = saved.unwrap();
    if (savedBytes.size() != bytes.size() || !std::equal(bytes.begin(), bytes.end(), savedBytes.begin())) {
        removeQuietly(tempPath);
        why = errorWord(aa::TextId::UpdErrSavedCheck);
        return false;
    }

    std::error_code ec;
    std::filesystem::rename(tempPath, packagePath, ec);
    if (!ec) return true;

    removeQuietly(backupPath);
    std::filesystem::rename(packagePath, backupPath, ec);
    if (ec) {
        removeQuietly(tempPath);
        why = errorWord(aa::TextId::UpdErrReplace);
        return false;
    }
    std::filesystem::rename(tempPath, packagePath, ec);
    if (ec) {
        std::error_code restoreError;
        std::filesystem::rename(backupPath, packagePath, restoreError);
        removeQuietly(tempPath);
        why = errorWord(restoreError ? aa::TextId::UpdErrRestore : aa::TextId::UpdErrReplace);
        return false;
    }
    removeQuietly(backupPath);
    return true;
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
        m_lang = aa::currentLanguage();
        m_win = CCDirector::get()->getWinSize();
        auto d = CCDrawNode::create();
        d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        rect(d, 0, 0, m_win.width, m_win.height, ccc4f(0, 0, 0, .6f));
        rect(d, 0, m_win.height * .255f, m_win.width, m_win.height * .49f, ccc4f(.094f, .129f, .176f, 1.f));
        this->addChild(d);

        m_title = text(t(aa::TextId::UpdTitle), 22.f, ccc3(255, 255, 255), m_win.height * .66f);
        m_status = text(t(aa::TextId::UpdStarting), 13.f, ccc3(255, 255, 255), m_win.height * .565f);
        m_hint = text(t(aa::TextId::UpdTapCancel), 12.f, ccc3(185, 128, 255), m_win.height * .335f);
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
        if (m_failed) {
            this->removeFromParent(); // after an error or cancel a tap closes it
            return true;
        }
        if (!m_done && m_onCancel) { // a tap during the download cancels it
            auto cancel = std::move(m_onCancel);
            m_onCancel = nullptr;
            cancel();
        }
        return true;
    }

    void show() {
        if (auto scene = CCDirector::get()->getRunningScene()) scene->addChild(this, 99999);
    }

    void setOnCancel(std::function<void()> onCancel) {
        m_onCancel = std::move(onCancel);
    }

    void cancelled() {
        m_onCancel = nullptr;
        m_done = false;
        m_failed = true;
        m_title->setString(t(aa::TextId::UpdCancelledTitle));
        m_status->setString(t(aa::TextId::UpdCancelledStatus));
        fit(m_status);
        m_hint->setString(t(aa::TextId::UpdTapClose));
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
        std::string words;
        if (total > 0) {
            char pct[16];
            std::snprintf(pct, sizeof pct, "%.0f%%", 100.0 * (done < total ? done : total) / total);
            words = fmt::format(fmt::runtime(t(aa::TextId::UpdProgressWithTotal)), pct, aa::update::megabytes(done), aa::update::megabytes(total), aa::update::megabytes(m_speed));
        }
        else {
            words = fmt::format(fmt::runtime(t(aa::TextId::UpdProgressNoTotal)), aa::update::megabytes(done), aa::update::megabytes(m_speed));
        }
        m_status->setString(words.c_str());
        fit(m_status);
        drawBar(total > 0 ? static_cast<float>(std::min(1.0, done / total)) : 0.f);
    }

    // everything is in place: count down, then restart
    void finished() {
        m_onCancel = nullptr;
        m_done = true;
        m_countdown = 3.f;
        drawBar(1.f);
        m_hint->setString(t(aa::TextId::UpdReopen));
        showCountdown();
    }

    void failed(std::string const& why) {
        m_onCancel = nullptr;
        m_failed = true;
        m_title->setString(t(aa::TextId::UpdFailedTitle));
        m_status->setString(why.c_str());
        fit(m_status);
        m_hint->setString(t(aa::TextId::UpdTapClose));
    }

    void update(float dt) override {
        m_clock += dt;
        if (!m_done) return;
        m_countdown -= dt;
        if (m_countdown <= 0.f) {
            m_done = false;
            if (!restartGame()) {
                m_status->setString(t(aa::TextId::UpdRestartHint));
                m_hint->setString("");
                m_failed = true;
            }
            return;
        }
        showCountdown();
    }

protected:
    aa::Lang m_lang = aa::Lang::English;
    CCSize m_win;
    CCLabelBMFont* m_title = nullptr;
    CCLabelBMFont* m_status = nullptr;
    CCLabelBMFont* m_hint = nullptr;
    CCDrawNode* m_bar = nullptr;
    float m_barX = 0.f, m_barW = 0.f, m_barY = 0.f;
    float m_clock = 0.f, m_countdown = 0.f;
    double m_speed = 0.0, m_speedAt = 0.0, m_speedBytes = 0.0;
    bool m_done = false, m_failed = false;
    std::function<void()> m_onCancel;

    static void rect(CCDrawNode* d, float x, float y, float w, float h, ccColor4F color) {
        CCPoint pts[4] = {CCPoint(x, y), CCPoint(x + w, y), CCPoint(x + w, y + h), CCPoint(x, y + h)};
        d->drawPolygon(pts, 4, color, 0, color);
    }

    char const* t(aa::TextId id) const {
        return aa::text(m_lang, id);
    }

    CCLabelBMFont* text(char const* s, float size, ccColor3B color, float y) {
        char const* font = aa::fontFor(m_lang, true);
        auto l = CCLabelBMFont::create(s, font);
        l->setScale(size / lineHeight(font));
        l->setColor(color);
        l->setPosition(CCPoint(m_win.width / 2, y));
        this->addChild(l, 2);
        return l;
    }

    // never wider than the screen
    void fit(CCLabelBMFont* l) {
        float want = (l == m_title ? 22.f : 13.f) / lineHeight(aa::fontFor(m_lang, true));
        limitNodeWidth(l, m_win.width * .9f, want, .02f);
    }

    void drawBar(float fraction) {
        m_bar->clear();
        rect(m_bar, m_barX, m_barY, m_barW, 17.f, ccc4f(1.f, 1.f, 1.f, .96f));
        rect(m_bar, m_barX, m_barY, m_barW * std::clamp(fraction, 0.f, 1.f), 17.f, ccc4f(.533f, .847f, .722f, 1.f));
    }

    void showCountdown() {
        int seconds = std::max(1, static_cast<int>(std::ceil(m_countdown)));
        if (seconds == 1) m_status->setString(t(aa::TextId::UpdRestartOne));
        else m_status->setString(fmt::format(fmt::runtime(t(aa::TextId::UpdRestartMany)), seconds).c_str());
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
        if (m_checkPending || m_alertPending || m_downloading || m_screen) return;
        m_checkPending = true;
        unsigned id = ++m_checkId;
        auto req = web::WebRequest();
        req.header("User-Agent", "AltFlow-Updater");
        req.header("Accept", "application/vnd.github+json");
        setRequestTimeout(req, kCheckTimeoutSeconds);
        std::string mine = installedVersion();
        std::string game = Loader::get()->getGameVersion();
        log::info("Alt Flow update check: installed '{}', game '{}'", mine, game);
        m_checking.spawn(req.get(kLatestRelease), [this, id, mine, game](web::WebResponse res) {
            if (id != m_checkId) return; // a newer check replaced this one
            if (!res.ok()) {
                log::warn("Alt Flow update check failed (code {}); trying the release feed", res.code());
                checkFeed(id, mine, game);
                return;
            }
            auto body = res.string();
            if (!body) {
                log::warn("Alt Flow update check returned no text; trying the release feed");
                checkFeed(id, mine, game);
                return;
            }
            auto const& json = body.unwrap();
            std::string tag = aa::update::field(json, "tag_name");
            // a 2.2081 install needs its own package; the 2.2091 one would not load there
            auto asset = aa::update::assetName(game);
            std::string url = aa::update::assetUrl(json, asset);
            if (tag.empty() || url.empty()) {
                log::warn("Alt Flow update check: latest tag '{}' has no {} asset; trying the release feed", tag, asset);
                checkFeed(id, mine, game);
                return;
            }
            m_checkPending = false;
            auto notesBody = aa::update::stringField(json, "body");
            offer(tag, url, aa::update::releaseNotes(notesBody), mine);
        });
    }

    // The same offer from the releases feed, without release notes (the feed has no plain body).
    void checkFeed(unsigned id, std::string const& mine, std::string const& game) {
        auto req = web::WebRequest();
        req.header("User-Agent", "AltFlow-Updater");
        setRequestTimeout(req, kCheckTimeoutSeconds);
        m_feed.spawn(req.get(kReleasesFeed), [this, id, mine, game](web::WebResponse res) {
            if (id != m_checkId) return;
            m_checkPending = false;
            if (!res.ok()) {
                log::warn("Alt Flow update feed failed (code {})", res.code());
                return;
            }
            auto body = res.string();
            if (!body) {
                log::warn("Alt Flow update feed returned no text");
                return;
            }
            std::string tag = aa::update::atomTag(body.unwrap());
            if (tag.empty()) {
                log::warn("Alt Flow update feed had no release tag");
                return;
            }
            log::info("Alt Flow update feed: latest tag '{}'", tag);
            auto asset = aa::update::assetName(game);
            offer(tag, aa::update::releaseDownloadUrl(tag, asset), "", mine);
        });
    }

    void offer(std::string const& tag, std::string const& url, std::string const& notes, std::string const& mine) {
        if (!aa::update::newer(tag, mine)) {
            log::info("Alt Flow is up to date: installed '{}', latest '{}'", mine, tag);
            return;
        }
        if (m_alertPending || m_downloading || m_screen || url.empty()) return;
        m_url = url;
        m_alertPending = true;
        log::info("Alt Flow update available: '{}' -> '{}'", mine, tag);
        auto text = aa::update::offerText(mine, tag, notes);
        if (notes.empty()) {
            FLAlertLayer::create(this, "Alt Flow is Outdated", text.c_str(), "Dismiss", "Update")->show();
        }
        else {
            // Wrap the notes ourselves and use a smaller scale: the scrolling alert lays text out
            // wider than its box at scale 1, which clips the sides of every line.
            text = aa::update::wrapText(text, 60);
            FLAlertLayer::create(this, "Alt Flow is Outdated", text.c_str(), "Dismiss", "Update", 330.f, true, 185.f, .8f)->show();
        }
    }

    void FLAlert_Clicked(FLAlertLayer*, bool update) override {
        m_alertPending = false;
        if (update) start();
    }

private:
    geode::async::TaskHolder<web::WebResponse> m_checking;
    geode::async::TaskHolder<web::WebResponse> m_feed;
    geode::async::TaskHolder<web::WebResponse> m_download;
    std::string m_url;
    AAUpdateLayer* m_screen = nullptr;
    unsigned m_checkId = 0;
    unsigned m_downloadId = 0;
    bool m_checkPending = false;
    bool m_alertPending = false;
    bool m_downloading = false;

    void start() {
        if (m_url.empty() || m_downloading || m_screen) return;
        auto* screen = AAUpdateLayer::create();
        if (!screen) return;
        screen->retain();
        screen->setOnCancel([this] { cancelDownload(); });
        screen->show();
        m_screen = screen;
        m_downloading = true;
        unsigned id = ++m_downloadId;
        auto req = web::WebRequest();
        req.header("User-Agent", "AltFlow-Updater");
        setRequestTimeout(req, kDownloadTimeoutSeconds);
        req.onProgress([this, id](web::WebProgress const& p) {
            auto done = static_cast<double>(p.downloaded());
            auto total = static_cast<double>(p.downloadTotal());
            Loader::get()->queueInMainThread([this, id, done, total] {
                if (id != m_downloadId || !m_downloading || !m_screen) return;
                m_screen->progress(done, total);
            });
        });
        m_download.spawn(req.get(m_url), [this, id](web::WebResponse res) {
            if (id != m_downloadId || !m_downloading) return; // cancelled or replaced
            m_downloading = false;
            if (!res.ok()) {
                if (res.code() == 0) return end(errorWord(aa::TextId::UpdErrTimeout));
                return end(fmt::format(fmt::runtime(errorWord(aa::TextId::UpdErrCode)), res.code()));
            }
            auto const& bytes = res.data();
            if (!aa::update::isModPackage(bytes)) return end(errorWord(aa::TextId::UpdErrNotMod));
            auto archive = utils::file::Unzip::create(bytes);
            if (!archive || !archive.unwrap().hasEntry("mod.json")) return end(errorWord(aa::TextId::UpdErrNotMod));
            auto manifest = archive.unwrap().extract("mod.json");
            if (!manifest || manifest.unwrap().empty()) return end(errorWord(aa::TextId::UpdErrNotMod));
            std::string why;
            if (!installPackage(bytes, why)) return end(why);
            auto* doneScreen = m_screen;
            m_screen = nullptr;
            if (!doneScreen) return;
            doneScreen->finished();
            doneScreen->release();
        });
    }

    void cancelDownload() {
        if (!m_downloading) return;
        ++m_downloadId;
        m_downloading = false;
        m_download.cancel();
        auto* screen = m_screen;
        m_screen = nullptr;
        if (!screen) return;
        screen->cancelled();
        screen->release();
    }

    void end(std::string const& why) {
        m_downloading = false;
        auto* screen = m_screen;
        m_screen = nullptr;
        if (!screen) return;
        screen->failed(why);
        screen->release();
    }
};

} // namespace

// The v2.8.3 downgrade helper turned "Check for updates" off on purpose when it installed the old
// v2.7.0 build. The normal updater respects that saved off value, so anyone who came through
// that downgrade never sees an update offer again. Turn the check back on one time for every
// install; after that the setting is the player's own choice again.
$on_mod(Loaded) {
    auto* mod = Mod::get();
    if (mod->getSavedValue<bool>("updater-check-restored", false)) return;
    if (!mod->getSettingValue<bool>("check-updates")) mod->setSettingValue<bool>("check-updates", true);
    mod->setSavedValue<bool>("updater-check-restored", true);
}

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
