#pragma once

namespace aa::detail {

inline char const* textPortugueseBr(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Ao vivo";
        case TextId::TabSpeed: return "Ritmo";
        case TextId::TabModes: return "Modos";
        case TextId::TabSaved: return "Salvos";
        case TextId::TabStats: return "Dados";
        case TextId::On: return "Ligado";
        case TextId::Off: return "Desligado";
        case TextId::Theme: return "Tema";

        case TextId::Spamming: return "Spamando";
        case TextId::AssistCps: return "CPS do assist";
        case TextId::YourCps: return "Seus CPS";
        case TextId::AssistCpsSending: return "CPS do assist, enviando {:.0f}";
        case TextId::AssistOff: return "Assist desligado";
        case TextId::FlyingStraight: return "Voando reto";
        case TextId::SteadyRhythm: return "Ritmo constante";
        case TextId::ModeIsOff: return "{} está desligado";
        case TextId::TurnItOnInModes: return "Ligue em Modos";
        case TextId::SpamCps: return "Spam de {}+ CPS";
        case TextId::ToHandItOver: return "para assumir";
        case TextId::CpsOnScreen: return "CPS na tela";
        case TextId::Activity: return "Atividade";
        case TextId::Clear: return "Limpar";
        case TextId::NothingYet: return "Nada ainda";
        case TextId::SpamShipSection: return "Spame uma parte de nave para ver.";

        case TextId::Behavior: return "Comportamento";
        case TextId::CpsByMode: return "CPS por modo";
        case TextId::TriggerCps: return "CPS de disparo";
        case TextId::Hold: return "Segurar";
        case TextId::GoStraight: return "Voar reto";
        case TextId::DodgeWalls: return "Desviar de paredes";
        case TextId::QuickStart: return "Início rápido";
        case TextId::MatchMySpeed: return "Igualar meu ritmo";
        case TextId::OtherModes: return "Outros modos";

        case TextId::ModeCube: return "Cubo";
        case TextId::ModeShip: return "Nave";
        case TextId::ModeBall: return "Bola";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Onda";
        case TextId::ModeRobot: return "Robô";
        case TextId::ModeSpider: return "Aranha";
        case TextId::ModeSwing: return "Balanço";

        case TextId::ControllableWave: return "Onda controlável";
        case TextId::PathLevel: return "Nível";
        case TextId::PathUp: return "Subir";
        case TextId::PathDown: return "Descer";
        case TextId::AngleDegrees: return "Ângulo (graus)";
        case TextId::PathClimbing: return "Subindo";
        case TextId::PathFalling: return "Caindo";

        case TextId::DiagTapInterval: return "Intervalo de toque";
        case TextId::DiagConsistency: return "Consistência";
        case TextId::DiagHoldTime: return "Tempo de pressão";
        case TextId::DiagShipDrift: return "Deriva da nave";
        case TextId::DiagOutputRate: return "CPS enviados";
        case TextId::DiagWaveSteer: return "Direção da onda";
        case TextId::DiagHandBack: return "Volta do controle";
        case TextId::DiagTipPlay: return "Os números mudam enquanto você joga.";
        case TextId::DiagTipDashes: return "Um valor aparece quando houver dados suficientes.";
        case TextId::DiagTapCount: return "{} toques";
        case TextId::DiagJitterValue: return "oscilação {:.1f} ms";
        case TextId::DiagTargetCps: return "meta {:.1f} CPS";
        case TextId::DiagNeedTaps: return "toque algumas vezes";
        case TextId::DiagInactive: return "inativo agora";
        case TextId::DiagHoldHint: return "tempo médio pressionado";
        case TextId::DiagDriftHint: return "0 = altura alvo";
        case TextId::DiagWaveHint: return "segurar / inclinação";
        case TextId::DiagHandBackHint: return "tempo para devolver";

        case TextId::SavedLevels: return "Níveis salvos ({})";
        case TextId::ClearAll: return "Limpar tudo";
        case TextId::Delete: return "Apagar";
        case TextId::NoSavedLevels: return "Nenhum nível salvo ainda";
        case TextId::ChangeSettingToSave: return "Mude um ajuste em um nível e ele é salvo aqui.";
        case TextId::SavedCps: return "{} CPS";
        case TextId::TabSettings: return "Ajustes";
        case TextId::ThisLevel: return "Este nível";
        case TextId::PanelTitle: return "Painel";
        case TextId::PanelSize: return "Tamanho";
        case TextId::Animations: return "Animações";
        case TextId::Language: return "Idioma";
        case TextId::CheckUpdates: return "Buscar atualizações";
        case TextId::Keys: return "Teclas";
        case TextId::KeyPanel: return "Abrir o painel";
        case TextId::KeyToggle: return "Ligar ou desligar";
        case TextId::KeyWaiting: return "aperte uma tecla...";
        case TextId::KeyNone: return "sem tecla";
        case TextId::HandBackQuick: return "Rápida";
        case TextId::HandBackOriginal: return "Original";
        case TextId::Cancel: return "Cancelar";
        case TextId::ResetAll: return "Redefinir ajustes";
        case TextId::ResetAllText: return "Todos os ajustes voltam a ser como no início.";
        case TextId::ResetLevelText: return "Este nível volta aos seus ajustes padrão.";
        case TextId::ClearAllText: return "Todos os níveis salvos são apagados. Não dá para desfazer.";

        case TextId::HintModes: return "Só assume nos modos que você escolher.";
        case TextId::HintWaveControl: return "Você controla direto: segure mais para subir, menos para cair.";
        case TextId::Recommended: return "Recomendado";
        case TextId::Save: return "Salvar";
        case TextId::ResetLevel: return "Redefinir nível";
        case TextId::AllSettings: return "Todos os ajustes";

        case TextId::NotifAllCleared: return "Níveis salvos apagados";
        case TextId::NotifSavedDeleted: return "Nível salvo apagado";
        case TextId::NotifCouldNotDelete: return "Não foi possível apagar este nível";
        case TextId::NotifRecommendedApplied: return "Ajustes recomendados aplicados";
        case TextId::NotifLevelSaved: return "Perfil do nível salvo";
        case TextId::NotifCouldNotSave: return "Não foi possível salvar este nível";
        case TextId::NotifLevelReset: return "Nível redefinido para o padrão";
        case TextId::NotifCouldNotReset: return "Não foi possível redefinir este nível";
        case TextId::NotifAltFlowOn: return "Alt Flow ligado";
        case TextId::NotifAltFlowOff: return "Alt Flow desligado";
        case TextId::NotifProfileLimit: return "Alt Flow: limite de perfis de nível atingido";
        case TextId::NotifOldCopy: return "Alt Flow: apague o alternate.altflow antigo, duas cópias clicam juntas";

        case TextId::TutQuickTourTitle: return "Tour rápido";
        case TextId::TutQuickTourText: return "Faça spam rápido e o assist\nassume em ritmo constante.\nVeja como funciona.";
        case TextId::TutLiveTitle: return "Ao vivo";
        case TextId::TutLiveText: return "Seus CPS enquanto joga.\nFica verde e mostra o ritmo\ndo assist quando ligado.";
        case TextId::TutTriggerTitle: return "CPS de disparo";
        case TextId::TutTriggerText: return "Com esse spam ou mais, ele\nassume. Pare e você recupera\no controle.";
        case TextId::TutCpsModeTitle: return "CPS por modo";
        case TextId::TutCpsModeText: return "A rapidez em cada modo.\nMais CPS na onda faz um\nzigue-zague mais justo.";
        case TextId::TutModesTitle: return "Modos";
        case TextId::TutModesText: return "Toque num modo para o assist\najudar nele. Nave, onda, UFO\ne balanço já começam ligados.";
        case TextId::TutWavePathTitle: return "Caminho da onda";
        case TextId::TutWavePathText: return "Nível mantém a onda reta.\nSubir e Descer inclinam, como\nspam subindo ou caindo.";
        case TextId::TutDoneTitle: return "Tudo pronto";
        case TextId::TutDoneText: return "Abra com F5 ou o botão do\nAlt Flow no menu de pausa,\ndepois spame uma nave.";
        case TextId::TutDoneMobile: return "Abra com o botão do Alt Flow\nno menu de pausa, depois\nspame uma nave.";
        case TextId::TutNext: return "Próximo";
        case TextId::TutDone: return "Fim";
        case TextId::TutSkip: return "Pular";

        case TextId::LogProfilesReadFailed: return "não foi possível ler os perfis de nível - backup mantido";
        case TextId::LogProfilesTooLarge: return "perfis de nível muito grandes - começou do zero";
        case TextId::LogTooManyProfiles: return "muitos perfis de nível - este nível não foi salvo";
        case TextId::LogHandedBack: return "controle devolvido{} - {:.1f}s - {} cliques";
        case TextId::LogSwitchedOff: return " - desligado";
        case TextId::LogModeOff: return " - {} está desligado";
        case TextId::LogTookOver: return "assumiu com {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", guiando";
        case TextId::LogClimbing: return ", subindo";
        case TextId::LogFalling: return ", caindo";
        case TextId::LogFlyingStraight: return ", voando reto";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "a cópia antiga (alternate.altflow) ainda está ativa: apague-a, ou dois assists clicam juntos";
        case TextId::LogRestart: return "controle devolvido - reinício - {} cliques";
        case TextId::LogComplete: return "controle devolvido - fim - {} cliques";
        case TextId::LogAssistOn: return "assist ligado";
        case TextId::LogAssistOff: return "assist desligado";
        case TextId::HudClimbing: return "subindo {} cps";
        case TextId::HudFalling: return "caindo {} cps";
        case TextId::HudStraight: return "reto {} cps";
        case TextId::HudAssist: return "assist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (assist desligado)";
        case TextId::HudOffMode: return "  (não neste modo)";

        case TextId::UpdTitle: return "Atualizando o Alt Flow";
        case TextId::UpdAvailable: return "Atualização disponível";
        case TextId::UpdLater: return "Depois";
        case TextId::UpdUpdate: return "Atualizar";
        case TextId::UpdStarting: return "Iniciando...";
        case TextId::UpdTapCancel: return "Toque para cancelar o download";
        case TextId::UpdCancelledTitle: return "Atualização cancelada";
        case TextId::UpdCancelledStatus: return "A atualização não foi instalada";
        case TextId::UpdTapClose: return "Toque para fechar";
        case TextId::UpdReopen: return "O jogo vai reabrir";
        case TextId::UpdFailedTitle: return "Falha na atualização";
        case TextId::UpdRestartHint: return "Reinicie o jogo para concluir a atualização";
        case TextId::UpdProgressWithTotal: return "Baixando: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Baixando: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Atualização concluída. Reiniciando em 1 segundo...";
        case TextId::UpdRestartMany: return "Atualização concluída. Reiniciando em {} segundos...";
        case TextId::UpdErrFindMod: return "Não foi possível achar o arquivo do mod instalado";
        case TextId::UpdErrSave: return "Não foi possível salvar a atualização";
        case TextId::UpdErrSavedCheck: return "Não foi possível verificar a atualização salva";
        case TextId::UpdErrReplace: return "Não foi possível trocar o arquivo do mod antigo";
        case TextId::UpdErrRestore: return "Não foi possível restaurar o arquivo do mod antigo";
        case TextId::UpdErrTimeout: return "O download falhou ou expirou";
        case TextId::UpdErrCode: return "O download falhou (código {})";
        case TextId::UpdErrNotMod: return "O download não era um arquivo de mod";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
