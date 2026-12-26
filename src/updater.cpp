// Alt Flow updater. When the game reaches the main menu it looks for a newer release on GitHub. If there is one it
// offers it ("Alt Flow out of date": Dismiss / Update), and Update shows a progress screen while the new .geode is
// downloaded over this mod's own file, then restarts the game.
//
// This file stands alone: nothing else in the mod uses it, so deleting it leaves everything else unchanged.

#include "update_logic.hpp"
#include "shared.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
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
        if (auto probe = CCLabelBMFont::create("Ag", font)) cache = probe->getContentSize().height;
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

// ---- the updater look: graphene gray panels with one anodized violet mark ----
// Direction: exact, quiet, machined. One neutral ramp and one accent. The accent stays in three
// places only: the rule at the top left of each card, the one figure that matters and the
// progress fill. The primary button is off-white, so the accent never has to shout.
namespace look {
constexpr int kCard = 0x18181B;   // graphene, the card surface
constexpr int kRaised = 0x232327; // graphene, the quiet button
constexpr int kTrack = 0x2B2B31;  // the progress track
constexpr int kText = 0xF2F1F6;   // primary text, and the primary button fill
constexpr int kSub = 0xB6B4C2;    // secondary text
constexpr int kMute = 0x86849A;   // muted text and units
constexpr int kViolet = 0x8C7BD0; // anodized violet: the mark, the figure and the fill
constexpr int kError = 0xE3A0A0;  // toned-down red, only for error lines
constexpr int kDim = 0x4A4A52;    // a frozen bar after a failure or a cancel
} // namespace look

ccColor3B uhex(int rgb) {
    return ccc3((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}

ccColor4F ucol(int rgb, float a = 1.f) {
    ccColor3B c = uhex(rgb);
    return ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, a);
}

CCDrawNode* uDraw() {
    auto d = CCDrawNode::create();
    d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
    return d;
}

// One rounded rectangle as a polygon, the same shape on every card and button.
void uRound(CCDrawNode* d, CCRect r, float rad, ccColor4F fill, float border = 0.f, ccColor4F edge = {0, 0, 0, 0}) {
    if (!d || r.size.width <= 0.f || r.size.height <= 0.f) return;
    rad = std::min({rad, r.size.width / 2.f, r.size.height / 2.f});
    constexpr int seg = 6;
    CCPoint corners[4] = {
        {r.getMaxX() - rad, r.getMaxY() - rad},
        {r.getMinX() + rad, r.getMaxY() - rad},
        {r.getMinX() + rad, r.getMinY() + rad},
        {r.getMaxX() - rad, r.getMinY() + rad},
    };
    CCPoint pts[4 * (seg + 1)];
    int n = 0;
    // Skip points that land on the point before them, so a pill has no zero-length edges.
    auto push = [&](CCPoint p) {
        if (n > 0) {
            float dx = pts[n - 1].x - p.x, dy = pts[n - 1].y - p.y;
            if (dx * dx + dy * dy < 1e-8f) return;
        }
        pts[n++] = p;
    };
    for (int c = 0; c < 4; ++c) {
        if (rad <= 0.f) {
            push(corners[c]);
            continue;
        }
        for (int i = 0; i <= seg; ++i) {
            float a = (c + i / static_cast<float>(seg)) * 1.5707963f;
            push(corners[c] + CCPoint{std::cos(a), std::sin(a)} * rad);
        }
    }
    if (n > 1) {
        float dx = pts[n - 1].x - pts[0].x, dy = pts[n - 1].y - pts[0].y;
        if (dx * dx + dy * dy < 1e-8f) --n;
    }
    if (n >= 3) d->drawPolygon(pts, n, fill, border, border > 0.f ? edge : fill);
}

void uSolid(CCDrawNode* d, float x, float y, float w, float h, ccColor4F c) {
    CCPoint pts[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
    d->drawPolygon(pts, 4, c, 0, c);
}

// One pill from a plain quad and two round caps. The progress bar uses only this, so its shape
// stays a clean capsule at every width.
void uPill(CCDrawNode* d, float x, float y, float w, float h, ccColor4F c) {
    if (!d || w <= 0.f || h <= 0.f) return;
    if (w <= h) {
        d->drawCircle({x + w / 2.f, y + h / 2.f}, w / 2.f, c, 0, {0, 0, 0, 0}, 14);
        return;
    }
    float r = h / 2.f;
    uSolid(d, x + r, y, w - 2 * r, h, c);
    d->drawCircle({x + r, y + r}, r, c, 0, {0, 0, 0, 0}, 14);
    d->drawCircle({x + w - r, y + r}, r, c, 0, {0, 0, 0, 0}, 14);
}

CCLabelBMFont* uLabel(CCNode* parent, aa::Lang lang, std::string const& s, bool display, float size, int rgb, float opacity = 1.f) {
    char const* font = aa::fontFor(lang, display);
    auto l = CCLabelBMFont::create(s.c_str(), font);
    if (!l) { // a missing atlas must never crash the screen: fall back to the game's font
        font = display ? "bigFont.fnt" : "chatFont.fnt";
        l = CCLabelBMFont::create(s.c_str(), font);
    }
    if (!l) return nullptr;
    l->setScale(size / lineHeight(font));
    l->setColor(uhex(rgb));
    l->setOpacity(static_cast<GLubyte>(std::clamp(opacity, 0.f, 1.f) * 255.f));
    parent->addChild(l, 2);
    return l;
}

void uFit(CCLabelBMFont* l, aa::Lang lang, bool display, float size, float maxWidth) {
    if (!l) return;
    float want = size / lineHeight(aa::fontFor(lang, display));
    limitNodeWidth(l, maxWidth, want, .02f);
}

// A short anodized rule at the top left of each card: the updater's one mark, used nowhere else.
// A plain 24x2 bar, so it stays a crisp straight line at every size.
void uRule(CCDrawNode* face, float x, float y) {
    uSolid(face, x, y, 24.f, 2.f, ucol(look::kViolet));
}

// The progress screen: a graphene card over the dimmed game. While downloading, the figure and
// the bar glide toward every new value; when the install is done the bar drains smoothly through
// a three second countdown and the digit eases in on each step.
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
        auto scrim = uDraw();
        uSolid(scrim, 0.f, 0.f, m_win.width, m_win.height, ccc4f(0.f, 0.f, 0.f, .62f));
        addChild(scrim, 0);

        m_scale = std::min({1.f, (m_win.width - 16.f) / CW, (m_win.height - 16.f) / CH});
        m_card = CCNode::create();
        m_card->setContentSize({CW, CH});
        m_card->setAnchorPoint({.5f, .5f});
        m_card->setPosition({m_win.width / 2.f, m_win.height / 2.f});
        m_card->setScale(m_scale);
        addChild(m_card, 1);

        auto face = uDraw();
        m_card->addChild(face, 0);
        uRound(face, {0, 0, CW, CH}, 16.f, ucol(look::kCard, .98f), 1.f, ucol(0xFFFFFF, .08f));
        uRule(face, kPad, CH - 28.f);

        m_bar = uDraw();
        m_card->addChild(m_bar, 1);

        // One left line for the words and one right line for the figure, like an instrument readout.
        m_title = uLabel(m_card, m_lang, t(aa::TextId::UpdTitle), true, 15.f, look::kText);
        m_status = uLabel(m_card, m_lang, t(aa::TextId::UpdStarting), false, 10.5f, look::kSub);
        m_figure = uLabel(m_card, m_lang, "0%", true, 32.f, look::kViolet);
        m_metaLeft = uLabel(m_card, m_lang, "", false, 9.5f, look::kMute);
        m_metaRight = uLabel(m_card, m_lang, "", false, 9.5f, look::kMute);
        m_hint = uLabel(m_card, m_lang, t(aa::TextId::UpdTapCancel), false, 9.5f, look::kMute);
        // Every label may be null when no font loads; place it only if it exists.
        if (m_title) {
            m_title->setAnchorPoint({0.f, .5f});
            m_title->setPosition({kPad, CH - 52.f});
            uFit(m_title, m_lang, true, 15.f, kHeadW);
        }
        if (m_status) {
            m_status->setAnchorPoint({0.f, .5f});
            m_status->setPosition({kPad, CH - 76.f});
            uFit(m_status, m_lang, false, 10.5f, kHeadW);
        }
        if (m_figure) {
            m_figure->setAnchorPoint({1.f, .5f});
            m_figure->setPosition({CW - kPad, CH - 64.f});
            m_figureBase = m_figure->getScale();
        }
        if (m_metaLeft) {
            m_metaLeft->setAnchorPoint({0.f, .5f});
            m_metaLeft->setPosition({kPad, 88.f});
            m_metaLeft->setVisible(false);
        }
        if (m_metaRight) {
            m_metaRight->setAnchorPoint({1.f, .5f});
            m_metaRight->setPosition({CW - kPad, 88.f});
            m_metaRight->setVisible(false);
        }
        if (m_hint) {
            m_hint->setAnchorPoint({0.f, .5f});
            m_hint->setPosition({kPad, 40.f});
            uFit(m_hint, m_lang, false, 9.5f, CW - 2 * kPad);
        }

        // One short entrance: the card settles from 97% to full size. No bounce.
        m_card->setScale(m_scale * .97f);
        m_card->runAction(CCEaseExponentialOut::create(CCScaleTo::create(.2f, m_scale)));

        drawBar();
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
        if (m_figure) m_figure->setVisible(false);
        if (m_metaLeft) m_metaLeft->setVisible(false);
        if (m_metaRight) m_metaRight->setVisible(false);
        setLine(m_title, true, 15.f, look::kText, t(aa::TextId::UpdCancelledTitle), kHeadW);
        setLine(m_status, false, 10.5f, look::kSub, t(aa::TextId::UpdCancelledStatus), kHeadW);
        setLine(m_hint, false, 9.5f, look::kMute, t(aa::TextId::UpdTapClose), CW - 2 * kPad);
        drawBar();
    }

    // the download made progress; the screen eases toward these values in update()
    void progress(double done, double total) {
        if (m_done || m_failed) return;
        double now = m_clock;
        if (now - m_speedAt >= 0.25) {
            double instant = (done - m_speedBytes) / std::max(0.001, now - m_speedAt);
            m_speed = m_speed <= 0.0 ? std::max(0.0, instant) : m_speed * 0.6 + std::max(0.0, instant) * 0.4;
            m_speedAt = now;
            m_speedBytes = done;
        }
        m_doneBytes = std::max(0.0, done);
        if (total > 0.0) {
            m_hasTotal = true;
            m_totalBytes = total;
            m_target = static_cast<float>(std::clamp(done / total, 0.0, 1.0));
        }
        if (!m_started) {
            m_started = true;
            if (m_status) {
                m_status->setString(""); // the figure and the size line say the rest
                m_status->setVisible(false);
            }
        }
    }

    // everything is in place: count down, then restart
    void finished() {
        m_onCancel = nullptr;
        m_done = true;
        m_failed = false;
        m_countdownTotal = 3.f;
        m_countdown = m_countdownTotal;
        m_target = 1.f;
        m_hasTotal = true;
        m_digit = -1;
        m_digitT = 0.f;
        if (m_metaLeft) m_metaLeft->setVisible(false);
        if (m_metaRight) m_metaRight->setVisible(false);
        setLine(m_hint, false, 9.5f, look::kMute, t(aa::TextId::UpdReopen), CW - 2 * kPad);
        stepCountdown(0.f);
    }

    void failed(std::string const& why) {
        m_onCancel = nullptr;
        m_done = false;
        m_failed = true;
        if (m_figure) m_figure->setVisible(false);
        if (m_metaLeft) m_metaLeft->setVisible(false);
        if (m_metaRight) m_metaRight->setVisible(false);
        setLine(m_title, true, 15.f, look::kText, t(aa::TextId::UpdFailedTitle), kHeadW);
        setLine(m_status, false, 10.5f, look::kError, why, kHeadW);
        setLine(m_hint, false, 9.5f, look::kMute, t(aa::TextId::UpdTapClose), CW - 2 * kPad);
        drawBar();
    }

    void update(float dt) override {
        float span = std::clamp(dt, 0.f, .1f);
        if (span <= 0.f) return;
        m_clock += span;
        if (!m_failed) {
            if (m_done) {
                m_countdown -= span;
                if (m_countdown <= 0.f) {
                    m_done = false;
                    m_countdown = 0.f;
                    m_target = 0.f;
                    m_shown = 0.f; // the bar ends empty, with no dot left behind
                    drawBar();
                    if (!restartGame()) restartFailed();
                    return;
                }
                m_target = std::clamp(m_countdown / m_countdownTotal, 0.f, 1.f);
                stepCountdown(span);
            } else if (!m_hasTotal) {
                m_runner = std::fmod(m_runner + span * .55f, 1.f); // the bar glides until the size is known
            }
            float k = 1.f - std::exp(-span * 9.f);
            m_shown += (m_target - m_shown) * k;
            m_doneShown += (m_doneBytes - m_doneShown) * k;
            updateFigure();
            if (!m_done) updateMeta();
        }
        drawBar();
    }

protected:
    static constexpr float CW = 420.f;
    static constexpr float CH = 224.f;
    static constexpr float kPad = 24.f;
    static constexpr float kHeadW = CW - 2 * kPad - 96.f; // title and status stop before the figure
    static constexpr float kBarY = 105.f;
    static constexpr float kBarH = 6.f;

    aa::Lang m_lang = aa::Lang::English;
    CCSize m_win;
    CCNode* m_card = nullptr;
    CCDrawNode* m_bar = nullptr;
    CCLabelBMFont* m_title = nullptr;
    CCLabelBMFont* m_status = nullptr;
    CCLabelBMFont* m_figure = nullptr;
    CCLabelBMFont* m_metaLeft = nullptr;
    CCLabelBMFont* m_metaRight = nullptr;
    CCLabelBMFont* m_hint = nullptr;
    float m_scale = 1.f;
    float m_figureBase = 1.f;
    float m_clock = 0.f, m_countdown = 0.f, m_countdownTotal = 3.f;
    float m_target = 0.f, m_shown = 0.f, m_runner = 0.f, m_digitT = 0.f;
    int m_digit = -1;
    double m_speed = 0.0, m_speedAt = 0.0, m_speedBytes = 0.0, m_doneBytes = 0.0, m_doneShown = 0.0, m_totalBytes = 0.0;
    bool m_hasTotal = false, m_started = false, m_done = false, m_failed = false;
    std::string m_figureText, m_metaLeftText, m_metaRightText;
    std::function<void()> m_onCancel;

    char const* t(aa::TextId id) const {
        return aa::text(m_lang, id);
    }

    void setLine(CCLabelBMFont* l, bool display, float size, int rgb, std::string const& s, float maxWidth) {
        if (!l) return;
        l->setString(s.c_str());
        l->setColor(uhex(rgb));
        l->setVisible(true);
        uFit(l, m_lang, display, size, maxWidth);
    }

    void stepCountdown(float span) {
        m_digitT += span;
        int digit = std::clamp(static_cast<int>(std::ceil(m_countdown)), 1, 3);
        if (digit != m_digit) {
            m_digit = digit;
            m_digitT = 0.f;
            if (digit == 1) setLine(m_status, false, 10.5f, look::kSub, t(aa::TextId::UpdRestartOne), kHeadW);
            else setLine(m_status, false, 10.5f, look::kSub, fmt::format(fmt::runtime(t(aa::TextId::UpdRestartMany)), digit), kHeadW);
        }
        // Each new digit eases in: a little larger and softer at first, settling to full size.
        float pop = std::exp(-m_digitT * 11.f);
        if (m_figure) {
            m_figure->setScale(m_figureBase * (1.f + .06f * pop));
            m_figure->setOpacity(static_cast<GLubyte>(255.f * (1.f - .45f * pop)));
        }
    }

    void updateFigure() {
        if (!m_figure) return;
        std::string s;
        if (m_done) s = std::to_string(m_digit);
        else if (m_hasTotal) s = fmt::format("{}%", static_cast<int>(std::lround(std::clamp(m_shown, 0.f, 1.f) * 100.f)));
        else s = fmt::format("{} MB", aa::update::megabytes(m_doneShown));
        if (s == m_figureText) return;
        m_figureText = s;
        m_figure->setString(s.c_str());
    }

    void updateMeta() {
        if (!m_metaLeft || !m_metaRight) return;
        bool show = m_hasTotal || m_doneBytes > 0.0;
        m_metaLeft->setVisible(show);
        m_metaRight->setVisible(show);
        if (!show) return;
        std::string left = aa::update::updateSizeText(m_doneShown, m_hasTotal ? m_totalBytes : 0.0);
        std::string right = fmt::format("{} MB/s", aa::update::megabytes(m_speed));
        if (left != m_metaLeftText) {
            m_metaLeftText = left;
            m_metaLeft->setString(left.c_str());
        }
        if (right != m_metaRightText) {
            m_metaRightText = right;
            m_metaRight->setString(right.c_str());
        }
    }

    void drawBar() {
        if (!m_bar) return;
        m_bar->clear();
        float trackW = CW - 2 * kPad;
        uPill(m_bar, kPad, kBarY, trackW, kBarH, ucol(look::kTrack));
        if (m_failed) {
            float f = std::clamp(m_shown, 0.f, 1.f);
            if (f > .01f) uPill(m_bar, kPad, kBarY, std::max(kBarH, trackW * f), kBarH, ucol(look::kDim));
            return;
        }
        if (!m_done && !m_hasTotal) {
            // The total size is not known yet: a short pill glides inside the track. It shows
            // that bytes are moving without pretending to know a share.
            constexpr float segW = 64.f;
            float p = .5f - .5f * std::cos(m_runner * 6.2831853f);
            uPill(m_bar, kPad + (trackW - segW) * p, kBarY, segW, kBarH, ucol(look::kViolet));
            return;
        }
        float frac = std::clamp(m_shown, 0.f, 1.f);
        if (frac <= 0.f) return;
        float w = std::max(kBarH, trackW * frac);
        uPill(m_bar, kPad, kBarY, w, kBarH, ucol(look::kViolet));
    }

    void restartFailed() {
        m_failed = true;
        if (m_figure) m_figure->setVisible(false);
        setLine(m_status, false, 10.5f, look::kSub, t(aa::TextId::UpdRestartHint), kHeadW);
        setLine(m_hint, false, 9.5f, look::kMute, t(aa::TextId::UpdTapClose), CW - 2 * kPad);
        drawBar();
    }
};

// The offer card: graphene panel, the version line, the release notes in a small scroll box
// when the release has them, and two buttons. It replaces the stock alert so the updater reads
// as one piece with the progress card. The notes box scrolls with a finger drag or the mouse
// wheel, and a thin muted thumb on its right shows how far down the notes are.
class AAUpdateOffer : public Popup {
public:
    static constexpr float W = 400.f;
    static constexpr float kPad = 24.f;
    static constexpr float kBtnY = 24.f;
    static constexpr float kBtnH = 32.f;
    static constexpr float kNotesY = 72.f;
    static constexpr float kNotesH = 112.f;
    static constexpr float kShortH = 148.f; // title, version line and buttons
    static constexpr float kTallH = 276.f;  // with the notes box above the buttons

    static AAUpdateOffer* create(std::string const& mine, std::string const& tag, std::string const& notes,
                                 std::function<void()> onUpdate, std::function<void()> onDismiss) {
        auto* card = new AAUpdateOffer();
        card->m_onUpdate = std::move(onUpdate);
        card->m_onDismiss = std::move(onDismiss);
        card->m_header = aa::update::offerText(mine, tag, "");
        if (!notes.empty()) {
            auto full = aa::update::offerText(mine, tag, notes);
            auto at = full.find('\n');
            auto start = at == std::string::npos ? std::string::npos : full.find_first_not_of('\n', at);
            if (start != std::string::npos) card->m_notes = full.substr(start); // starts at "What's new:"
        }
        card->m_height = card->m_notes.empty() ? kShortH : kTallH;
        if (card->init()) {
            card->autorelease();
            return card;
        }
        delete card;
        return nullptr;
    }

    ~AAUpdateOffer() override {
        if (!m_closed) {
            m_closed = true;
            if (m_onDismiss) m_onDismiss();
        }
    }

protected:
    std::string m_header;
    std::string m_notes;
    float m_height = kShortH;
    bool m_closed = false;
    std::function<void()> m_onUpdate;
    std::function<void()> m_onDismiss;
    // The notes scroll by mouse wheel (ScrollLayer) and by finger drag, handled here so it
    // works on phones whatever the popup's own touch priority is.
    CCNode* m_root = nullptr;
    geode::ScrollLayer* m_scroll = nullptr;
    CCDrawNode* m_thumb = nullptr;
    CCRect m_notesRect{0.f, 0.f, 0.f, 0.f};
    float m_viewH = 0.f, m_contentH = 0.f, m_thumbAt = 0.f;
    bool m_scrollable = false;
    CCTouch* m_dragTouch = nullptr;
    CCPoint m_dragStart{0.f, 0.f};
    float m_dragContentY = 0.f;

    bool init() override {
        if (!Popup::init(W, m_height)) return false;
        if (!m_mainLayer) return false;
        if (m_bgSprite) m_bgSprite->setVisible(false);
        if (m_closeBtn) m_closeBtn->setVisible(false);
        auto lang = aa::currentLanguage();
        auto win = CCDirector::get()->getWinSize();
        float fit = std::min({1.f, (win.width - 12.f) / W, (win.height - 12.f) / m_height});
        auto root = CCNode::create();
        root->setContentSize({W, m_height});
        root->setAnchorPoint({.5f, .5f});
        root->setPosition({W / 2, m_height / 2});
        root->setScale(fit);
        m_mainLayer->addChild(root, 2);
        m_root = root;

        auto face = uDraw();
        root->addChild(face, 0);
        uRound(face, {0, 0, W, m_height}, 16.f, ucol(look::kCard, .98f), 1.f, ucol(0xFFFFFF, .08f));
        uRule(face, kPad, m_height - 28.f);
        if (!m_notes.empty())
            uRound(face, {kPad, kNotesY, W - 2 * kPad, kNotesH}, 10.f, ucol(look::kRaised), 1.f, ucol(0xFFFFFF, .08f));

        // uLabel gives a nullptr when no font could be loaded; place each label only if it exists.
        if (auto title = uLabel(root, lang, aa::text(lang, aa::TextId::UpdAvailable), true, 15.f, look::kText)) {
            title->setAnchorPoint({0.f, .5f});
            title->setPosition({kPad, m_height - 52.f});
            uFit(title, lang, true, 15.f, W - 2 * kPad);
        }

        if (auto header = uLabel(root, lang, m_header, false, 10.5f, look::kSub)) {
            header->setAnchorPoint({0.f, .5f});
            header->setPosition({kPad, m_height - 76.f});
            uFit(header, lang, false, 10.5f, W - 2 * kPad);
        }

        if (!m_notes.empty()) {
            constexpr float pad = 12.f; // the text column inside the inset
            float boxW = W - 2 * kPad - 2 * pad;
            float boxH = kNotesH - 2 * pad;
            auto scroll = geode::ScrollLayer::create(CCSize{boxW, boxH}, true, true);
            if (scroll) {
                scroll->setPosition({W / 2, kNotesY + kNotesH / 2});
                root->addChild(scroll, 1);
                auto wrapped = aa::update::wrapText(m_notes, 60);
                char const* font = aa::fontFor(lang, false);
                auto text = CCLabelBMFont::create(wrapped.c_str(), font);
                if (text && scroll->m_contentLayer) {
                    text->setScale(10.f / lineHeight(font));
                    text->setColor(uhex(look::kSub));
                    text->setAnchorPoint({0.f, 1.f});
                    limitNodeWidth(text, boxW, text->getScale(), .02f);
                    float textH = text->getContentSize().height * text->getScale();
                    float contentH = std::max(boxH, textH + 2.f);
                    scroll->m_contentLayer->setContentSize({boxW, contentH});
                    text->setPosition({0.f, contentH});
                    scroll->m_contentLayer->addChild(text);
                    scroll->scrollToTop();
                    m_scroll = scroll;
                    m_viewH = boxH;
                    m_contentH = contentH;
                    m_scrollable = contentH > boxH + 1.f;
                    m_notesRect = {kPad, kNotesY, W - 2 * kPad, kNotesH};
                    if (m_scrollable) {
                        m_thumb = uDraw();
                        root->addChild(m_thumb, 2);
                        m_thumbAt = scroll->m_contentLayer->getPositionY();
                        drawThumb();
                        this->scheduleUpdate();
                    }
                }
            }
        }

        auto menu = CCMenu::create();
        menu->setPosition(CCPointZero);
        root->addChild(menu, 3);
        float btnW = (W - 2 * kPad - 8.f) / 2.f;
        addButton(menu, lang, {kPad, kBtnY, btnW, kBtnH}, false, aa::text(lang, aa::TextId::UpdLater), [this] { pick(false); });
        addButton(menu, lang, {kPad + btnW + 8.f, kBtnY, btnW, kBtnH}, true, aa::text(lang, aa::TextId::UpdUpdate), [this] { pick(true); });
        return true;
    }

    // The scroll thumb follows the notes whether they were moved by a drag or the mouse wheel.
    void update(float) override {
        if (!m_scrollable || !m_scroll || !m_scroll->m_contentLayer || !m_thumb) return;
        float y = m_scroll->m_contentLayer->getPositionY();
        if (std::fabs(y - m_thumbAt) < .25f) return;
        m_thumbAt = y;
        drawThumb();
    }

    void drawThumb() {
        if (!m_thumb) return;
        m_thumb->clear();
        float trackTop = kNotesY + kNotesH - 10.f;
        float trackH = kNotesH - 20.f;
        float thumbH = std::clamp(trackH * m_viewH / std::max(1.f, m_contentH), 14.f, trackH);
        float low = m_viewH - m_contentH; // the top of the notes sits at the lowest offset
        float p = low < -.5f ? std::clamp((m_thumbAt - low) / -low, 0.f, 1.f) : 0.f;
        float top = trackTop - p * (trackH - thumbH);
        uSolid(m_thumb, W - kPad - 10.f, top - thumbH, 2.f, thumbH, ucol(look::kMute, .55f));
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (m_scrollable && m_scroll && m_root && !m_closed) {
            CCPoint local = m_root->convertToNodeSpace(touch->getLocation());
            if (m_notesRect.containsPoint(local)) {
                m_dragTouch = touch;
                m_dragStart = local;
                m_dragContentY = m_scroll->m_contentLayer->getPositionY();
                return true;
            }
        }
        return Popup::ccTouchBegan(touch, event);
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (m_dragTouch && touch == m_dragTouch && m_scroll && m_root) {
            CCPoint local = m_root->convertToNodeSpace(touch->getLocation());
            float low = m_viewH - m_contentH; // the top of the notes sits at the lowest offset
            // Dragging up moves the text up and shows what lies further down.
            float y = std::clamp(m_dragContentY - (local.y - m_dragStart.y), low, 0.f);
            m_scroll->m_contentLayer->setPositionY(y);
            return;
        }
        Popup::ccTouchMoved(touch, event);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (m_dragTouch && touch == m_dragTouch) {
            m_dragTouch = nullptr;
            return;
        }
        Popup::ccTouchEnded(touch, event);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        if (m_dragTouch && touch == m_dragTouch) {
            m_dragTouch = nullptr;
            return;
        }
        Popup::ccTouchCancelled(touch, event);
    }

    void onClose(CCObject* sender) override {
        if (m_closed) {
            Popup::onClose(sender);
            return;
        }
        m_closed = true;
        auto dismiss = std::move(m_onDismiss);
        m_onUpdate = nullptr;
        m_onDismiss = nullptr;
        Popup::onClose(sender);
        if (dismiss) dismiss();
    }

    void addButton(CCMenu* menu, aa::Lang lang, CCRect r, bool primary, char const* name, std::function<void()> action) {
        auto face = CCNode::create();
        face->setContentSize(r.size);
        auto d = uDraw();
        face->addChild(d);
        if (primary) uRound(d, {0, 0, r.size.width, r.size.height}, 10.f, ucol(look::kText));
        else uRound(d, {0, 0, r.size.width, r.size.height}, 10.f, ucol(look::kRaised), 1.f, ucol(0xFFFFFF, .08f));
        if (auto label = uLabel(face, lang, name, false, 11.f, primary ? look::kCard : look::kText)) {
            label->setAnchorPoint({.5f, .5f});
            label->setPosition({r.size.width / 2, r.size.height / 2});
            uFit(label, lang, false, 11.f, r.size.width - 14.f);
        }
        auto item = CCMenuItemExt::createSpriteExtra(face, [action](CCObject*) { action(); });
        item->m_scaleMultiplier = 1.05f;
        item->setPosition(r.origin + r.size / 2);
        menu->addChild(item);
    }

    void pick(bool update) {
        if (m_closed) return;
        m_closed = true;
        auto updateCb = std::move(m_onUpdate);
        auto dismissCb = std::move(m_onDismiss);
        m_onUpdate = nullptr;
        m_onDismiss = nullptr;
        Popup::onClose(nullptr);
        if (update) {
            if (updateCb) updateCb();
        } else if (dismissCb) {
            dismissCb();
        }
    }
};

// offers the update and runs the download
class AAUpdater {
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
        auto* card = AAUpdateOffer::create(mine, tag, notes,
            [this] {
                m_alertPending = false;
                start();
            },
            [this] { m_alertPending = false; });
        if (!card) {
            m_alertPending = false;
            return;
        }
        card->show();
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
