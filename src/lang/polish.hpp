#pragma once

namespace aa::detail {

inline char const* textPolish(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Na żywo";
        case TextId::TabSpeed: return "Tempo";
        case TextId::TabModes: return "Tryby";
        case TextId::TabWave: return "Fala";
        case TextId::TabSaved: return "Zapisane";
        case TextId::TabStats: return "Dane";
        case TextId::TabWinter: return "Zima";
        case TextId::On: return "Włączony";
        case TextId::Off: return "Wyłączony";
        case TextId::Theme: return "Motyw";
        case TextId::ThemeClassic: return "Klasyczny";
        case TextId::ThemeFrosted: return "Matowy";
        case TextId::ThemeLiquid: return "Płynny";
        case TextId::ThemeChristmas: return "Święta";

        case TextId::Spamming: return "Spamuje";
        case TextId::Watching: return "Czeka";
        case TextId::AssistCps: return "CPS asysty";
        case TextId::YourCps: return "Twoje CPS";
        case TextId::AssistCpsSending: return "CPS asysty, wysyła {:.0f}";
        case TextId::AssistOff: return "Asysta wyłączona";
        case TextId::TapOnCorner: return "Dotknij Włączony w rogu";
        case TextId::FlyingStraight: return "Prosty lot";
        case TextId::SteadyRhythm: return "Równe tempo";
        case TextId::ModeIsOff: return "{} jest wyłączony";
        case TextId::TurnItOnInModes: return "Włącz go w Trybach";
        case TextId::SpamCps: return "Spam od {}+ CPS";
        case TextId::ToHandItOver: return "aby przejąć";
        case TextId::CpsOnScreen: return "CPS na ekranie";
        case TextId::Activity: return "Aktywność";
        case TextId::Clear: return "Wyczyść";
        case TextId::NothingYet: return "Jeszcze nic";
        case TextId::SpamShipSection: return "Spamuj odcinek statku, aby zobaczyć.";

        case TextId::Behavior: return "Zachowanie";
        case TextId::CpsByMode: return "CPS według trybu";
        case TextId::TriggerCps: return "CPS progu";
        case TextId::Hold: return "Przytrzymanie";
        case TextId::GoStraight: return "Prosty lot";
        case TextId::QuickStart: return "Szybki start";
        case TextId::MatchMySpeed: return "Moje tempo";
        case TextId::OtherModes: return "Inne tryby";

        case TextId::ModeCube: return "Kostka";
        case TextId::ModeShip: return "Statek";
        case TextId::ModeBall: return "Kula";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Fala";
        case TextId::ModeRobot: return "Robot";
        case TextId::ModeSpider: return "Pająk";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Fala sterowana";
        case TextId::PathLevel: return "Prosto";
        case TextId::PathUp: return "W górę";
        case TextId::PathDown: return "W dół";
        case TextId::AngleDegrees: return "Kąt (stopnie)";
        case TextId::PathClimbing: return "Wznoszenie";
        case TextId::PathFalling: return "Opadanie";

        case TextId::DiagTapInterval: return "Odstęp stuknięć";
        case TextId::DiagConsistency: return "Regularność";
        case TextId::DiagHoldTime: return "Czas trzymania";
        case TextId::DiagShipDrift: return "Dryf statku";
        case TextId::DiagOutputRate: return "Wysyłane CPS";
        case TextId::DiagWaveSteer: return "Kierunek fali";
        case TextId::DiagHandBack: return "Oddanie";
        case TextId::DiagTipsTitle: return "O odczytach";
        case TextId::DiagTipPlay: return "Liczby zmieniają się podczas gry.";
        case TextId::DiagTipDashes: return "Wartość pojawi się, gdy będzie dość danych.";
        case TextId::DiagTapCount: return "{} stuknięć";
        case TextId::DiagJitterValue: return "rozrzut {:.1f} ms";
        case TextId::DiagTargetCps: return "cel {:.1f} CPS";
        case TextId::DiagNeedTaps: return "stuknij kilka razy";
        case TextId::DiagInactive: return "teraz nieaktywne";
        case TextId::DiagHoldHint: return "średnie trzymanie";
        case TextId::DiagDriftHint: return "0 = wysokość celu";
        case TextId::DiagWaveHint: return "trzymanie / nachylenie";
        case TextId::DiagHandBackHint: return "czas do oddania";

        case TextId::SavedLevels: return "Zapisane poziomy ({})";
        case TextId::ClearAll: return "Wyczyść wszystko";
        case TextId::Sure: return "Na pewno?";
        case TextId::Delete: return "Usuń";
        case TextId::NoSavedLevels: return "Brak zapisanych poziomów";
        case TextId::ChangeSettingToSave: return "Zmień ustawienie w poziomie, a zapisze się tutaj.";
        case TextId::SavedCps: return "{} CPS";

        case TextId::HintMobile: return "Otwórz z menu pauzy";
        case TextId::HintPc: return "F5 otwiera, F7 włącza lub wyłącza";
        case TextId::HintSpeed: return "Prędkości to kliknięcia na sekundę.";
        case TextId::HintModes: return "Działa tylko w wybranych trybach.";
        case TextId::HintWave: return "Trzymaj dłużej, by wzlecieć, krócej, by opaść.";
        case TextId::HintSaved: return "Zapisane poziomy zostają na tym urządzeniu.";
        case TextId::HintStats: return "Statystyki rosną podczas stukania. Wartość pojawi się, gdy będzie dość danych.";
        case TextId::HintWaveControl: return "Sterujesz sam: trzymaj dłużej w górę, krócej w dół.";
        case TextId::HintWaveAuto: return "Prosto trzyma wysokość, W górę i W dół pochylają.";
        case TextId::HintActive: return "Przestań spamować lub przytrzymaj przycisk, by odzyskać kontrolę.";
        case TextId::HintSavedForLevel: return "Zapisano dla tego poziomu.";
        case TextId::HintWinter: return "Zapisywane z ustawieniami, nie dla poziomu.";
        case TextId::Recommended: return "Polecane";
        case TextId::Save: return "Zapisz";
        case TextId::ResetLevel: return "Resetuj poziom";
        case TextId::AllSettings: return "Wszystkie ustawienia";

        case TextId::Snowfall: return "Śnieg";
        case TextId::SnowMotion: return "Ruch";
        case TextId::SnowGentle: return "Lekki";
        case TextId::SnowClassic: return "Klasyczny";
        case TextId::SnowHeavy: return "Mocny";
        case TextId::SnowBlizzard: return "Zamieć";
        case TextId::SnowDensity: return "Gęstość";
        case TextId::SnowSpeed: return "Szybkość";
        case TextId::SnowWind: return "Wiatr";
        case TextId::SnowSize: return "Rozmiar";
        case TextId::SnowOpacity: return "Krycie";
        case TextId::SnowLights: return "Lampki";
        case TextId::SnowDecor: return "Ozdoby";
        case TextId::SnowQuality: return "Jakość";
        case TextId::QualityLow: return "Niska";
        case TextId::QualityMedium: return "Średnia";
        case TextId::QualityHigh: return "Wysoka";
        case TextId::SnowGlass: return "Szkło";

        case TextId::NotifAllCleared: return "Wyczyszczono zapisane poziomy";
        case TextId::NotifNothingToClear: return "Brak zapisanych poziomów do wyczyszczenia";
        case TextId::NotifTapClearAll: return "Dotknij Wyczyść wszystko ponownie, aby usunąć wszystkie zapisane poziomy";
        case TextId::NotifSavedDeleted: return "Usunięto zapisany poziom";
        case TextId::NotifCouldNotDelete: return "Nie udało się usunąć tego poziomu";
        case TextId::NotifTapDelete: return "Dotknij Usuń ponownie, aby usunąć ten zapisany poziom";
        case TextId::NotifRecommendedApplied: return "Zastosowano polecane ustawienia";
        case TextId::NotifLevelSaved: return "Zapisano profil poziomu";
        case TextId::NotifCouldNotSave: return "Nie udało się zapisać tego poziomu";
        case TextId::NotifTapReset: return "Dotknij Resetuj poziom ponownie, aby użyć domyślnych";
        case TextId::NotifLevelReset: return "Poziom zresetowany do domyślnych";
        case TextId::NotifCouldNotReset: return "Nie udało się zresetować tego poziomu";
        case TextId::NotifAltFlowOn: return "Alt Flow włączony";
        case TextId::NotifAltFlowOff: return "Alt Flow wyłączony";
        case TextId::NotifProfileLimit: return "Alt Flow: osiągnięto limit profili poziomów";
        case TextId::NotifOldCopy: return "Alt Flow: usuń stary alternate.altflow, dwie kopie klikają naraz";

        case TextId::TutQuickTourTitle: return "Krótka trasa";
        case TextId::TutQuickTourText: return "Spamuj dość szybko, a asysta\nprzejmie równe tempo.\nTak to działa.";
        case TextId::TutOnOffTitle: return "Wł. / wył.";
        case TextId::TutOnOffText: return "Włącza lub wyłącza asystę.\nF7 też to robi.";
        case TextId::TutOnOffMobile: return "Włącza lub wyłącza asystę.";
        case TextId::TutReplayTitle: return "Powtórz";
        case TextId::TutReplayText: return "Dotknij ? w każdej chwili,\naby zobaczyć trasę ponownie.";
        case TextId::TutMoveTitle: return "Przesuń panel";
        case TextId::TutMoveText: return "Po trasie ciągnij za kropki\nlub puste miejsce karty,\naby przesunąć panel.";
        case TextId::TutPagesTitle: return "Strony";
        case TextId::TutPagesText: return "Na żywo, Tempo, Tryby, Fala,\nZapisane i Dane. Dotknij, aby\nzmienić stronę.";
        case TextId::TutLiveTitle: return "Na żywo";
        case TextId::TutLiveText: return "Twoje CPS w grze. Zmieniają\nsię na zielone i pokazują\ntempo asysty.";
        case TextId::TutActivityTitle: return "Aktywność";
        case TextId::TutActivityText: return "Każde przejęcie i oddanie\njest tutaj, z czasem i liczbą\nkliknięć.";
        case TextId::TutTriggerTitle: return "CPS progu";
        case TextId::TutTriggerText: return "Spamuj tak szybko lub szybciej,\na przejmie. Przestań i masz\nkontrolę z powrotem.";
        case TextId::TutStraightTitle: return "Prosty lot";
        case TextId::TutStraightText: return "Statek, fala, UFO i swing\ntrzymają wysokość startu,\nwięc lecisz prosto.";
        case TextId::TutCpsModeTitle: return "CPS według trybu";
        case TextId::TutCpsModeText: return "Jak szybko klika w każdym\ntrybie. Więcej CPS fali to\nciaśniejszy zygzak.";
        case TextId::TutRecommendedTitle: return "Polecane";
        case TextId::TutRecommendedText: return "Przywraca wszystkie prędkości\ni tryby do polecanych.";
        case TextId::TutModesTitle: return "Tryby";
        case TextId::TutModesText: return "Dotknij trybu, by asysta\npomagała w nim. Statek,\nfala, UFO i swing są włączone.";
        case TextId::TutWaveControlTitle: return "Fala sterowana";
        case TextId::TutWaveControlText: return "Wł.: twoje kliknięcia prowadzą\nfalę. Wył.: działa ścieżka\nfali poniżej.";
        case TextId::TutWavePathTitle: return "Ścieżka fali";
        case TextId::TutWavePathText: return "Prosto trzyma falę płasko.\nW górę i W dół pochylają,\njak spam w górę lub w dół.";
        case TextId::TutAngleTitle: return "Kąt";
        case TextId::TutAngleText: return "Jak mocno ścieżki W górę\ni W dół pochylają falę.";
        case TextId::TutDoneTitle: return "Gotowe";
        case TextId::TutDoneText: return "Otwórz przez F5 lub przycisk\nAlt Flow w pauzie, potem\nspamuj odcinek statku.";
        case TextId::TutDoneMobile: return "Otwórz przyciskiem Alt Flow\nw pauzie, potem spamuj\nodcinek statku.";
        case TextId::TutNext: return "Dalej";
        case TextId::TutDone: return "Gotowe";
        case TextId::TutSkip: return "Pomiń";

        case TextId::LogProfilesReadFailed: return "nie udało się odczytać profili poziomów - zachowano kopię";
        case TextId::LogProfilesTooLarge: return "profile poziomów były za duże - zaczęto od nowa";
        case TextId::LogTooManyProfiles: return "za dużo profili poziomów - tego poziomu nie zapisano";
        case TextId::LogHandedBack: return "oddano kontrolę{} - {:.1f}s - {} kliknięć";
        case TextId::LogSwitchedOff: return " - wyłączono";
        case TextId::LogModeOff: return " - {} jest wyłączony";
        case TextId::LogTookOver: return "przejęto przy {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", prowadzenie";
        case TextId::LogClimbing: return ", wznoszenie";
        case TextId::LogFalling: return ", opadanie";
        case TextId::LogFlyingStraight: return ", prosty lot";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "stara kopia (alternate.altflow) jest nadal włączona: usuń ją, bo dwie asysty klikają naraz";
        case TextId::LogRestart: return "oddano kontrolę - restart - {} kliknięć";
        case TextId::LogComplete: return "oddano kontrolę - koniec - {} kliknięć";
        case TextId::LogAssistOn: return "asysta włączona";
        case TextId::LogAssistOff: return "asysta wyłączona";
        case TextId::HudClimbing: return "wznoszenie {} cps";
        case TextId::HudFalling: return "opadanie {} cps";
        case TextId::HudStraight: return "prosto {} cps";
        case TextId::HudAssist: return "asysta {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (asysta wył.)";
        case TextId::HudOffMode: return "  (nie ten tryb)";

        case TextId::UpdTitle: return "Aktualizacja Alt Flow";
        case TextId::UpdAvailable: return "Dostępna aktualizacja";
        case TextId::UpdLater: return "Później";
        case TextId::UpdUpdate: return "Zaktualizuj";
        case TextId::UpdStarting: return "Start...";
        case TextId::UpdTapCancel: return "Dotknij, aby anulować pobieranie";
        case TextId::UpdCancelledTitle: return "Anulowano aktualizację";
        case TextId::UpdCancelledStatus: return "Aktualizacja nie została zainstalowana";
        case TextId::UpdTapClose: return "Dotknij, aby zamknąć";
        case TextId::UpdReopen: return "Gra otworzy się ponownie";
        case TextId::UpdFailedTitle: return "Aktualizacja nie powiodła się";
        case TextId::UpdRestartHint: return "Uruchom grę ponownie, aby dokończyć aktualizację";
        case TextId::UpdProgressWithTotal: return "Pobieranie: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Pobieranie: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Aktualizacja gotowa. Restart za 1 sekundę...";
        case TextId::UpdRestartMany: return "Aktualizacja gotowa. Restart za {} sekund...";
        case TextId::UpdErrFindMod: return "Nie znaleziono pliku zainstalowanego moda";
        case TextId::UpdErrSave: return "Nie udało się zapisać aktualizacji";
        case TextId::UpdErrSavedCheck: return "Nie udało się sprawdzić zapisanej aktualizacji";
        case TextId::UpdErrReplace: return "Nie udało się podmienić starego pliku moda";
        case TextId::UpdErrRestore: return "Nie udało się przywrócić starego pliku moda";
        case TextId::UpdErrTimeout: return "Pobieranie nie powiodło się lub wygasło";
        case TextId::UpdErrCode: return "Pobieranie nie powiodło się (kod {})";
        case TextId::UpdErrNotMod: return "Pobrany plik nie był plikiem moda";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
