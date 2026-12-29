#pragma once

namespace aa::detail {

inline char const* textSpanish(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Vivo";
        case TextId::TabSpeed: return "Ritmo";
        case TextId::TabModes: return "Modos";
        case TextId::TabSaved: return "Guardados";
        case TextId::TabStats: return "Datos";
        case TextId::On: return "Activo";
        case TextId::Off: return "Inactivo";
        case TextId::Theme: return "Tema";

        case TextId::Spamming: return "Spameando";
        case TextId::AssistCps: return "CPS del asist";
        case TextId::YourCps: return "Tus CPS";
        case TextId::AssistCpsSending: return "CPS del asist, enviando {:.0f}";
        case TextId::AssistOff: return "Asistencia apagada";
        case TextId::FlyingStraight: return "Volando recto";
        case TextId::SteadyRhythm: return "Ritmo estable";
        case TextId::ModeIsOff: return "{} está apagado";
        case TextId::TurnItOnInModes: return "Actívalo en Modos";
        case TextId::SpamCps: return "Spam de {}+ CPS";
        case TextId::ToHandItOver: return "para ceder el control";
        case TextId::CpsOnScreen: return "CPS en pantalla";
        case TextId::Activity: return "Actividad";
        case TextId::Clear: return "Limpiar";
        case TextId::NothingYet: return "Nada aún";
        case TextId::SpamShipSection: return "Spamea un tramo de nave para verlo.";

        case TextId::Behavior: return "Comportamiento";
        case TextId::CpsByMode: return "CPS por modo";
        case TextId::TriggerCps: return "CPS de disparo";
        case TextId::Hold: return "Mantener";
        case TextId::GoStraight: return "Volar recto";
        case TextId::DodgeWalls: return "Esquivar paredes";
        case TextId::QuickStart: return "Inicio rápido";
        case TextId::MatchMySpeed: return "Igualar mi ritmo";
        case TextId::OtherModes: return "Otros modos";

        case TextId::ModeCube: return "Cubo";
        case TextId::ModeShip: return "Nave";
        case TextId::ModeBall: return "Bola";
        case TextId::ModeUfo: return "OVNI";
        case TextId::ModeWave: return "Onda";
        case TextId::ModeRobot: return "Robot";
        case TextId::ModeSpider: return "Araña";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Onda controlable";
        case TextId::PathLevel: return "Nivel";
        case TextId::PathUp: return "Subir";
        case TextId::PathDown: return "Bajar";
        case TextId::AngleDegrees: return "Ángulo (grados)";
        case TextId::PathClimbing: return "Subiendo";
        case TextId::PathFalling: return "Bajando";

        case TextId::DiagTapInterval: return "Intervalo de toque";
        case TextId::DiagConsistency: return "Consistencia";
        case TextId::DiagHoldTime: return "Tiempo pulsado";
        case TextId::DiagShipDrift: return "Deriva de nave";
        case TextId::DiagOutputRate: return "CPS enviados";
        case TextId::DiagWaveSteer: return "Dirección de onda";
        case TextId::DiagHandBack: return "Vuelta de control";
        case TextId::DiagTipPlay: return "Los números cambian mientras juegas.";
        case TextId::DiagTipDashes: return "Un valor aparece cuando hay datos suficientes.";
        case TextId::DiagTapCount: return "{} toques";
        case TextId::DiagJitterValue: return "oscilación {:.1f} ms";
        case TextId::DiagTargetCps: return "meta {:.1f} CPS";
        case TextId::DiagNeedTaps: return "pulsa unas veces";
        case TextId::DiagInactive: return "inactivo ahora";
        case TextId::DiagHoldHint: return "tiempo medio pulsado";
        case TextId::DiagDriftHint: return "0 = altura objetivo";
        case TextId::DiagWaveHint: return "retención / inclinación";
        case TextId::DiagHandBackHint: return "tiempo en devolver";

        case TextId::SavedLevels: return "Niveles guardados ({})";
        case TextId::ClearAll: return "Borrar todo";
        case TextId::Delete: return "Borrar";
        case TextId::NoSavedLevels: return "Aún no hay niveles guardados";
        case TextId::ChangeSettingToSave: return "Cambia un ajuste en un nivel y se guarda aquí.";
        case TextId::SavedCps: return "{} CPS";
        case TextId::TabSettings: return "Ajustes";
        case TextId::ThisLevel: return "Este nivel";
        case TextId::PanelTitle: return "Panel";
        case TextId::PanelSize: return "Tamaño";
        case TextId::Animations: return "Animaciones";
        case TextId::Language: return "Idioma";
        case TextId::CheckUpdates: return "Buscar actualizaciones";
        case TextId::Keys: return "Teclas";
        case TextId::KeyPanel: return "Abrir el panel";
        case TextId::KeyToggle: return "Activar o desactivar";
        case TextId::KeyWaiting: return "pulsa una tecla...";
        case TextId::KeyNone: return "sin tecla";
        case TextId::HandBackQuick: return "Rápida";
        case TextId::HandBackOriginal: return "Original";
        case TextId::Cancel: return "Cancelar";
        case TextId::ResetAll: return "Restablecer ajustes";
        case TextId::ResetAllText: return "Todos los ajustes vuelven a ser como al principio.";
        case TextId::ResetLevelText: return "Este nivel vuelve a tus ajustes por defecto.";
        case TextId::ClearAllText: return "Se borran todos los niveles guardados. No se puede deshacer.";

        case TextId::HintModes: return "Solo actúa en los modos que elijas.";
        case TextId::HintWaveControl: return "Tú guías directo: mantén más para subir, menos para bajar.";
        case TextId::Recommended: return "Recomendado";
        case TextId::Save: return "Guardar";
        case TextId::ResetLevel: return "Reiniciar nivel";
        case TextId::AllSettings: return "Todos los ajustes";

        case TextId::NotifAllCleared: return "Niveles guardados borrados";
        case TextId::NotifSavedDeleted: return "Nivel guardado borrado";
        case TextId::NotifCouldNotDelete: return "No se pudo borrar este nivel";
        case TextId::NotifRecommendedApplied: return "Ajustes recomendados aplicados";
        case TextId::NotifLevelSaved: return "Perfil del nivel guardado";
        case TextId::NotifCouldNotSave: return "No se pudo guardar este nivel";
        case TextId::NotifLevelReset: return "Nivel reiniciado por defecto";
        case TextId::NotifCouldNotReset: return "No se pudo reiniciar este nivel";
        case TextId::NotifAltFlowOn: return "Alt Flow activado";
        case TextId::NotifAltFlowOff: return "Alt Flow desactivado";
        case TextId::NotifProfileLimit: return "Alt Flow: límite de perfiles de nivel alcanzado";
        case TextId::NotifOldCopy: return "Alt Flow: borra el viejo alternate.altflow, dos copias hacen clic a la vez";

        case TextId::TutQuickTourTitle: return "Tour rápido";
        case TextId::TutQuickTourText: return "Spamea rápido y la asistencia\ntoma el control a ritmo fijo.\nAsí funciona.";
        case TextId::TutLiveTitle: return "Vivo";
        case TextId::TutLiveText: return "Tus CPS mientras juegas.\nSe pone verde y muestra la\nvelocidad de la asistencia.";
        case TextId::TutTriggerTitle: return "CPS de disparo";
        case TextId::TutTriggerText: return "Con este spam o más, actúa.\nSi paras, recuperas el control.";
        case TextId::TutCpsModeTitle: return "CPS por modo";
        case TextId::TutCpsModeText: return "La rapidez en cada modo.\nMás CPS en onda da un\nzigzag más cerrado.";
        case TextId::TutModesTitle: return "Modos";
        case TextId::TutModesText: return "Toca un modo para que la\nasistencia ayude ahí. Nave,\nonda, OVNI y swing ya van.";
        case TextId::TutWavePathTitle: return "Camino de onda";
        case TextId::TutWavePathText: return "Nivel deja la onda plana.\nSubir y Bajar la inclinan, como\nspam subiendo o bajando.";
        case TextId::TutDoneTitle: return "Todo listo";
        case TextId::TutDoneText: return "Ábrelo con F5 o el botón de\nAlt Flow en la pausa, luego\nspamea un tramo de nave.";
        case TextId::TutDoneMobile: return "Ábrelo con el botón de Alt Flow\nen la pausa, luego spamea\nun tramo de nave.";
        case TextId::TutNext: return "Siguiente";
        case TextId::TutDone: return "Listo";
        case TextId::TutSkip: return "Saltar";

        case TextId::LogProfilesReadFailed: return "no se pudieron leer los perfiles de nivel - copia guardada";
        case TextId::LogProfilesTooLarge: return "perfiles de nivel demasiado grandes - se empezó de cero";
        case TextId::LogTooManyProfiles: return "demasiados perfiles de nivel - este nivel no se guardó";
        case TextId::LogHandedBack: return "control devuelto{} - {:.1f}s - {} clics";
        case TextId::LogSwitchedOff: return " - apagado";
        case TextId::LogModeOff: return " - {} está apagado";
        case TextId::LogTookOver: return "tomó el control a {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", guiando";
        case TextId::LogClimbing: return ", subiendo";
        case TextId::LogFalling: return ", bajando";
        case TextId::LogFlyingStraight: return ", volando recto";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "la copia vieja (alternate.altflow) sigue activa: bórrala, dos asistencias hacen clic a la vez";
        case TextId::LogRestart: return "control devuelto - reinicio - {} clics";
        case TextId::LogComplete: return "control devuelto - fin - {} clics";
        case TextId::LogAssistOn: return "asistencia activada";
        case TextId::LogAssistOff: return "asistencia apagada";
        case TextId::HudClimbing: return "subiendo {} cps";
        case TextId::HudFalling: return "bajando {} cps";
        case TextId::HudStraight: return "recto {} cps";
        case TextId::HudAssist: return "asist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (asistencia apagada)";
        case TextId::HudOffMode: return "  (no en este modo)";

        case TextId::UpdTitle: return "Actualizando Alt Flow";
        case TextId::UpdAvailable: return "Actualización disponible";
        case TextId::UpdLater: return "Luego";
        case TextId::UpdUpdate: return "Actualizar";
        case TextId::UpdStarting: return "Iniciando...";
        case TextId::UpdTapCancel: return "Toca para cancelar la descarga";
        case TextId::UpdCancelledTitle: return "Actualización cancelada";
        case TextId::UpdCancelledStatus: return "La actualización no se instaló";
        case TextId::UpdTapClose: return "Toca para cerrar";
        case TextId::UpdReopen: return "El juego se va a reabrir";
        case TextId::UpdFailedTitle: return "Falló la actualización";
        case TextId::UpdRestartHint: return "Reinicia el juego para terminar la actualización";
        case TextId::UpdProgressWithTotal: return "Descargando: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Descargando: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Actualización completa. Reiniciando en 1 segundo...";
        case TextId::UpdRestartMany: return "Actualización completa. Reiniciando en {} segundos...";
        case TextId::UpdErrFindMod: return "No se encontró el archivo del mod instalado";
        case TextId::UpdErrSave: return "No se pudo guardar la actualización";
        case TextId::UpdErrSavedCheck: return "No se pudo comprobar la actualización guardada";
        case TextId::UpdErrReplace: return "No se pudo cambiar el archivo del mod viejo";
        case TextId::UpdErrRestore: return "No se pudo devolver el archivo del mod viejo";
        case TextId::UpdErrTimeout: return "La descarga falló o agotó el tiempo";
        case TextId::UpdErrCode: return "La descarga falló (código {})";
        case TextId::UpdErrNotMod: return "La descarga no era un archivo de mod";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
