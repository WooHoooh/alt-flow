#pragma once

namespace aa::detail {

inline char const* textItalian(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Live";
        case TextId::TabSpeed: return "Ritmo";
        case TextId::TabModes: return "Modi";
        case TextId::TabSaved: return "Salvati";
        case TextId::TabStats: return "Dati";
        case TextId::On: return "Attivo";
        case TextId::Off: return "Spento";
        case TextId::Theme: return "Tema";

        case TextId::Spamming: return "Spamma";
        case TextId::AssistCps: return "CPS assist";
        case TextId::YourCps: return "I tuoi CPS";
        case TextId::AssistCpsSending: return "CPS assist, invio {:.0f}";
        case TextId::AssistOff: return "Assist spento";
        case TextId::FlyingStraight: return "Volo dritto";
        case TextId::SteadyRhythm: return "Ritmo costante";
        case TextId::ModeIsOff: return "{} è spento";
        case TextId::TurnItOnInModes: return "Attivalo in Modi";
        case TextId::SpamCps: return "Spam da {}+ CPS";
        case TextId::ToHandItOver: return "per prendere il controllo";
        case TextId::CpsOnScreen: return "CPS sullo schermo";
        case TextId::Activity: return "Attività";
        case TextId::Clear: return "Pulisci";
        case TextId::NothingYet: return "Ancora niente";
        case TextId::SpamShipSection: return "Spamma un tratto di nave per vederlo.";

        case TextId::Behavior: return "Comportamento";
        case TextId::CpsByMode: return "CPS per modo";
        case TextId::TriggerCps: return "CPS di attivazione";
        case TextId::Hold: return "Tenuta";
        case TextId::GoStraight: return "Volo dritto";
        case TextId::DodgeWalls: return "Evita i muri";
        case TextId::QuickStart: return "Avvio rapido";
        case TextId::MatchMySpeed: return "Segui il mio ritmo";
        case TextId::OtherModes: return "Altri modi";

        case TextId::ModeCube: return "Cubo";
        case TextId::ModeShip: return "Nave";
        case TextId::ModeBall: return "Palla";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Onda";
        case TextId::ModeRobot: return "Robot";
        case TextId::ModeSpider: return "Ragno";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Onda controllabile";
        case TextId::PathLevel: return "Dritto";
        case TextId::PathUp: return "Su";
        case TextId::PathDown: return "Giù";
        case TextId::AngleDegrees: return "Angolo (gradi)";
        case TextId::PathClimbing: return "Salita";
        case TextId::PathFalling: return "Discesa";

        case TextId::DiagTapInterval: return "Intervallo tap";
        case TextId::DiagConsistency: return "Costanza";
        case TextId::DiagHoldTime: return "Tempo di tenuta";
        case TextId::DiagShipDrift: return "Deriva nave";
        case TextId::DiagOutputRate: return "CPS inviati";
        case TextId::DiagWaveSteer: return "Guida onda";
        case TextId::DiagHandBack: return "Ritorno";
        case TextId::DiagTipPlay: return "I numeri cambiano mentre giochi.";
        case TextId::DiagTipDashes: return "Un valore appare quando ci sono abbastanza dati.";
        case TextId::DiagTapCount: return "{} tocchi";
        case TextId::DiagJitterValue: return "dispersione {:.1f} ms";
        case TextId::DiagTargetCps: return "obiettivo {:.1f} CPS";
        case TextId::DiagNeedTaps: return "tocca qualche volta";
        case TextId::DiagInactive: return "inattivo ora";
        case TextId::DiagHoldHint: return "tenuta media";
        case TextId::DiagDriftHint: return "0 = altezza obiettivo";
        case TextId::DiagWaveHint: return "tenuta / pendenza";
        case TextId::DiagHandBackHint: return "tempo di ritorno";

        case TextId::SavedLevels: return "Livelli salvati ({})";
        case TextId::ClearAll: return "Cancella tutto";
        case TextId::Delete: return "Elimina";
        case TextId::NoSavedLevels: return "Nessun livello salvato";
        case TextId::ChangeSettingToSave: return "Cambia un'impostazione in un livello e si salva qui.";
        case TextId::SavedCps: return "{} CPS";
        case TextId::TabSettings: return "Opzioni";
        case TextId::ThisLevel: return "Questo livello";
        case TextId::PanelTitle: return "Pannello";
        case TextId::PanelSize: return "Dimensione";
        case TextId::Animations: return "Animazioni";
        case TextId::Language: return "Lingua";
        case TextId::CheckUpdates: return "Cerca aggiornamenti";
        case TextId::Keys: return "Tasti";
        case TextId::KeyPanel: return "Apri il pannello";
        case TextId::KeyToggle: return "Attiva o disattiva";
        case TextId::KeyWaiting: return "premi un tasto...";
        case TextId::KeyNone: return "nessun tasto";
        case TextId::HandBackQuick: return "Rapido";
        case TextId::HandBackOriginal: return "Originale";
        case TextId::Cancel: return "Annulla";
        case TextId::ResetAll: return "Ripristina tutto";
        case TextId::ResetAllText: return "Tutte le impostazioni tornano come all'inizio.";
        case TextId::ResetLevelText: return "Questo livello torna alle tue impostazioni predefinite.";
        case TextId::ClearAllText: return "Tutti i livelli salvati vengono eliminati. Non si può annullare.";

        case TextId::HintModes: return "Agisce solo nei modi che scegli.";
        case TextId::HintWaveControl: return "Guidi tu: tieni più a lungo per salire, meno per scendere.";
        case TextId::Recommended: return "Consigliato";
        case TextId::Save: return "Salva";
        case TextId::ResetLevel: return "Azzera livello";
        case TextId::AllSettings: return "Tutte le impostazioni";

        case TextId::NotifAllCleared: return "Livelli salvati cancellati";
        case TextId::NotifSavedDeleted: return "Livello salvato eliminato";
        case TextId::NotifCouldNotDelete: return "Impossibile eliminare questo livello";
        case TextId::NotifRecommendedApplied: return "Impostazioni consigliate applicate";
        case TextId::NotifLevelSaved: return "Profilo del livello salvato";
        case TextId::NotifCouldNotSave: return "Impossibile salvare questo livello";
        case TextId::NotifLevelReset: return "Livello riportato al predefinito";
        case TextId::NotifCouldNotReset: return "Impossibile azzerare questo livello";
        case TextId::NotifAltFlowOn: return "Alt Flow acceso";
        case TextId::NotifAltFlowOff: return "Alt Flow spento";
        case TextId::NotifProfileLimit: return "Alt Flow: limite di profili livello raggiunto";
        case TextId::NotifOldCopy: return "Alt Flow: elimina il vecchio alternate.altflow, due copie cliccano insieme";

        case TextId::TutQuickTourTitle: return "Tour rapido";
        case TextId::TutQuickTourText: return "Spamma abbastanza veloce e\nl'assist prende il controllo a\nritmo costante. Ecco come fa.";
        case TextId::TutLiveTitle: return "Live";
        case TextId::TutLiveText: return "I tuoi CPS mentre giochi.\nDiventano verdi e mostrano il\nritmo dell'assist quando è on.";
        case TextId::TutTriggerTitle: return "CPS di attivazione";
        case TextId::TutTriggerText: return "Spamma così o più veloce e\nparte. Fermati e riprendi il\ncontrollo.";
        case TextId::TutCpsModeTitle: return "CPS per modo";
        case TextId::TutCpsModeText: return "Quanto clicca in ogni modo.\nPiù CPS in onda dà uno\nzigzag più stretto.";
        case TextId::TutModesTitle: return "Modi";
        case TextId::TutModesText: return "Tocca un modo per far aiutare\nl'assist lì. Nave, onda, UFO\ne swing partono attivi.";
        case TextId::TutWavePathTitle: return "Percorso onda";
        case TextId::TutWavePathText: return "Dritto tiene l'onda piatta.\nSu e Giù la inclinano, come\nspam in salita o discesa.";
        case TextId::TutDoneTitle: return "Fatto";
        case TextId::TutDoneText: return "Aprilo con F5 o il pulsante\nAlt Flow nel menu pausa,\npoi spamma un tratto di nave.";
        case TextId::TutDoneMobile: return "Aprilo con il pulsante Alt Flow\nnel menu pausa, poi spamma\nun tratto di nave.";
        case TextId::TutNext: return "Avanti";
        case TextId::TutDone: return "Fatto";
        case TextId::TutSkip: return "Salta";

        case TextId::LogProfilesReadFailed: return "profili livello non leggibili - backup conservato";
        case TextId::LogProfilesTooLarge: return "profili livello troppo grandi - ripartito da zero";
        case TextId::LogTooManyProfiles: return "troppi profili livello - questo livello non è stato salvato";
        case TextId::LogHandedBack: return "controllo restituito{} - {:.1f}s - {} clic";
        case TextId::LogSwitchedOff: return " - spento";
        case TextId::LogModeOff: return " - {} è spento";
        case TextId::LogTookOver: return "presa a {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", guida";
        case TextId::LogClimbing: return ", salita";
        case TextId::LogFalling: return ", discesa";
        case TextId::LogFlyingStraight: return ", volo dritto";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "la vecchia copia (alternate.altflow) è ancora attiva: eliminala, due assist cliccano insieme";
        case TextId::LogRestart: return "controllo restituito - riavvio - {} clic";
        case TextId::LogComplete: return "controllo restituito - fine - {} clic";
        case TextId::LogAssistOn: return "assist acceso";
        case TextId::LogAssistOff: return "assist spento";
        case TextId::HudClimbing: return "salita {} cps";
        case TextId::HudFalling: return "discesa {} cps";
        case TextId::HudStraight: return "dritto {} cps";
        case TextId::HudAssist: return "assist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (assist spento)";
        case TextId::HudOffMode: return "  (non questo modo)";

        case TextId::UpdTitle: return "Aggiornamento di Alt Flow";
        case TextId::UpdAvailable: return "Aggiornamento disponibile";
        case TextId::UpdLater: return "Dopo";
        case TextId::UpdUpdate: return "Aggiorna";
        case TextId::UpdStarting: return "Avvio...";
        case TextId::UpdTapCancel: return "Tocca per annullare il download";
        case TextId::UpdCancelledTitle: return "Aggiornamento annullato";
        case TextId::UpdCancelledStatus: return "L'aggiornamento non è stato installato";
        case TextId::UpdTapClose: return "Tocca per chiudere";
        case TextId::UpdReopen: return "Il gioco si riaprirà";
        case TextId::UpdFailedTitle: return "Aggiornamento fallito";
        case TextId::UpdRestartHint: return "Riavvia il gioco per finire l'aggiornamento";
        case TextId::UpdProgressWithTotal: return "Download: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Download: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Aggiornamento pronto. Riavvio tra 1 secondo...";
        case TextId::UpdRestartMany: return "Aggiornamento pronto. Riavvio tra {} secondi...";
        case TextId::UpdErrFindMod: return "File del mod installato non trovato";
        case TextId::UpdErrSave: return "Impossibile salvare l'aggiornamento";
        case TextId::UpdErrSavedCheck: return "Impossibile verificare l'aggiornamento salvato";
        case TextId::UpdErrReplace: return "Impossibile sostituire il vecchio file del mod";
        case TextId::UpdErrRestore: return "Impossibile rimettere il vecchio file del mod";
        case TextId::UpdErrTimeout: return "Il download non è riuscito o è scaduto";
        case TextId::UpdErrCode: return "Il download non è riuscito (codice {})";
        case TextId::UpdErrNotMod: return "Il download non era un file di mod";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
