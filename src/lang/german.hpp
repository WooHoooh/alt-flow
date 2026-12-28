#pragma once

namespace aa::detail {

inline char const* textGerman(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Live";
        case TextId::TabSpeed: return "Tempo";
        case TextId::TabModes: return "Modi";
        case TextId::TabWave: return "Welle";
        case TextId::TabSaved: return "Gespeichert";
        case TextId::TabStats: return "Werte";
        case TextId::TabWinter: return "Winter";
        case TextId::On: return "An";
        case TextId::Off: return "Aus";
        case TextId::Theme: return "Design";
        case TextId::ThemeClassic: return "Klassisch";
        case TextId::ThemeFrosted: return "Matt";
        case TextId::ThemeLiquid: return "Flüssig";
        case TextId::ThemeChristmas: return "Weihnachten";

        case TextId::Spamming: return "Spammt";
        case TextId::Watching: return "Wartet";
        case TextId::AssistCps: return "Assist-CPS";
        case TextId::YourCps: return "Deine CPS";
        case TextId::AssistCpsSending: return "Assist-CPS, sendet {:.0f}";
        case TextId::AssistOff: return "Assist ist aus";
        case TextId::TapOnCorner: return "Tippe auf An in der Ecke";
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
        case TextId::DiagTipsTitle: return "Zu den Werten";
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
        case TextId::Sure: return "Sicher?";
        case TextId::Delete: return "Löschen";
        case TextId::NoSavedLevels: return "Noch keine Level gespeichert";
        case TextId::ChangeSettingToSave: return "Ändere eine Einstellung in einem Level, dann wird es hier gespeichert.";
        case TextId::SavedCps: return "{} CPS";

        case TextId::HintMobile: return "Öffne es aus dem Pause-Menü";
        case TextId::HintPc: return "F5 öffnet es, F7 schaltet es um";
        case TextId::HintSpeed: return "Geschwindigkeiten sind Klicks pro Sekunde.";
        case TextId::HintModes: return "Es übernimmt nur in gewählten Modi.";
        case TextId::HintWave: return "Länger halten steigt, kürzer fällt.";
        case TextId::HintSaved: return "Gespeicherte Level bleiben auf diesem Gerät.";
        case TextId::HintStats: return "Werte füllen sich beim Tippen. Ein Wert erscheint, sobald genug Daten da sind.";
        case TextId::HintWaveControl: return "Du steuerst direkt: länger halten steigt, kürzer fällt.";
        case TextId::HintWaveAuto: return "Gerade hält die Höhe, Auf und Ab neigen.";
        case TextId::HintActive: return "Hör auf zu spammen oder halte den Knopf für Kontrolle.";
        case TextId::HintSavedForLevel: return "Für dieses Level gespeichert.";
        case TextId::HintWinter: return "Wird mit deinen Einstellungen gespeichert, nicht pro Level.";
        case TextId::Recommended: return "Empfohlen";
        case TextId::Save: return "Speichern";
        case TextId::ResetLevel: return "Level zurücksetzen";
        case TextId::AllSettings: return "Alle Einstellungen";

        case TextId::Snowfall: return "Schnee";
        case TextId::SnowMotion: return "Bewegung";
        case TextId::SnowGentle: return "Sanft";
        case TextId::SnowClassic: return "Klassisch";
        case TextId::SnowHeavy: return "Stark";
        case TextId::SnowBlizzard: return "Schneesturm";
        case TextId::SnowDensity: return "Dichte";
        case TextId::SnowSpeed: return "Falltempo";
        case TextId::SnowWind: return "Wind";
        case TextId::SnowSize: return "Größe";
        case TextId::SnowOpacity: return "Deckkraft";
        case TextId::SnowLights: return "Lichter";
        case TextId::SnowDecor: return "Schmuck";
        case TextId::SnowQuality: return "Qualität";
        case TextId::QualityLow: return "Niedrig";
        case TextId::QualityMedium: return "Mittel";
        case TextId::QualityHigh: return "Hoch";
        case TextId::SnowGlass: return "Glas";

        case TextId::NotifAllCleared: return "Alle gespeicherten Level gelöscht";
        case TextId::NotifNothingToClear: return "Keine gespeicherten Level zu löschen";
        case TextId::NotifTapClearAll: return "Tippe erneut auf Alle löschen, um alle gespeicherten Level zu löschen";
        case TextId::NotifSavedDeleted: return "Gespeichertes Level gelöscht";
        case TextId::NotifCouldNotDelete: return "Level konnte nicht gelöscht werden";
        case TextId::NotifTapDelete: return "Tippe erneut auf Löschen, um dieses gespeicherte Level zu entfernen";
        case TextId::NotifRecommendedApplied: return "Empfohlene Einstellungen angewendet";
        case TextId::NotifLevelSaved: return "Level-Profil gespeichert";
        case TextId::NotifCouldNotSave: return "Level konnte nicht gespeichert werden";
        case TextId::NotifTapReset: return "Tippe erneut auf Level zurücksetzen für die Standardwerte";
        case TextId::NotifLevelReset: return "Level auf Standard zurückgesetzt";
        case TextId::NotifCouldNotReset: return "Level konnte nicht zurückgesetzt werden";
        case TextId::NotifAltFlowOn: return "Alt Flow an";
        case TextId::NotifAltFlowOff: return "Alt Flow aus";
        case TextId::NotifProfileLimit: return "Alt Flow: Limit für Level-Profile erreicht";
        case TextId::NotifOldCopy: return "Alt Flow: Lösche das alte alternate.altflow, zwei Kopien klicken gleichzeitig";

        case TextId::TutQuickTourTitle: return "Kurzer Rundgang";
        case TextId::TutQuickTourText: return "Spamme schnell, dann übernimmt\nder Assist mit festem Tempo.\nSo funktioniert es.";
        case TextId::TutOnOffTitle: return "Ein / Aus";
        case TextId::TutOnOffText: return "Schaltet den Assist ein oder\naus. F7 macht das auch.";
        case TextId::TutOnOffMobile: return "Schaltet den Assist ein oder aus.";
        case TextId::TutReplayTitle: return "Wiederholen";
        case TextId::TutReplayText: return "Tippe jederzeit auf ?, um\ndiesen Rundgang neu zu sehen.";
        case TextId::TutMoveTitle: return "Panel bewegen";
        case TextId::TutMoveText: return "Zieh nach dem Rundgang an den\nPunkten oder freier Fläche\nder Karte, um es zu bewegen.";
        case TextId::TutPagesTitle: return "Seiten";
        case TextId::TutPagesText: return "Live, Tempo, Modi, Welle,\nGespeichert und Werte. Tippe\nzum Wechseln auf eine.";
        case TextId::TutLiveTitle: return "Live";
        case TextId::TutLiveText: return "Deine CPS im Spiel. Sie werden\ngrün und zeigen das Tempo\ndes Assists.";
        case TextId::TutActivityTitle: return "Verlauf";
        case TextId::TutActivityText: return "Jede Übernahme und Rückgabe\nsteht hier, mit Dauer und\nKlicks.";
        case TextId::TutTriggerTitle: return "Auslöse-CPS";
        case TextId::TutTriggerText: return "Spamme so schnell oder schneller,\ndann übernimmt er. Höre auf\nund du steuerst wieder.";
        case TextId::TutStraightTitle: return "Geradeaus";
        case TextId::TutStraightText: return "Schiff, Welle, UFO und Swing\nhalten die Start-Höhe, du\nfliegst gerade.";
        case TextId::TutCpsModeTitle: return "CPS pro Modus";
        case TextId::TutCpsModeText: return "Wie schnell er pro Modus\nklickt. Mehr Wellen-CPS gibt\neinen engeren Zickzack.";
        case TextId::TutRecommendedTitle: return "Empfohlen";
        case TextId::TutRecommendedText: return "Setzt jede Geschwindigkeit\nund jeden Modus auf Empfohlen.";
        case TextId::TutModesTitle: return "Modi";
        case TextId::TutModesText: return "Tippe einen Modus an, damit\nder Assist hilft. Schiff, Welle,\nUFO und Swing sind an.";
        case TextId::TutWaveControlTitle: return "Steuerbare Welle";
        case TextId::TutWaveControlText: return "An: deine Klicks lenken die\nWelle direkt. Aus: es gilt der\nWellenpfad unten.";
        case TextId::TutWavePathTitle: return "Wellenpfad";
        case TextId::TutWavePathText: return "Gerade hält die Welle flach.\nAuf und Ab neigen sie, wie\nSpam aufwärts oder abwärts.";
        case TextId::TutAngleTitle: return "Winkel";
        case TextId::TutAngleText: return "Wie stark die Pfade Auf und\nAb die Welle neigen.";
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
