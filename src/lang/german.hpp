#pragma once

namespace aa::detail {

inline char const* textGerman(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Live";
        case TextId::TabSpeed: return "Tempo";
        case TextId::TabModes: return "Modi";
        case TextId::TabSaved: return "Gespeichert";
        case TextId::TabStats: return "Werte";
        case TextId::On: return "An";
        case TextId::Off: return "Aus";
        case TextId::Theme: return "Design";

        case TextId::Spamming: return "Spammt";
        case TextId::AssistCps: return "Assist-CPS";
        case TextId::YourCps: return "Deine CPS";
        case TextId::AssistCpsSending: return "Assist-CPS, sendet {:.0f}";
        case TextId::AssistOff: return "Assist ist aus";
        case TextId::FlyingStraight: return "Geradeaus";
        case TextId::SteadyRhythm: return "Gleichmäßig";
        case TextId::ModeIsOff: return "{} ist aus";
        case TextId::TurnItOnInModes: return "Schalte es in Modi ein";
        case TextId::SpamCps: return "Spam ab {}+ CPS";
        case TextId::ToHandItOver: return "um zu übernehmen";
        case TextId::CpsOnScreen: return "CPS anzeigen";
        case TextId::Activity: return "Verlauf";
        case TextId::Clear: return "Leeren";
        case TextId::NothingYet: return "Noch leer";
        case TextId::SpamShipSection: return "Spamme ein Schiff-Stück, um es zu sehen.";

        case TextId::Behavior: return "Verhalten";
        case TextId::CpsByMode: return "CPS pro Modus";
        case TextId::TriggerCps: return "Auslöse-CPS";
        case TextId::Hold: return "Halten";
        case TextId::GoStraight: return "Geradeaus";
        case TextId::DodgeWalls: return "Wänden ausweichen";
        case TextId::QuickStart: return "Schnellstart";
        case TextId::MatchMySpeed: return "Mein Tempo";
        case TextId::OtherModes: return "Andere Modi";

        case TextId::ModeCube: return "Würfel";
        case TextId::ModeShip: return "Schiff";
        case TextId::ModeBall: return "Ball";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Welle";
        case TextId::ModeRobot: return "Roboter";
        case TextId::ModeSpider: return "Spinne";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Steuerbare Welle";
        case TextId::PathLevel: return "Gerade";
        case TextId::PathUp: return "Auf";
        case TextId::PathDown: return "Ab";
        case TextId::AngleDegrees: return "Winkel (Grad)";
        case TextId::PathClimbing: return "Steigend";
        case TextId::PathFalling: return "Fallend";

        case TextId::DiagTapInterval: return "Tippabstand";
        case TextId::DiagConsistency: return "Konstanz";
        case TextId::DiagHoldTime: return "Haltezeit";
        case TextId::DiagShipDrift: return "Schiffdrift";
        case TextId::DiagOutputRate: return "Ausgabe-CPS";
        case TextId::DiagWaveSteer: return "Wellenlenkung";
        case TextId::DiagHandBack: return "Rückgabe";
        case TextId::DiagTipPlay: return "Zahlen aktualisieren beim Spielen.";
        case TextId::DiagTipDashes: return "Ein Wert erscheint, sobald genug Daten da sind.";
        case TextId::DiagTapCount: return "{} Taps";
        case TextId::DiagJitterValue: return "Streuung {:.1f} ms";
        case TextId::DiagTargetCps: return "Ziel {:.1f} CPS";
        case TextId::DiagNeedTaps: return "ein paar Mal tippen";
        case TextId::DiagInactive: return "jetzt inaktiv";
        case TextId::DiagHoldHint: return "durchschnittliches Halten";
        case TextId::DiagDriftHint: return "0 = Zielhöhe";
        case TextId::DiagWaveHint: return "Halten / Neigung";
        case TextId::DiagHandBackHint: return "Zeit bis zur Rückgabe";

        case TextId::SavedLevels: return "Gespeicherte Level ({})";
        case TextId::ClearAll: return "Alle löschen";
        case TextId::Delete: return "Löschen";
        case TextId::NoSavedLevels: return "Noch keine Level gespeichert";
        case TextId::ChangeSettingToSave: return "Ändere eine Einstellung in einem Level, dann wird es hier gespeichert.";
        case TextId::SavedCps: return "{} CPS";
        case TextId::TabSettings: return "Optionen";
        case TextId::ThisLevel: return "Dieses Level";
        case TextId::PanelTitle: return "Panel";
        case TextId::PanelSize: return "Größe";
        case TextId::Animations: return "Animationen";
        case TextId::Language: return "Sprache";
        case TextId::CheckUpdates: return "Nach Updates suchen";
        case TextId::Keys: return "Tasten";
        case TextId::KeyPanel: return "Panel öffnen";
        case TextId::KeyToggle: return "Ein- oder ausschalten";
        case TextId::KeyWaiting: return "Taste drücken...";
        case TextId::KeyNone: return "keine Taste";
        case TextId::HandBackQuick: return "Schnell";
        case TextId::HandBackOriginal: return "Original";
        case TextId::Cancel: return "Abbrechen";
        case TextId::ResetAll: return "Alles zurücksetzen";
        case TextId::ResetAllText: return "Alle Einstellungen sind wieder wie am Anfang.";
        case TextId::ResetLevelText: return "Dieses Level nutzt wieder deine Standardeinstellungen.";
        case TextId::ClearAllText: return "Alle gespeicherten Level werden gelöscht. Das lässt sich nicht rückgängig machen.";

        case TextId::HintModes: return "Es übernimmt nur in gewählten Modi.";
        case TextId::HintWaveControl: return "Du steuerst direkt: länger halten steigt, kürzer fällt.";
        case TextId::Recommended: return "Empfohlen";
        case TextId::Save: return "Speichern";
        case TextId::ResetLevel: return "Level zurücksetzen";
        case TextId::AllSettings: return "Alle Einstellungen";

        case TextId::NotifAllCleared: return "Alle gespeicherten Level gelöscht";
        case TextId::NotifSavedDeleted: return "Gespeichertes Level gelöscht";
        case TextId::NotifCouldNotDelete: return "Level konnte nicht gelöscht werden";
        case TextId::NotifRecommendedApplied: return "Empfohlene Einstellungen angewendet";
        case TextId::NotifLevelSaved: return "Level-Profil gespeichert";
        case TextId::NotifCouldNotSave: return "Level konnte nicht gespeichert werden";
        case TextId::NotifLevelReset: return "Level auf Standard zurückgesetzt";
        case TextId::NotifCouldNotReset: return "Level konnte nicht zurückgesetzt werden";
        case TextId::NotifAltFlowOn: return "Alt Flow an";
        case TextId::NotifAltFlowOff: return "Alt Flow aus";
        case TextId::NotifProfileLimit: return "Alt Flow: Limit für Level-Profile erreicht";
        case TextId::NotifOldCopy: return "Alt Flow: Lösche das alte alternate.altflow, zwei Kopien klicken gleichzeitig";

        case TextId::TutQuickTourTitle: return "Kurzer Rundgang";
        case TextId::TutQuickTourText: return "Spamme schnell, dann übernimmt\nder Assist mit festem Tempo.\nSo funktioniert es.";
        case TextId::TutLiveTitle: return "Live";
        case TextId::TutLiveText: return "Deine CPS im Spiel. Sie werden\ngrün und zeigen das Tempo\ndes Assists.";
        case TextId::TutTriggerTitle: return "Auslöse-CPS";
        case TextId::TutTriggerText: return "Spamme so schnell oder schneller,\ndann übernimmt er. Höre auf\nund du steuerst wieder.";
        case TextId::TutCpsModeTitle: return "CPS pro Modus";
        case TextId::TutCpsModeText: return "Wie schnell er pro Modus\nklickt. Mehr Wellen-CPS gibt\neinen engeren Zickzack.";
        case TextId::TutModesTitle: return "Modi";
        case TextId::TutModesText: return "Tippe einen Modus an, damit\nder Assist hilft. Schiff, Welle,\nUFO und Swing sind an.";
        case TextId::TutWavePathTitle: return "Wellenpfad";
        case TextId::TutWavePathText: return "Gerade hält die Welle flach.\nAuf und Ab neigen sie, wie\nSpam aufwärts oder abwärts.";
        case TextId::TutDoneTitle: return "Fertig";
        case TextId::TutDoneText: return "Öffne es mit F5 oder dem\nAlt-Flow-Knopf im Pause-Menü,\ndann spamme ein Schiff-Stück.";
        case TextId::TutDoneMobile: return "Öffne es mit dem Alt-Flow-Knopf\nim Pause-Menü, dann spamme\nein Schiff-Stück.";
        case TextId::TutNext: return "Weiter";
        case TextId::TutDone: return "Fertig";
        case TextId::TutSkip: return "Überspringen";

        case TextId::LogProfilesReadFailed: return "Level-Profile konnten nicht gelesen werden - Backup behalten";
        case TextId::LogProfilesTooLarge: return "Level-Profile waren zu groß - neu begonnen";
        case TextId::LogTooManyProfiles: return "zu viele Level-Profile - dieses Level wurde nicht gespeichert";
        case TextId::LogHandedBack: return "Kontrolle zurück{} - {:.1f}s - {} Klicks";
        case TextId::LogSwitchedOff: return " - ausgeschaltet";
        case TextId::LogModeOff: return " - {} ist aus";
        case TextId::LogTookOver: return "übernommen bei {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", lenkend";
        case TextId::LogClimbing: return ", steigend";
        case TextId::LogFalling: return ", fallend";
        case TextId::LogFlyingStraight: return ", geradeaus";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "die alte Kopie (alternate.altflow) ist noch aktiv: lösche sie, sonst klicken zwei Assists gleichzeitig";
        case TextId::LogRestart: return "Kontrolle zurück - Neustart - {} Klicks";
        case TextId::LogComplete: return "Kontrolle zurück - fertig - {} Klicks";
        case TextId::LogAssistOn: return "Assist an";
        case TextId::LogAssistOff: return "Assist aus";
        case TextId::HudClimbing: return "steigend {} cps";
        case TextId::HudFalling: return "fallend {} cps";
        case TextId::HudStraight: return "gerade {} cps";
        case TextId::HudAssist: return "Assist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (Assist aus)";
        case TextId::HudOffMode: return "  (nicht dieser Modus)";

        case TextId::UpdTitle: return "Alt Flow wird aktualisiert";
        case TextId::UpdAvailable: return "Update verfügbar";
        case TextId::UpdLater: return "Später";
        case TextId::UpdUpdate: return "Aktualisieren";
        case TextId::UpdStarting: return "Startet...";
        case TextId::UpdTapCancel: return "Tippe, um den Download abzubrechen";
        case TextId::UpdCancelledTitle: return "Update abgebrochen";
        case TextId::UpdCancelledStatus: return "Das Update wurde nicht installiert";
        case TextId::UpdTapClose: return "Tippe zum Schließen";
        case TextId::UpdReopen: return "Das Spiel öffnet sich neu";
        case TextId::UpdFailedTitle: return "Update fehlgeschlagen";
        case TextId::UpdRestartHint: return "Starte das Spiel neu, um das Update abzuschließen";
        case TextId::UpdProgressWithTotal: return "Lädt: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Lädt: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Update fertig. Neustart in 1 Sekunde...";
        case TextId::UpdRestartMany: return "Update fertig. Neustart in {} Sekunden...";
        case TextId::UpdErrFindMod: return "Die installierte Mod-Datei wurde nicht gefunden";
        case TextId::UpdErrSave: return "Das Update konnte nicht gespeichert werden";
        case TextId::UpdErrSavedCheck: return "Das gespeicherte Update konnte nicht geprüft werden";
        case TextId::UpdErrReplace: return "Die alte Mod-Datei konnte nicht ersetzt werden";
        case TextId::UpdErrRestore: return "Die alte Mod-Datei konnte nicht zurückgelegt werden";
        case TextId::UpdErrTimeout: return "Der Download schlug fehl oder lief ab";
        case TextId::UpdErrCode: return "Der Download schlug fehl (Code {})";
        case TextId::UpdErrNotMod: return "Der Download war keine Mod-Datei";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
