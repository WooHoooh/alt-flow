// Afterflow UI - keys that people can change. MIT license, see LICENSE.
#pragma once

#include "widgets.hpp"

#include <Geode/utils/Keyboard.hpp>

namespace afui {

struct KeyAction {
    std::string name;  // what the settings page calls it
    Setting<geode::Keybind> setting;
    std::function<void()> onPress;
};

inline std::vector<KeyAction>& keyActions() {
    static std::vector<KeyAction> actions;
    return actions;
}

// what a key field says while it waits for a key, and when it has none
struct KeyTexts {
    std::string waiting = "press a key...";
    std::string none = "not set";
};

inline KeyTexts& keyTexts() {
    static KeyTexts texts;
    return texts;
}

namespace detail {
    inline bool& isCapturingKey() {
        static bool isCapturing = false;
        return isCapturing;
    }

    inline bool& isTyping() {
        static bool isTyping = false;
        return isTyping;
    }

    // Geode 5 does not tell when a text field is in use
    template <class Input>
    void listenForTyping() {
        if constexpr (requires { typename Input::FocusEvent; }) {
            typename Input::FocusEvent().listen([](Input*, auto focus) {
                isTyping() = focus == decltype(focus)::Focused;
            }).leak();
        }
    }

    inline void listenForKeys() {
        static bool isListening = false;
        if (isListening) {
            return;
        }
        isListening = true;
        listenForTyping<geode::TextInput>();
        geode::KeyboardInputEvent().listen([](geode::KeyboardInputData& data) {
            if (data.action != geode::KeyboardInputData::Action::Press || isCapturingKey() || isTyping()) {
                return false;
            }
            geode::Keybind const pressed(data.key, data.modifiers);
            for (auto const& action : keyActions()) {
                auto const wanted = action.setting.get();
                if (wanted.key != KEY_None && wanted == pressed) {
                    if (action.onPress) {
                        action.onPress();
                    }
                    return true;  // the game does not see the key
                }
            }
            return false;
        }).leak();
    }

    inline std::string keyText(geode::Keybind const& keybind) {
        return keybind.key == KEY_None ? keyTexts().none : geode::utils::string::toLower(keybind.toString());
    }
}

// runs something when a key is pressed anywhere in the game. call it once while your mod loads.
// the key is saved, and Page::keybind or settingsPage lets people change it
inline void bindKey(std::string const& id, std::string const& name, geode::Keybind initial, std::function<void()> onPress) {
    detail::listenForKeys();
    keyActions().push_back({ name, { id, initial }, std::move(onPress) });
}

// a field that takes the next key: tap it, then press one. escape cancels, backspace clears
class KeyField : public Pressable {
public:
    static KeyField* create(float width, Setting<geode::Keybind> setting, std::function<void(geode::Keybind const&)> onChange = {}) {
        auto* node = new KeyField();
        node->m_onChange = std::move(onChange);
        if (node->initKeyField(width, std::move(setting))) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }

    void onExit() override {
        stopCapture();
        Pressable::onExit();
    }

    void update(float dt) override {
        if (m_isCapturing) {
            m_time += dt;
            paint();
        }
    }

protected:
    Setting<geode::Keybind> m_setting;
    std::function<void(geode::Keybind const&)> m_onChange;
    CCDrawNode* m_art = nullptr;
    CCLabelBMFont* m_text = nullptr;
    float m_textScale = 1.f;
    float m_time = 0.f;
    bool m_isCapturing = false;

    bool initKeyField(float width, Setting<geode::Keybind> setting) {
        if (!initPressable({ width, 20.f }, [this] {
                if (m_isCapturing) {
                    stopCapture();
                }
                else if (!detail::isCapturingKey()) {
                    m_isCapturing = detail::isCapturingKey() = true;
                    m_time = 0.f;
                    showKey();
                }
            })) {
            return false;
        }
        m_setting = std::move(setting);
        m_art = draw::createNode();
        addChild(m_art);
        if (auto* picture = icon("keyboard", 11.f, accent())) {
            picture->setPosition({ 13.f, 10.f });
            addChild(picture, 1);
        }
        m_text = label("", 8.5f, accent());
        m_text->setPosition({ (width + 16.f) * 0.5f, 10.f });
        m_textScale = m_text->getScale();
        addChild(m_text, 1);
        showKey();
        scheduleUpdate();
        addEventListener(geode::KeyboardInputEvent(), [this](geode::KeyboardInputData& data) { return takeKey(data); }, -10000);
        return true;
    }

    bool takeKey(geode::KeyboardInputData const& data) {
        if (!m_isCapturing) {
            return false;
        }
        bool const isModifier = data.key == KEY_Shift || data.key == KEY_Control || data.key == KEY_Alt
            || (data.key >= KEY_LeftShift && static_cast<int>(data.key) <= 0xA5);
        if (data.action != geode::KeyboardInputData::Action::Press || data.key == KEY_None || data.key == KEY_Unknown || isModifier) {
            return true;
        }
        if (data.key == KEY_Backspace || data.key == KEY_Delete) {
            change({});
        }
        else if (data.key != KEY_Escape) {
            change({ data.key, data.modifiers });
        }
        stopCapture();
        return true;
    }

    void change(geode::Keybind const& keybind) {
        m_setting.set(keybind);
        // without a key in the save file the field itself remembers what it shows
        m_setting.initial = m_setting.key.empty() ? keybind : m_setting.initial;
        if (m_onChange) {
            m_onChange(keybind);
        }
    }

    void stopCapture() {
        if (m_isCapturing) {
            m_isCapturing = detail::isCapturingKey() = false;
            showKey();
        }
    }

    void showKey() {
        m_text->setString((m_isCapturing ? keyTexts().waiting : detail::keyText(m_setting.get())).c_str());
        m_text->setScale(m_textScale);
        fitWidth(m_text, getContentSize().width - 28.f);
        paint();
    }

    void paint() {
        m_art->clear();
        auto const size = getContentSize();
        float const pulse = m_isCapturing ? 0.65f + 0.3f * std::sin(m_time * 6.f) : 0.35f;
        draw::roundedRect(m_art, CCRect(0.f, 0.f, size.width, size.height), 7.f * style().corners, fade(accent(), m_isCapturing ? 0.18f : 0.09f), fade(accent(), pulse), 0.7f);
    }
};

}  // namespace afui
