// Geode-style notifications in the bundled Inter font.
// A small subclass of geode::Notification reaches the protected label and swaps in the bundled
// Inter bitmap font before the layout is built, in every language.

#include "shared.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

namespace {

geode::NotificationIcon iconFor(aa::ToastKind kind) {
    switch (kind) {
        case aa::ToastKind::Success: return geode::NotificationIcon::Success;
        case aa::ToastKind::Warning: return geode::NotificationIcon::Warning;
        case aa::ToastKind::Info:
        default: return geode::NotificationIcon::Info;
    }
}

// Same construction steps as Notification::create, then put our font on its label.
class LocalNotification final : public geode::Notification {
public:
    static LocalNotification* createWords(char const* words, geode::NotificationIcon icon, float time, char const* font) {
        auto* note = new LocalNotification();
        auto* iconNode = createIcon(icon);
        if (note->init(words, iconNode, time)) {
            if (auto* label = note->getLabel()) {
                aa::setLabelFont(label, font);
                note->setString(words); // rebuild the background around the new font
            }
            note->autorelease();
            return note;
        }
        delete note;
        return nullptr;
    }
};

} // namespace

void aa::toast(TextId id, ToastKind kind, float seconds) {
    if (aa::toastInPanel(id, kind, seconds)) return;
    auto lang = aa::currentLanguage();
    char const* words = aa::text(lang, id);
    auto icon = iconFor(kind);
    if (auto* note = LocalNotification::createWords(words, icon, seconds, aa::fontFor(lang, false))) note->show();
}
