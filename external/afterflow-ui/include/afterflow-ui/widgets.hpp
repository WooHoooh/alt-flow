// Afterflow UI - labels, buttons, switches, sliders and fields. MIT license, see LICENSE.
//
// Every widget is a normal cocos node: create it, give it a position and add it to anything.
#pragma once

#include "anim.hpp"
#include "draw.hpp"
#include "theme.hpp"

#include <Geode/ui/Button.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <functional>
#include <string>
#include <vector>

namespace afui {

using namespace cocos2d;

// ---------------------------------------------------------------- saved values

// a value that is kept in the save file of your mod. without a key it is not saved
template <class T>
struct Setting {
    std::string key;
    T initial{};

    T get() const { return key.empty() ? initial : geode::Mod::get()->getSavedValue<T>(key, initial); }
    void set(T const& value) const {
        if (!key.empty()) {
            geode::Mod::get()->setSavedValue<T>(key, value);
        }
    }
    void reset() const { set(initial); }
};

// ---------------------------------------------------------------- labels and icons

// font files of your own, for languages the bundled fonts have no letters for. empty means bundled
struct Fonts {
    std::string body;
    std::string display;
};

inline Fonts& fonts() {
    static Fonts files;
    return files;
}

namespace detail {
    // files of this library are resources of your mod, so they carry its prefix
    inline std::string resource(std::string const& name) { return std::string(""_spr) + name; }

    inline std::string const& font(bool bold) {
        if (auto const& own = bold ? fonts().display : fonts().body; !own.empty()) {
            return own;
        }
        static auto const find = [](char const* name, char const* fallback) {
            auto const file = resource(name);
            return geode::cocos::fileExistsInSearchPaths(file.c_str()) ? file : std::string(fallback);
        };
        static std::string const body = find("afterflow-body.fnt", "chatFont.fnt");
        static std::string const display = find("afterflow-display.fnt", "bigFont.fnt");
        return bold ? display : body;
    }
}

inline void fitWidth(CCNode* node, float maxWidth) {
    float const width = node->getContentSize().width * node->getScale();
    if (width > maxWidth && width > 0.f) {
        node->setScale(node->getScale() * std::max(maxWidth, 1.f) / width);
    }
}

// the size is the height of the letters in points, the same on every texture quality
inline CCLabelBMFont* label(std::string const& text, float size, ccColor3B color, bool bold = false) {
    auto const& font = detail::font(bold);
    auto* node = CCLabelBMFont::create("Ag", font.c_str());
    float const lineHeight = std::max(node->getContentSize().height, 1.f);
    node->setString(text.c_str());
    node->setScale(size * style().textSize * 1.42f / lineHeight);
    node->setColor(color);
    return node;
}

// "settings" finds the bundled afui-settings.png. anything with a dot is a file of your own
inline CCSprite* icon(std::string const& name, float size, ccColor3B color) {
    if (name.empty()) {
        return nullptr;
    }
    bool const isFile = name.find('.') != std::string::npos;
    auto* sprite = CCSprite::create(isFile ? name.c_str() : detail::resource("afui-" + name + ".png").c_str());
    if (!sprite) {
        return nullptr;
    }
    sprite->setScale(size / std::max(sprite->getContentSize().width, 1.f));
    sprite->setColor(color);
    return sprite;
}

// ---------------------------------------------------------------- touch

namespace detail {
    // false when a scroll layer above the node has clipped away the part that was touched
    inline bool isTouchInView(CCNode* node, CCTouch* touch) {
        for (auto* parent = node->getParent(); parent; parent = parent->getParent()) {
            if (geode::cast::typeinfo_cast<geode::ScrollLayer*>(parent)) {
                auto const size = parent->getContentSize();
                if (!CCRect(0.f, 0.f, size.width, size.height).containsPoint(parent->convertToNodeSpace(touch->getLocation()))) {
                    return false;
                }
            }
        }
        return true;
    }
}

// the base of everything that can be tapped: draw into it, it shrinks a little under the finger
class Pressable : public geode::Button {
public:
    static Pressable* create(CCSize const& size, std::function<void()> onTap) {
        auto* node = new Pressable();
        if (node->initPressable(size, std::move(onTap))) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        return detail::isTouchInView(this, touch) && geode::Button::ccTouchBegan(touch, event);
    }

    // sinks in while it is held and ends with one small bounce
    void selected() override {
        geode::Button::selected();
        play(CCEaseOut::create(CCScaleTo::create(0.05f, 0.94f), 2.f));
    }

    void unselected() override {
        geode::Button::unselected();
        play(bounceAction());
    }

    void bounce() { play(bounceAction()); }

private:
    geode::Ref<CCAction> m_motion;

    void play(CCAction* action) {
        if (!hasAnimations()) {
            return;
        }
        if (m_motion) {
            stopAction(m_motion);
        }
        m_motion = action;
        runAction(action);
    }

protected:
    bool initPressable(CCSize const& size, std::function<void()> onTap) {
        if (!geode::Button::init([onTap = std::move(onTap)](geode::Button*) {
                if (onTap) {
                    onTap();
                }
            })) {
            return false;
        }
        setContentSize(size);
        setAnchorPoint({ 0.5f, 0.5f });
        setAnimationType(AnimationType::None);
        return true;
    }
};

// ---------------------------------------------------------------- button

enum class ButtonStyle {
    Plain,   // grey, for everything that is not the main action
    Filled,  // the main action
    Tinted,  // accent colored outline
    Danger   // deletes or resets something
};

inline Pressable* button(std::string const& text, CCSize const& size, std::function<void()> onTap, ButtonStyle style = ButtonStyle::Plain,
    std::string const& iconName = "") {
    auto* node = Pressable::create(size, std::move(onTap));
    auto* back = draw::createNode();
    CCRect const rect(0.f, 0.f, size.width, size.height);
    float const radius = std::min(size.height * 0.34f, 9.f) * afui::style().corners;
    ccColor3B tint = textSoft();
    switch (style) {
        case ButtonStyle::Filled:
            draw::gradientRect(back, rect, radius, accent(), accentEnd());
            tint = textOn(mix(accent(), accentEnd(), 0.5f));
            break;
        case ButtonStyle::Tinted:
            draw::roundedRect(back, rect, radius, fade(accent(), 0.12f), fade(accent(), 0.5f), 0.7f);
            tint = accent();
            break;
        case ButtonStyle::Danger:
            draw::roundedRect(back, rect, radius, fade(danger(), 0.12f), fade(danger(), 0.5f), 0.7f);
            tint = danger();
            break;
        default:
            draw::roundedRect(back, rect, radius, veil(0.07f), veil(0.14f * afui::style().borders), 0.7f);
            break;
    }
    node->addChild(back);

    // the icon and the text are centered as one group
    float const iconSize = std::min(size.height * 0.5f, 13.f);
    auto* picture = icon(iconName, iconSize, tint);
    auto* name = text.empty() ? nullptr : label(text, std::min(size.height * 0.36f, 10.f), tint);
    float const gap = picture && name ? 5.f : 0.f;
    float const pictureWidth = picture ? iconSize : 0.f;
    if (name) {
        fitWidth(name, size.width - pictureWidth - gap - 12.f);
    }
    float const nameWidth = name ? name->getContentSize().width * name->getScale() : 0.f;
    float const left = (size.width - pictureWidth - gap - nameWidth) * 0.5f;
    if (picture) {
        picture->setPosition({ left + pictureWidth * 0.5f, size.height * 0.5f });
        node->addChild(picture, 1);
    }
    if (name) {
        name->setPosition({ left + pictureWidth + gap + nameWidth * 0.5f, size.height * 0.5f });
        node->addChild(name, 1);
    }
    return node;
}

// ---------------------------------------------------------------- toggle

class Toggle : public Pressable {
public:
    static Toggle* create(Setting<bool> setting, std::function<void(bool)> onChange = {}) {
        auto* node = new Toggle();
        if (node->initToggle(std::move(setting), std::move(onChange))) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }

    bool isOn() const { return m_isOn; }

    void flip() {
        m_isOn = !m_isOn;
        m_setting.set(m_isOn);
        if (m_onChange) {
            m_onChange(m_isOn);
        }
    }

    void update(float dt) override {
        if (m_knob.step(m_isOn ? 1.f : 0.f, 380.f, 28.f, dt, 0.06f, 0.004f)) {
            paint();
        }
    }

protected:
    Setting<bool> m_setting;
    std::function<void(bool)> m_onChange;
    CCDrawNode* m_art = nullptr;
    bool m_isOn = false;
    Spring m_knob;

    bool initToggle(Setting<bool> setting, std::function<void(bool)> onChange) {
        if (!initPressable({ 30.f, 17.f }, [this] { flip(); })) {
            return false;
        }
        m_setting = std::move(setting);
        m_onChange = std::move(onChange);
        m_isOn = m_setting.get();
        m_knob.value = m_isOn ? 1.f : 0.f;
        m_art = draw::createNode();
        addChild(m_art);
        paint();
        scheduleUpdate();
        return true;
    }

    void paint() {
        m_art->clear();
        auto const size = getContentSize();
        CCRect const track(0.f, 0.f, size.width, size.height);
        float const radius = size.height * 0.5f;
        draw::roundedRect(m_art, track, radius, veil(0.1f), veil(0.28f), 0.7f);
        float const mixed = std::clamp(m_knob.value, 0.f, 1.f);
        draw::gradientRect(m_art, track, radius, accent(), accentEnd(), mixed);
        // the knob stretches a little while it slides
        float const stretch = 1.f + std::min(std::abs(m_knob.velocity) * 0.015f, 0.15f);
        float const width = (size.height - 5.6f) * stretch;
        float const height = (size.height - 5.6f) / stretch;
        float const x = radius + (size.width - size.height) * m_knob.value;
        draw::roundedRect(m_art, CCRect(x - width * 0.5f, radius - height * 0.5f, width, height), height * 0.5f,
            fade(mix(textSoft(), textOn(mix(accent(), accentEnd(), 0.5f)), mixed), 1.f));
    }
};

// ---------------------------------------------------------------- slider

struct Range {
    float min = 0.f;
    float max = 1.f;
    float step = 0.f;        // 0 slides freely
    std::string suffix = ""; // shown after the number: "%", "x", " ms"
};

class Slider : public CCNode, public CCTouchDelegate {
public:
    // onRelease runs once at the end of a drag, for things that are too heavy for every step
    static Slider* create(float width, Range range, Setting<double> setting, std::function<void(float)> onChange = {},
        std::function<void(float)> onRelease = {}) {
        auto* node = new Slider();
        node->m_onRelease = std::move(onRelease);
        if (node->initSlider(width, std::move(range), std::move(setting), std::move(onChange))) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }

    float value() const { return m_value; }

    // moves the knob from outside, for example with a plus button. counts as a whole drag
    void setValue(float value) {
        float const next = std::clamp(value, m_range.min, m_range.max);
        if (next == m_value) {
            return;
        }
        m_value = next;
        m_setting.set(m_value);
        paint();
        if (m_onChange) {
            m_onChange(m_value);
        }
        if (m_onRelease) {
            m_onRelease(m_value);
        }
    }

    void onEnter() override {
        CCNode::onEnter();
        CCTouchDispatcher::get()->addTargetedDelegate(this, kCCMenuHandlerPriority, true);
    }

    void onExit() override {
        CCTouchDispatcher::get()->removeDelegate(this);
        CCNode::onExit();
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!geode::cocos::nodeIsVisible(this) || !detail::isTouchInView(this, touch)) {
            return false;
        }
        auto const point = convertToNodeSpace(touch->getLocation());
        if (!CCRect(-8.f, -6.f, m_trackWidth + 16.f, getContentSize().height + 12.f).containsPoint(point)) {
            return false;
        }
        m_isHeld = true;
        slideTo(point.x);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override { slideTo(convertToNodeSpace(touch->getLocation()).x); }
    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override { ccTouchEnded(touch, event); }
    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_isHeld = false;
        // written once, not on every step of the drag
        m_setting.set(m_value);
        paint();
        if (m_onRelease) {
            m_onRelease(m_value);
        }
    }

protected:
    static constexpr float VALUE_WIDTH = 34.f;

    Range m_range;
    Setting<double> m_setting;
    std::function<void(float)> m_onChange;
    std::function<void(float)> m_onRelease;
    CCDrawNode* m_art = nullptr;
    CCLabelBMFont* m_text = nullptr;
    float m_textScale = 1.f;
    float m_trackWidth = 0.f;
    float m_value = 0.f;
    bool m_isHeld = false;

    bool initSlider(float width, Range range, Setting<double> setting, std::function<void(float)> onChange) {
        if (!CCNode::init()) {
            return false;
        }
        m_range = std::move(range);
        m_setting = std::move(setting);
        m_onChange = std::move(onChange);
        m_trackWidth = std::max(width - VALUE_WIDTH, 20.f);
        m_value = std::clamp(static_cast<float>(m_setting.get()), m_range.min, m_range.max);
        setContentSize({ width, 14.f });
        setAnchorPoint({ 0.5f, 0.5f });
        m_art = draw::createNode();
        addChild(m_art);
        m_text = label("0", 8.5f, textStrong());
        m_text->setAnchorPoint({ 1.f, 0.5f });
        m_text->setPosition({ width, 7.f });
        m_textScale = m_text->getScale();
        addChild(m_text);
        paint();
        return true;
    }

    void slideTo(float x) {
        float const span = m_range.max - m_range.min;
        float next = m_range.min + span * std::clamp(x / m_trackWidth, 0.f, 1.f);
        if (m_range.step > 0.f) {
            next = m_range.min + std::round((next - m_range.min) / m_range.step) * m_range.step;
        }
        next = std::clamp(next, m_range.min, m_range.max);
        bool const didChange = next != m_value;
        m_value = next;
        paint();
        if (didChange && m_onChange) {
            m_onChange(m_value);
        }
    }

    void paint() {
        m_art->clear();
        float const span = std::max(m_range.max - m_range.min, 0.0001f);
        float const x = m_trackWidth * (m_value - m_range.min) / span;
        CCPoint const knob(std::clamp(x, 5.f, m_trackWidth - 5.f), 7.f);
        draw::roundedRect(m_art, CCRect(0.f, 5.f, m_trackWidth, 4.f), 2.f, veil(0.14f));
        draw::gradientRect(m_art, CCRect(0.f, 5.f, knob.x, 4.f), 2.f, accent(), accentEnd());
        if (m_isHeld) {
            draw::softGlow(m_art, CCRect(knob.x - 5.f, 2.f, 10.f, 10.f), 5.f, 5.f, accentEnd(), accentEnd(), 0.45f, 1.f);
        }
        draw::disc(m_art, knob, 5.f, fade(hex(0xFFFFFF), 1.f), fade(accentEnd(), 1.f), 1.f);
        // as many decimals as the step needs
        int const decimals = m_range.step >= 1.f && m_range.step == std::floor(m_range.step) ? 0 : (m_range.step >= 0.1f ? 1 : 2);
        m_text->setString(fmt::format("{:.{}f}{}", m_value, decimals, m_range.suffix).c_str());
        m_text->setScale(m_textScale);
        fitWidth(m_text, VALUE_WIDTH - 6.f);
    }
};

// ---------------------------------------------------------------- choice

// shows one of a few options and moves on to the next one when it is tapped
class Choice : public Pressable {
public:
    static Choice* create(float width, std::vector<std::string> options, Setting<std::string> setting,
        std::function<void(std::string const&)> onChange = {}) {
        auto* node = new Choice();
        if (!options.empty() && node->initChoice(width, std::move(options), std::move(setting), std::move(onChange))) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }

    std::string const& value() const { return m_options[m_index]; }

protected:
    std::vector<std::string> m_options;
    Setting<std::string> m_setting;
    std::function<void(std::string const&)> m_onChange;
    CCLabelBMFont* m_text = nullptr;
    float m_textScale = 1.f;
    size_t m_index = 0;

    bool initChoice(float width, std::vector<std::string> options, Setting<std::string> setting, std::function<void(std::string const&)> onChange) {
        if (!initPressable({ width, 20.f }, [this] {
                m_index = (m_index + 1) % m_options.size();
                m_setting.set(value());
                showValue();
                if (m_onChange) {
                    m_onChange(value());
                }
            })) {
            return false;
        }
        m_options = std::move(options);
        m_setting = std::move(setting);
        m_onChange = std::move(onChange);
        auto const found = std::find(m_options.begin(), m_options.end(), m_setting.get());
        m_index = found == m_options.end() ? 0 : static_cast<size_t>(found - m_options.begin());
        auto* back = draw::createNode();
        draw::roundedRect(back, CCRect(0.f, 0.f, width, 20.f), 7.f * style().corners, veil(0.08f), veil(0.16f * style().borders), 0.7f);
        addChild(back);
        if (auto* arrow = icon("chevron-down", 10.f, textSoft())) {
            arrow->setPosition({ width - 11.f, 10.f });
            addChild(arrow, 1);
        }
        m_text = label("", 8.5f, accent());
        m_text->setPosition({ (width - 12.f) * 0.5f, 10.f });
        m_textScale = m_text->getScale();
        addChild(m_text, 1);
        showValue();
        return true;
    }

    void showValue() {
        m_text->setString(value().c_str());
        m_text->setScale(m_textScale);
        fitWidth(m_text, getContentSize().width - 28.f);
    }
};

// ---------------------------------------------------------------- text field

namespace detail {
    // Geode 5 takes a width only, its height is fixed
    template <class Input = geode::TextInput>
    Input* createInput(CCSize const& size, std::string const& placeholder, std::string const& font) {
        if constexpr (requires { Input::create(size, placeholder, font); }) {
            return Input::create(size, placeholder, font);
        }
        else {
            return Input::create(size.width, placeholder, font);
        }
    }

    // Geode 5 keeps its own size and colors
    template <class Input>
    void styleInput(Input* input, float scale) {
        if constexpr (requires { input->setFontScale(scale); }) {
            auto const strong = textStrong();
            auto const faint = textFaint();
            input->setFontScale(scale);
            input->setPlaceholderScale(scale);
            input->setTextColor({ strong.r, strong.g, strong.b, 255 });
            input->setPlaceholderColor({ faint.r, faint.g, faint.b, 255 });
        }
    }
}

inline CCNode* textField(float width, std::string const& placeholder, Setting<std::string> setting,
    std::function<void(std::string const&)> onChange = {}, size_t maxLength = 32) {
    CCSize const size(width, 20.f);
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({ 0.5f, 0.5f });
    auto* back = draw::createNode();
    draw::roundedRect(back, CCRect(0.f, 0.f, size.width, size.height), 7.f * style().corners, veil(0.08f), veil(0.16f * style().borders), 0.7f);
    node->addChild(back);

    auto* input = detail::createInput(size, placeholder, detail::font(false));
    float const scale = label("", 8.5f, textStrong())->getScale();
    input->hideBG();
    detail::styleInput(input, scale);
    input->setMaxCharCount(maxLength);
    input->setString(setting.get());
    input->setCallback([setting = std::move(setting), onChange = std::move(onChange)](std::string const& text) {
        setting.set(text);
        if (onChange) {
            onChange(text);
        }
    });
    input->setPosition({ size.width * 0.5f, size.height * 0.5f });
    node->addChild(input, 1);
    return node;
}

}  // namespace afui
