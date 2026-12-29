// Afterflow UI - the panel with its sidebar, dialogs and toasts. MIT license, see LICENSE.
#pragma once

#include "keys.hpp"
#include "widgets.hpp"

#include <Geode/ui/ColorPickPopup.hpp>
#include <Geode/ui/Popup.hpp>

#include <memory>
#include <sstream>

namespace afui {

namespace detail {
    // the body of a panel or a dialog: shadow, glow, surface, sheen and rim
    inline CCNode* shell(CCSize const& size, float radius) {
        CCRect const rect(0.f, 0.f, size.width, size.height);
        radius *= style().corners;
        auto* node = draw::createNode();
        auto const black = hex(0x000000);
        draw::softGlow(node, CCRect(0.f, -3.f, size.width, size.height), radius, 18.f, black, black, 0.45f, 6.f);
        draw::softGlow(node, rect, radius, 12.f + 12.f * style().glow, accent(), accentEnd(), (theme().gradient ? 0.75f : 0.45f) * std::min(style().glow, 1.3f), 5.f);
        draw::roundedRect(node, rect, radius, fade(theme().surface, 0.985f));
        // the colors of the theme wash over the whole surface
        draw::gradientRect(node, rect, radius, accent(), accentEnd(), (theme().gradient ? 0.17f : 0.07f) * style().tint);
        draw::Mesh sheen;
        draw::addFill(sheen, rect, radius, [&](CCPoint const& point) {
            return fade(hex(0xFFFFFF), 0.04f * std::clamp(point.y / size.height, 0.f, 1.f));
        });
        draw::addMesh(node, sheen);
        draw::gradientBorder(node, rect, radius, 1.f, accent(), accentEnd(), std::min(0.75f * style().borders, 1.f));
        return node;
    }

    inline std::vector<std::string> wrap(std::string const& text, float size, float maxWidth) {
        std::vector<std::string> lines;
        auto* ruler = label("", size, textSoft());
        std::istringstream paragraphs(text);
        std::string paragraph;
        while (std::getline(paragraphs, paragraph)) {
            std::istringstream words(paragraph);
            std::string word;
            std::string line;
            while (words >> word) {
                auto const longer = line.empty() ? word : line + " " + word;
                ruler->setString(longer.c_str());
                if (!line.empty() && ruler->getContentSize().width * ruler->getScale() > maxWidth) {
                    lines.push_back(line);
                    line = word;
                }
                else {
                    line = longer;
                }
            }
            lines.push_back(line);
        }
        return lines;
    }

    // a tap inside a scrolling page must also reach the scroll layer, or a drag that starts on a
    // button would not scroll
    template <class Button = geode::Button>
    void shareTouches(CCNode* node) {
        if (auto* button = geode::cast::typeinfo_cast<Button*>(node)) {
            // Geode 5 has no such options: there a drag has to start next to a button
            if constexpr (requires { button->setDragCancelDistance(6.f); }) {
                button->setSwallowTouches(false);
                button->setDragCancelDistance(6.f);
            }
        }
        for (auto* child : geode::cocos::CCArrayExt<CCNode*>(node->getChildren())) {
            shareTouches<Button>(child);
        }
    }

    // Geode 6 has functions for these, Geode 5 does not
    template <class Scroll>
    float scrollFromTop(Scroll* scroll) {
        if constexpr (requires { scroll->getScrollFromTop(); }) {
            return scroll->getScrollFromTop();
        }
        else {
            auto* content = scroll->m_contentLayer;
            return content->getPositionY() - (scroll->getContentSize().height - content->getContentSize().height);
        }
    }

    template <class Scroll>
    void scrollToFromTop(Scroll* scroll, float offset) {
        if constexpr (requires { scroll->scrollToFromTop(offset); }) {
            scroll->scrollToFromTop(offset);
        }
        else {
            auto* content = scroll->m_contentLayer;
            float const top = std::min(scroll->getContentSize().height - content->getContentSize().height, 0.f);
            content->setPositionY(std::clamp(top + offset, top, 0.f));
        }
    }
}

// ---------------------------------------------------------------- page

// one tab of a panel. rows are stacked from top to bottom, and a page that gets too long scrolls
class Page {
public:
    Page(std::string name, std::string iconName, float width)
        : m_name(std::move(name)), m_icon(std::move(iconName)), m_width(width), m_rows(CCNode::create()) {}

    float width() const { return m_width; }

    // a small caption above a group of rows
    Page& heading(std::string const& text) {
        auto* node = label(text, 8.f, textFaint(), true);
        node->setAnchorPoint({ 0.f, 0.5f });
        place(node, 14.f, { 2.f, 6.f });
        return *this;
    }

    // a paragraph, wrapped to the page
    Page& text(std::string const& text) {
        for (auto const& line : detail::wrap(text, 8.f, m_width - 4.f)) {
            auto* node = label(line, 8.f, textSoft());
            node->setAnchorPoint({ 0.f, 0.5f });
            place(node, 12.f, { 2.f, 6.f }, 0.f);
        }
        m_height += GAP;
        return *this;
    }

    Page& toggle(std::string const& name, std::string const& key, bool initial, std::function<void(bool)> onChange = {}) {
        Setting<bool> const setting{ key, initial };
        remember(setting);
        return row(name, Toggle::create(setting, std::move(onChange)));
    }

    Page& slider(std::string const& name, std::string const& key, float initial, Range range, std::function<void(float)> onChange = {},
        std::function<void(float)> onRelease = {}) {
        Setting<double> const setting{ key, initial };
        remember(setting);
        return row(name, Slider::create(cellWidth() * 0.6f, std::move(range), setting, std::move(onChange), std::move(onRelease)));
    }

    // the first option is the initial one
    Page& choice(std::string const& name, std::string const& key, std::vector<std::string> options,
        std::function<void(std::string const&)> onChange = {}) {
        if (options.empty()) {
            return *this;
        }
        Setting<std::string> const setting{ key, options.front() };
        remember(setting);
        return row(name, Choice::create(cellWidth() * 0.5f, std::move(options), setting, std::move(onChange)));
    }

    Page& input(std::string const& name, std::string const& key, std::string const& placeholder,
        std::function<void(std::string const&)> onChange = {}, size_t maxLength = 32) {
        Setting<std::string> const setting{ key, "" };
        remember(setting);
        return row(name, textField(cellWidth() * 0.56f, placeholder, setting, std::move(onChange), maxLength));
    }

    // a swatch that opens the color picker of Geode
    Page& color(std::string const& name, ccColor3B initial, std::function<void(ccColor3B)> onPick) {
        auto* swatch = Pressable::create({ 34.f, 16.f }, [initial, onPick = std::move(onPick)] {
            auto* popup = geode::ColorPickPopup::create(initial);
            popup->setCallback([onPick](ccColor4B const& picked) { onPick({ picked.r, picked.g, picked.b }); });
            popup->show();
        });
        auto* art = draw::createNode();
        draw::roundedRect(art, CCRect(0.f, 0.f, 34.f, 16.f), 5.f * style().corners, fade(initial, 1.f), veil(0.4f), 0.8f);
        swatch->addChild(art);
        return row(name, swatch);
    }

    // the key of an action that was made with bindKey
    Page& keybind(std::string const& id) {
        for (auto const& action : keyActions()) {
            if (action.setting.key == id) {
                remember(action.setting);
                return row(action.name, KeyField::create(cellWidth() * 0.46f, action.setting));
            }
        }
        return *this;
    }

    struct Action {
        std::string text;
        std::function<void()> onTap;
        std::string icon = "";
        ButtonStyle style = ButtonStyle::Plain;
    };

    // one to four buttons that share a line
    Page& buttons(std::vector<Action> actions) {
        if (actions.empty()) {
            return *this;
        }
        auto* line = CCNode::create();
        float const count = static_cast<float>(actions.size());
        float const each = (m_width - GAP * (count - 1.f)) / count;
        float x = each * 0.5f;
        for (auto& action : actions) {
            auto* node = button(action.text, { each, 24.f }, std::move(action.onTap), action.style, action.icon);
            node->setPosition({ x, 12.f });
            line->addChild(node);
            x += each + GAP;
        }
        place(line, 24.f, { 0.f, 0.f });
        return *this;
    }

    // a card with a name on the left and any node of yours on the right
    Page& row(std::string const& name, CCNode* control) {
        float const height = style().rowHeight;
        float const radius = std::min(8.f * style().corners, height * 0.5f);
        float const cell = cellWidth();
        auto* card = CCNode::create();
        auto* back = draw::createNode();
        CCRect const area(0.f, 0.f, cell, height);
        draw::roundedRect(back, area, radius, veil(0.05f), veil(0.1f * style().borders), 0.7f);
        draw::gradientRect(back, area, radius, accent(), accentEnd(), 0.09f * style().tint);
        card->addChild(back);
        float room = cell - 20.f;
        if (control) {
            auto const size = control->getContentSize();
            auto const anchor = control->getAnchorPoint();
            float const width = size.width * control->getScale();
            control->setPosition({ cell - 10.f - width * (1.f - anchor.x), height * 0.5f + size.height * control->getScale() * (anchor.y - 0.5f) });
            card->addChild(control, 1);
            room -= width + 8.f;
        }
        auto* text = label(name, 9.f, textStrong());
        text->setAnchorPoint({ 0.f, 0.5f });
        text->setPosition({ 10.f, height * 0.5f });
        fitWidth(text, room);
        card->addChild(text, 1);
        placeCell(card, height);
        return *this;
    }

    // how many cards share a line from here on
    Page& columns(int count) {
        endLine();
        m_columns = std::max(count, 1);
        return *this;
    }

    // anything else. the node is placed by its lower left corner
    Page& custom(CCNode* node, float height) {
        node->setAnchorPoint({ 0.f, 0.f });
        place(node, height, { 0.f, 0.f });
        return *this;
    }

    // something extra for the reset button, for values that have no row of their own
    Page& onReset(std::function<void()> reset) {
        m_resets.push_back(std::move(reset));
        return *this;
    }

private:
    friend class Panel;
    float const GAP = style().rowHeight >= 28.f ? 7.f : 5.f;
    int m_columns = 1;
    int m_column = 0;
    float m_lineHeight = 0.f;

    std::string m_name;
    std::string m_icon;
    float m_width;
    float m_height = 0.f;
    geode::Ref<CCNode> m_rows;
    geode::Ref<CCNode> m_view;
    std::vector<std::function<void()>> m_resets;

    template <class T>
    void remember(Setting<T> const& setting) {
        m_resets.push_back([setting] { setting.reset(); });
    }

    float cellWidth() const { return (m_width - GAP * static_cast<float>(m_columns - 1)) / static_cast<float>(m_columns); }

    void placeCell(CCNode* node, float height) {
        node->setPosition({ static_cast<float>(m_column) * (cellWidth() + GAP), -m_height - height });
        m_rows->addChild(node);
        m_lineHeight = std::max(m_lineHeight, height);
        if (++m_column >= m_columns) {
            endLine();
        }
    }

    void endLine() {
        if (m_column > 0) {
            m_height += m_lineHeight + GAP;
            m_column = 0;
            m_lineHeight = 0.f;
        }
    }

    void place(CCNode* node, float height, CCPoint const& offset, float gap = -1.f) {
        endLine();
        gap = gap < 0.f ? GAP : gap;
        node->setPosition({ offset.x, -m_height - height + offset.y });
        m_rows->addChild(node);
        m_height += height + gap;
    }

    // puts the rows into a view of this height, which scrolls when they do not fit
    CCNode* finish(float viewHeight) {
        // room for the soft edges at the sides, a scroll layer cuts everything outside of it
        constexpr float BLEED = 3.f;
        endLine();
        float const height = m_height + BLEED * 2.f;
        // the rows were stacked downwards from zero. a scroll layer hides children that are out of
        // view and goes by their size, so the stack has to have one
        m_rows->setContentSize({ m_width, m_height });
        for (auto* row : geode::cocos::CCArrayExt<CCNode*>(m_rows->getChildren())) {
            row->setPositionY(row->getPositionY() + m_height);
        }
        if (height <= viewHeight) {
            m_view = CCNode::create();
            m_rows->setPosition({ BLEED, viewHeight - BLEED - m_height });
            m_view->addChild(m_rows);
        }
        else {
            auto* scroll = geode::ScrollLayer::create(CCSize(m_width + BLEED * 2.f, viewHeight));
            scroll->m_contentLayer->setContentSize({ m_width + BLEED * 2.f, height });
            m_rows->setPosition({ BLEED, BLEED });
            detail::shareTouches(m_rows);
            scroll->m_contentLayer->addChild(m_rows);
            scroll->scrollToTop();
            m_view = scroll;
        }
        // a scroll layer sits on its center by default, a page is placed by its corner
        m_view->ignoreAnchorPointForPosition(false);
        m_view->setAnchorPoint({ 0.f, 0.f });
        return m_view;
    }
};

// ---------------------------------------------------------------- popup base

inline constexpr char const* SCALE_KEY = "afui-scale";

// opens with a small spring and closes with a quick fade, like the menu of Afterflow
class PopIn : public geode::Popup {
protected:
    CCNode* m_root = nullptr;  // everything goes in here
    Spring m_pop{ 1.f, 0.f };
    float m_rootScale = 1.f;
    bool m_isClosing = false;

    bool initPopIn(CCSize const& size, bool isScalable) {
        if (!geode::Popup::init(size)) {
            return false;
        }
        m_noElasticity = true;  // the motion of the game itself is not used
        m_bgSprite->setVisible(false);
        m_closeBtn->setVisible(false);
        m_closeBtn->setEnabled(false);
        m_root = CCNode::create();
        m_root->setContentSize(size);
        m_root->setAnchorPoint({ 0.5f, 0.5f });
        m_root->setPosition({ size.width * 0.5f, size.height * 0.5f });
        m_mainLayer->addChild(m_root, 1);
        if (isScalable) {
            applyPanelScale(static_cast<float>(geode::Mod::get()->getSavedValue<double>(SCALE_KEY, 100.0)) / 100.f);
        }
        schedule(schedule_selector(PopIn::tick));
        return true;
    }

    // never larger than the screen
    void applyPanelScale(float wanted) {
        auto const screen = CCDirector::get()->getWinSize();
        m_rootScale = std::min({ wanted, (screen.width - 10.f) / m_size.width, (screen.height - 10.f) / m_size.height });
        m_root->setScale(m_rootScale * m_pop.value);
    }

    void open() {
        show();
        if (!hasAnimations()) {
            return;
        }
        int const shade = getOpacity();
        setOpacity(0);
        runAction(CCFadeTo::create(0.16f, static_cast<GLubyte>(std::clamp(shade, 110, 160))));
        m_pop = { 0.88f, 0.f };
        m_root->setScale(m_rootScale * m_pop.value);
        auto const home = m_root->getPosition();
        m_root->setPosition({ home.x, home.y - 6.f });
        m_root->runAction(CCEaseBackOut::create(CCMoveTo::create(0.34f, home)));
    }

    void onClose(CCObject* sender) override {
        if (m_isClosing) {
            return;
        }
        m_isClosing = true;
        if (!hasAnimations()) {
            geode::Popup::onClose(sender);
            return;
        }
        runAction(CCFadeTo::create(0.12f, 0));
        m_root->stopAllActions();
        m_root->runAction(CCSequence::create(
            CCEaseIn::create(CCScaleTo::create(0.12f, m_rootScale * 0.94f), 1.5f),
            geode::cocos::CallFuncExt::create([this] { geode::Popup::onClose(nullptr); }),
            nullptr
        ));
    }

    virtual void animate(float) {}

private:
    void tick(float dt) {
        if (m_isClosing) {
            return;
        }
        if (m_pop.step(1.f, 300.f, 23.f, dt, 0.015f, 0.0004f)) {
            m_root->setScale(m_rootScale * m_pop.value);
        }
        animate(dt);
    }
};

// ---------------------------------------------------------------- dialog

// a message with one button, or two when there is something to confirm
class Dialog : public PopIn {
public:
    static Dialog* open(std::string const& title, std::string const& text, std::string const& closeText = "ok",
        std::string const& actionText = "", std::function<void()> onAction = {}, ButtonStyle actionStyle = ButtonStyle::Filled) {
        auto* dialog = new Dialog();
        if (!dialog->initDialog(title, text, closeText, actionText, std::move(onAction), actionStyle)) {
            delete dialog;
            return nullptr;
        }
        dialog->autorelease();
        dialog->PopIn::open();
        return dialog;
    }

protected:
    bool initDialog(std::string const& title, std::string const& text, std::string const& closeText, std::string const& actionText,
        std::function<void()> onAction, ButtonStyle actionStyle) {
        constexpr float WIDTH = 270.f;
        constexpr float LINE = 14.f;
        auto const lines = detail::wrap(text, 9.f, WIDTH - 40.f);
        float const height = 92.f + LINE * static_cast<float>(lines.size());
        if (!initPopIn({ WIDTH, height }, false)) {
            return false;
        }
        m_root->addChild(detail::shell(m_size, 11.f));
        auto* heading = label(title, 12.f, accent(), true);
        heading->setPosition({ WIDTH * 0.5f, height - 24.f });
        fitWidth(heading, WIDTH - 40.f);
        m_root->addChild(heading, 1);
        float y = height - 48.f;
        for (auto const& line : lines) {
            auto* node = label(line, 9.f, textSoft());
            node->setPosition({ WIDTH * 0.5f, y });
            m_root->addChild(node, 1);
            y -= LINE;
        }
        bool const hasAction = !actionText.empty();
        CCSize const size(hasAction ? 110.f : 120.f, 26.f);
        auto* close = button(closeText, size, [this] { onClose(nullptr); }, hasAction ? ButtonStyle::Plain : ButtonStyle::Filled);
        close->setPosition({ WIDTH * 0.5f - (hasAction ? 60.f : 0.f), 28.f });
        m_root->addChild(close, 2);
        if (hasAction) {
            auto* action = button(actionText, size, [this, onAction = std::move(onAction)] {
                if (m_isClosing) {
                    return;
                }
                // without animations closing deletes the dialog together with this function
                auto const run = onAction;
                onClose(nullptr);
                if (run) {
                    run();
                }
            }, actionStyle);
            action->setPosition({ WIDTH * 0.5f + 60.f, 28.f });
            m_root->addChild(action, 2);
        }
        return true;
    }
};

// ---------------------------------------------------------------- panel

struct PanelOptions {
    std::string title;
    std::string logo = "";     // a sprite file. without one the first letter of the title is shown
    std::string status = "";   // a short text with a dot in the header, such as "enabled"
    CCSize size = CCSize(430.f, 282.f);
    bool showVersion = true;   // the version of your mod, next to the title
    std::function<void()> onClose = {};  // runs when the panel starts to close
};

class Panel : public PopIn {
public:
    // the builder adds the pages. it runs again on every rebuild(), so read your values inside of it
    using Builder = std::function<void(Panel&)>;

    static Panel* open(PanelOptions options, Builder builder) {
        auto* panel = new Panel();
        if (!panel->initPanel(std::move(options), std::move(builder))) {
            delete panel;
            return nullptr;
        }
        panel->autorelease();
        panel->PopIn::open();
        return panel;
    }

    // for a key: opens the panel, or closes it when it is open already
    static void toggle(PanelOptions options, Builder builder) {
        if (current()) {
            current()->close();
        }
        else {
            open(std::move(options), std::move(builder));
        }
    }

    // the panel that is open right now, or null
    static Panel*& current() {
        static Panel* panel = nullptr;
        return panel;
    }

    void close() { onClose(nullptr); }

    void onEnter() override {
        PopIn::onEnter();
        current() = this;
    }

    void onExit() override {
        if (current() == this) {
            current() = nullptr;
        }
        PopIn::onExit();
    }

    Page& page(std::string const& name, std::string const& iconName) {
        return *m_pages.emplace_back(std::make_unique<Page>(name, iconName, m_size.width - RAIL - PADDING));
    }

    // builds everything again, for example after the theme has changed. it waits for the next frame,
    // so it is safe to call from a button that is part of the panel
    void rebuild() {
        geode::Loader::get()->queueInMainThread([self = geode::Ref(this)] {
            if (self->getParent() && !self->m_isClosing) {
                self->build();
            }
        });
    }

    // changes the text in the header right away, without a rebuild
    void setStatus(std::string status) {
        m_options.status = std::move(status);
        addStatus();
    }

    // in percent. settingsPage has a slider for it
    void setPanelScale(float percent) { applyPanelScale(percent / 100.f); }

    // puts every setting on every page back to its initial value
    void resetSettings() {
        for (auto const& page : m_pages) {
            for (auto const& reset : page->m_resets) {
                reset();
            }
        }
        reloadStyle();
        applyPanelScale(static_cast<float>(geode::Mod::get()->getSavedValue<double>(SCALE_KEY, 100.0)) / 100.f);
        rebuild();
    }

    void showPage(size_t index) {
        if (index >= m_pages.size() || m_isClosing) {
            return;
        }
        // only the open page is part of the scene, so hidden ones can not take touches
        for (auto const& page : m_pages) {
            if (page->m_view && page->m_view->getParent()) {
                page->m_view->stopAllActions();
                page->m_view->removeFromParentAndCleanup(false);
            }
        }
        bool const isSwitch = index != m_active;
        float const from = index > m_active ? -4.f : 4.f;
        m_active = index;
        CCPoint const home(contentLeft() - 3.f, PADDING - 3.f);
        auto* view = m_pages[index]->m_view.data();
        view->setPosition(home);
        m_root->addChild(view, 2);

        // the caption reads the page that is open and slides in from the side it came from
        CCPoint const captionHome(contentLeft() + 10.f, captionY());
        m_caption->setString(m_pages[index]->m_name.c_str());
        m_caption->stopAllActions();
        m_caption->setPosition(captionHome);
        m_caption->setOpacity(255);
        if (isSwitch && hasAnimations()) {
            view->setPosition({ home.x, home.y + from });
            view->runAction(CCEaseOut::create(CCMoveTo::create(0.18f, home), 2.f));
            m_caption->setPosition({ captionHome.x, captionHome.y + from });
            m_caption->setOpacity(120);
            m_caption->runAction(CCSpawn::createWithTwoActions(
                CCEaseOut::create(CCMoveTo::create(0.18f, captionHome), 2.f), CCFadeTo::create(0.16f, 255)
            ));
        }
        paintTabs();
    }

protected:
    // the proportions of Afterflow's panel
    static constexpr float RAIL = 72.f;
    static constexpr float TAB_WIDTH = 50.f;
    static constexpr float RAIL_INSET = 34.f;
    static constexpr float HEADER = 62.f;
    static constexpr float PADDING = 14.f;

    PanelOptions m_options;
    Builder m_builder;
    CCDrawNode* m_tabHighlight = nullptr;
    CCDrawNode* m_snow = nullptr;
    CCNode* m_status = nullptr;
    float m_time = 0.f;
    CCLabelBMFont* m_caption = nullptr;
    std::vector<std::unique_ptr<Page>> m_pages;
    struct Tab {
        CCSprite* picture;
        CCLabelBMFont* name;
    };
    std::vector<Tab> m_tabs;
    size_t m_active = 0;
    Spring m_highlight{ -1.f, 0.f };

    // the sidebar can sit on either side
    float contentLeft() const { return style().isSidebarRight ? PADDING + 2.f : RAIL; }
    float contentRight() const { return contentLeft() + m_size.width - RAIL - PADDING; }
    float railCenter() const { return style().isSidebarRight ? m_size.width - RAIL_INSET : RAIL_INSET; }

    float headerY() const { return m_size.height - 23.f; }
    float captionY() const { return m_size.height - 49.f; }

    bool initPanel(PanelOptions options, Builder builder) {
        if (!initPopIn(options.size, true)) {
            return false;
        }
        m_options = std::move(options);
        m_builder = std::move(builder);
        build();
        return true;
    }

    void onClose(CCObject* sender) override {
        if (!m_isClosing && m_options.onClose) {
            m_options.onClose();
        }
        (void)geode::Mod::get()->saveData();
        PopIn::onClose(sender);
    }

    float tabHeight() const {
        float const room = m_size.height - 48.f - 8.f;
        return std::min(45.f, room / static_cast<float>(std::max<size_t>(m_pages.size(), 1)));
    }

    float tabCenter(size_t index) const { return m_size.height - 48.f - tabHeight() * (static_cast<float>(index) + 0.5f); }

    void build() {
        // a rebuild keeps the place in a page that scrolls
        float scrolled = 0.f;
        if (m_active < m_pages.size()) {
            if (auto* scroll = geode::cast::typeinfo_cast<geode::ScrollLayer*>(m_pages[m_active]->m_view.data())) {
                scrolled = detail::scrollFromTop(scroll);
            }
        }
        m_root->removeAllChildrenWithCleanup(true);
        m_pages.clear();
        m_tabs.clear();
        m_root->addChild(detail::shell(m_size, 11.f), 0);
        m_status = nullptr;
        m_snow = nullptr;
        if (theme().snow) {
            m_snow = draw::createNode();
            m_root->addChild(m_snow, 1);
        }
        addLogo({ railCenter(), headerY() }, 29.f);
        addTitle();

        auto* close = button("", { 22.f, 22.f }, [this] { onClose(nullptr); }, ButtonStyle::Plain, "x");
        close->setPosition({ contentRight() - 11.f, headerY() });
        m_root->addChild(close, 3);
        addStatus();

        auto* tick = draw::createNode();
        draw::gradientRect(tick, CCRect(contentLeft(), captionY() - 5.5f, 2.f, 11.f), 1.f, accent(), accentEnd());
        m_root->addChild(tick, 1);
        m_caption = label("", 8.f, textFaint(), true);
        m_caption->setAnchorPoint({ 0.f, 0.5f });
        m_root->addChild(m_caption, 1);

        if (m_builder) {
            m_builder(*this);
        }
        for (auto const& page : m_pages) {
            page->finish(m_size.height - HEADER - PADDING + 6.f);
        }
        buildTabs();
        m_active = std::min(m_active, m_pages.empty() ? size_t{ 0 } : m_pages.size() - 1);
        showPage(m_active);
        if (scrolled > 0.f && m_active < m_pages.size()) {
            if (auto* scroll = geode::cast::typeinfo_cast<geode::ScrollLayer*>(m_pages[m_active]->m_view.data())) {
                detail::scrollToFromTop(scroll, scrolled);
            }
        }
    }

    // the title runs from the first to the second color of the theme, letter by letter
    void addTitle() {
        auto* title = CCNode::create();
        float x = 0.f;
        size_t const count = m_options.title.size();
        for (size_t index = 0; index < count; ++index) {
            float const t = count > 1 ? static_cast<float>(index) / static_cast<float>(count - 1) : 0.f;
            std::string const letter = m_options.title.substr(index, 1);
            if (letter == " ") {
                x += 4.f;
                continue;
            }
            auto const color = mix(theme().primary, theme().secondary, t);
            auto* glyph = label(letter, 14.f, color, true);
            float const width = glyph->getContentSize().width * glyph->getScale();
            glyph->setPosition({ x + width * 0.5f, 0.f });
            title->addChild(glyph, 1);
            auto* glow = label(letter, 15.f, color, true);
            glow->setPosition(glyph->getPosition());
            glow->setOpacity(40);
            title->addChild(glow, 0);
            x += width;
        }
        float const scale = std::min(1.f, (m_size.width - RAIL - 150.f) / std::max(x, 1.f));
        title->setScale(scale);
        title->setPosition({ contentLeft(), headerY() });
        m_root->addChild(title, 1);
        if (m_options.showVersion) {
            auto* version = label(geode::Mod::get()->getVersion().toVString(), 8.f, textSoft(), true);
            version->setAnchorPoint({ 0.f, 0.5f });
            version->setPosition({ contentLeft() + x * scale + 5.f, headerY() - 2.f });
            m_root->addChild(version, 1);
        }
    }

    void addStatus() {
        if (m_status) {
            m_status->removeFromParent();
            m_status = nullptr;
        }
        if (m_options.status.empty()) {
            return;
        }
        m_status = CCNode::create();
        m_root->addChild(m_status, 1);
        auto* text = label(m_options.status, 8.5f, accentEnd());
        float const width = std::min(text->getContentSize().width * text->getScale(), 90.f) + 22.f;
        fitWidth(text, 90.f);
        float const right = contentRight() - 22.f - 8.f;
        auto* pill = draw::createNode();
        draw::roundedRect(pill, CCRect(right - width, headerY() - 9.f, width, 18.f), 9.f, veil(0.05f), veil(0.12f), 0.7f);
        CCPoint const dot(right - width + 9.f, headerY());
        draw::softGlow(pill, CCRect(dot.x - 2.f, dot.y - 2.f, 4.f, 4.f), 2.f, 3.f, accentEnd(), accentEnd(), 0.5f, 1.f);
        draw::disc(pill, dot, 2.2f, fade(accentEnd(), 1.f));
        m_status->addChild(pill, 1);
        text->setAnchorPoint({ 0.f, 0.5f });
        text->setPosition({ right - width + 15.f, headerY() });
        m_status->addChild(text, 2);
    }

    void addLogo(CCPoint const& center, float size) {
        CCRect const rect(center.x - size * 0.5f, center.y - size * 0.5f, size, size);
        auto* glow = draw::createNode();
        draw::softGlow(glow, rect, size * 0.2f, size * 0.36f, accent(), accentEnd(), 0.42f, 3.f);
        m_root->addChild(glow, 1);
        if (auto* logo = m_options.logo.empty() ? nullptr : CCSprite::create(m_options.logo.c_str())) {
            logo->setScale(size / std::max(logo->getContentSize().width, 1.f));
            logo->setPosition(center);
            m_root->addChild(logo, 2);
            return;
        }
        // the dark tile with a bright rim that Afterflow's logo has
        draw::roundedRect(glow, rect, size * 0.2f, fade(mix(theme().surface, hex(0x000000), 0.45f), 1.f));
        draw::gradientBorder(glow, rect, size * 0.2f, 1.f, accent(), accentEnd());
        auto* letter = label(m_options.title.substr(0, 1), size * 0.5f, accent(), true);
        letter->setPosition(center);
        m_root->addChild(letter, 2);
    }

    void buildTabs() {
        m_tabHighlight = draw::createNode();
        m_root->addChild(m_tabHighlight, 1);
        float const height = tabHeight();
        for (size_t index = 0; index < m_pages.size(); ++index) {
            auto* tab = Pressable::create({ TAB_WIDTH, height - 5.f }, [this, index] { showPage(index); });
            auto const size = tab->getContentSize();
            auto* picture = icon(m_pages[index]->m_icon, 14.f, textFaint());
            auto* name = label(m_pages[index]->m_name, 7.5f, textFaint(), true);
            fitWidth(name, size.width - 6.f);
            if (picture) {
                picture->setPosition({ size.width * 0.5f, size.height * 0.66f });
                tab->addChild(picture, 1);
            }
            name->setPosition({ size.width * 0.5f, picture ? size.height * 0.25f : size.height * 0.5f });
            tab->addChild(name, 1);
            tab->setPosition({ railCenter(), tabCenter(index) });
            m_root->addChild(tab, 2);
            m_tabs.push_back({ picture, name });
        }
    }

    void paintTabs() {
        for (size_t index = 0; index < m_tabs.size(); ++index) {
            auto const color = index == m_active ? accent() : textFaint();
            if (m_tabs[index].picture) {
                m_tabs[index].picture->setColor(color);
            }
            m_tabs[index].name->setColor(color);
        }
        if (m_highlight.value < 0.f) {
            m_highlight.value = tabCenter(m_active);
        }
        paintHighlight();
    }

    void paintHighlight() {
        m_tabHighlight->clear();
        if (m_tabs.empty()) {
            return;
        }
        // it stretches along the way while it moves fast, like a drop
        float const stretch = std::min(std::abs(m_highlight.velocity) * 0.006f, 2.5f);
        float const height = tabHeight() - 5.f + stretch;
        float const width = TAB_WIDTH - stretch * 0.7f;
        CCRect const rect(railCenter() - width * 0.5f, m_highlight.value - height * 0.5f, width, height);
        draw::gradientRect(m_tabHighlight, rect, 9.f * style().corners, accent(), accentEnd(), 0.32f);
        draw::gradientBorder(m_tabHighlight, rect, 9.f * style().corners, 0.8f, accent(), accentEnd(), std::min(0.85f * style().borders, 1.f));
    }

    void animate(float dt) override {
        if (!m_pages.empty() && m_highlight.step(tabCenter(m_active), 280.f, 24.f, dt, 2.f, 0.04f)) {
            paintHighlight();
        }
        if (m_snow) {
            m_time += dt;
            paintSnow();
        }
    }

    void paintSnow() {
        m_snow->clear();
        draw::Mesh mesh;
        auto fraction = [](float value) { return value - std::floor(value); };
        for (int index = 0; index < 48; ++index) {
            float const seed = static_cast<float>(index) + 1.f;
            float const depth = fraction(seed * 0.7549f);
            float const size = 0.7f + depth * 1.4f;
            float const fall = m_time * (11.f + depth * 18.f) / m_size.height;
            float const x = fraction(seed * 0.618f) * m_size.width + std::sin(m_time * 0.8f + seed) * 6.f;
            float const y = (1.f - fraction(seed * 0.4142f + fall)) * m_size.height;
            // they fade near the edge instead of being cut off
            float const edge = std::min({ x, m_size.width - x, y, m_size.height - y });
            float const alpha = (0.16f + depth * 0.26f) * std::clamp((edge - 6.f) / 16.f, 0.f, 1.f);
            if (alpha <= 0.01f) {
                continue;
            }
            if (depth > 0.62f) {
                draw::addSnowflake(mesh, { x, y }, size * 2.3f, seed + m_time * (index % 2 ? 0.35f : -0.35f), fade(textStrong(), alpha));
            }
            else {
                draw::addFill(mesh, CCRect(x - size, y - size, size * 2.f, size * 2.f), size, [&](CCPoint const&) { return fade(textStrong(), alpha); }, size * 1.4f);
            }
        }
        draw::addMesh(m_snow, mesh);
    }
};

// a ready made row of color dots that switches the theme and repaints the panel
inline void themePicker(Panel& panel, Page& page) {
    constexpr float STEP = 24.f;
    int const perLine = std::max(1, static_cast<int>(page.width() / STEP));
    int const count = static_cast<int>(presets().size());
    int const lines = (count + perLine - 1) / perLine;
    float const height = STEP * static_cast<float>(lines);
    auto* node = CCNode::create();
    for (int index = 0; index < count; ++index) {
        auto const preset = presets()[static_cast<size_t>(index)];
        auto* dot = Pressable::create({ STEP, STEP }, [&panel, preset] {
            setTheme(preset);
            panel.rebuild();
        });
        auto* art = draw::createNode();
        CCPoint const center(STEP * 0.5f, STEP * 0.5f);
        draw::gradientRect(art, CCRect(center.x - 7.f, center.y - 7.f, 14.f, 14.f), 7.f, preset.primary, preset.gradient ? preset.secondary : preset.primary);
        draw::disc(art, center, 7.f, {}, veil(0.25f), 0.7f);
        if (preset.name == theme().name) {
            draw::disc(art, center, 10.f, {}, fade(textStrong(), 0.9f), 1.2f);
        }
        dot->addChild(art);
        dot->setPosition({ STEP * (static_cast<float>(index % perLine) + 0.5f), height - STEP * (static_cast<float>(index / perLine) + 0.5f) });
        node->addChild(dot);
    }
    page.custom(node, height);
}

// ---------------------------------------------------------------- customize page

// lets players make the look their own: colors, corners, glow, spacing, text and motion
inline Page& customizePage(Panel& panel, std::string const& name = "customize") {
    auto& page = panel.page(name, "palette");
    // changing any color turns the theme into the custom one
    auto change = [&panel](auto edit) {
        return [&panel, edit](auto value) {
            Theme custom = theme();
            custom.name = CUSTOM_THEME;
            edit(custom, value);
            setTheme(custom);
            panel.rebuild();
        };
    };
    page.heading("colors")
        .columns(2)
        .color("accent", theme().primary, change([](Theme& custom, ccColor3B color) { custom.primary = color; }))
        .color("second accent", theme().secondary, change([](Theme& custom, ccColor3B color) { custom.secondary = color; }))
        .color("panel", theme().surface, change([](Theme& custom, ccColor3B color) { custom.surface = color; }))
        .color("text", theme().text, change([](Theme& custom, ccColor3B color) { custom.text = color; }))
        .row("gradient", Toggle::create({ "", theme().gradient }, change([](Theme& custom, bool isOn) { custom.gradient = isOn; })))
        .row("snow", Toggle::create({ "", theme().snow }, change([](Theme& custom, bool isOn) { custom.snow = isOn; })))
        .columns(1);

    auto const apply = [&panel] {
        reloadStyle();
        panel.rebuild();
    };
    auto const& base = defaultStyle();
    auto slide = [&](char const* text, char const* id, float initial, Range range) {
        page.slider(text, std::string(detail::STYLE_PREFIX) + id, initial, range, {}, [apply](float) { apply(); });
    };
    page.heading("shape").columns(2);
    slide("corners", "corners", base.corners, { 0.f, 2.f, 0.1f, "" });
    slide("borders", "borders", base.borders, { 0.f, 2.f, 0.1f, "" });
    slide("glow", "glow", base.glow, { 0.f, 2.f, 0.1f, "" });
    slide("color tint", "tint", base.tint, { 0.f, 2.f, 0.1f, "" });
    page.columns(1).heading("layout and motion").columns(2);
    slide("row height", "row-height", base.rowHeight, { 21.f, 34.f, 1.f, "" });
    slide("text size", "text-size", base.textSize, { 0.8f, 1.2f, 0.05f, "" });
    slide("bounce", "bounce", base.bounce, { 0.f, 3.f, 0.1f, "" });
    page.toggle("sidebar right", std::string(detail::STYLE_PREFIX) + "sidebar-right", base.isSidebarRight, [apply](bool) { apply(); });
    page.columns(1);
    return page;
}

// ---------------------------------------------------------------- settings page

// the settings people expect: theme, panel size, animations, every key made with bindKey, and a reset
inline Page& settingsPage(Panel& panel, std::string const& name = "settings") {
    auto& page = panel.page(name, "settings");
    page.heading("theme");
    themePicker(panel, page);
    page.onReset([] { setTheme(presets().front()); });
    page.heading("panel")
        .slider("size", SCALE_KEY, 100.f, { .min = 70.f, .max = 110.f, .step = 5.f, .suffix = "%" }, [&panel](float percent) { panel.setPanelScale(percent); })
        .columns(2)
        .toggle("animations", ANIMATIONS_KEY, true);
    if (!keyActions().empty()) {
        for (auto const& action : keyActions()) {
            page.keybind(action.setting.key);
        }
    }
    page.columns(1).buttons({ { "reset all settings", [&panel] {
        Dialog::open("reset settings?", "every setting goes back to how it was at the start.", "cancel", "reset", [&panel] {
            panel.resetSettings();
        }, ButtonStyle::Danger);
    }, "trash-2", ButtonStyle::Danger } });
    return page;
}

// ---------------------------------------------------------------- toast

// a short note at the bottom of the screen that goes away by itself
inline void toast(std::string const& text, std::string const& iconName = "sparkles", float seconds = 1.6f) {
    auto* scene = CCDirector::get()->getRunningScene();
    if (!scene) {
        return;
    }
    auto* name = label(text, 9.f, textStrong());
    auto* picture = icon(iconName, 12.f, accent());
    float const lead = picture ? 18.f : 0.f;
    CCSize const size(name->getContentSize().width * name->getScale() + lead + 26.f, 26.f);
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({ 0.5f, 0.5f });
    node->addChild(detail::shell(size, 10.f));
    if (picture) {
        picture->setPosition({ 19.f, 13.f });
        node->addChild(picture, 1);
    }
    name->setAnchorPoint({ 0.f, 0.5f });
    name->setPosition({ 13.f + lead, 13.f });
    node->addChild(name, 1);

    float const x = CCDirector::get()->getWinSize().width * 0.5f;
    node->setPosition({ x, -30.f });
    scene->addChild(node, 10000);
    node->runAction(CCSequence::create(
        CCEaseOut::create(CCMoveTo::create(0.25f, { x, 34.f }), 2.f),
        CCDelayTime::create(seconds),
        CCEaseIn::create(CCMoveTo::create(0.2f, { x, -30.f }), 2.f),
        CCRemoveSelf::create(),
        nullptr
    ));
}

}  // namespace afui
