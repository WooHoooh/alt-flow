// Geode-style notifications with the right font for the picked language.
// English keeps the original Geode notification unchanged; other languages use a small subclass
// of geode::Notification so it can reach the protected label and swap in the bundled Noto Sans
// bitmap font before the layout is built.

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
    auto lang = aa::currentLanguage();
    char const* words = aa::text(lang, id);
    auto icon = iconFor(kind);
    if (lang == Lang::English) {
        if (auto* note = geode::Notification::create(words, icon, seconds)) note->show();
        return;
    }
    if (auto* note = LocalNotification::createWords(words, icon, seconds, aa::fontFor(lang, false))) note->show();
}
