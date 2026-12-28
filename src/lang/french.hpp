#pragma once

namespace aa::detail {

inline char const* textFrench(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Direct";
        case TextId::TabSpeed: return "Rythme";
        case TextId::TabModes: return "Modes";
        case TextId::TabWave: return "Onde";
        case TextId::TabSaved: return "Sauves";
        case TextId::TabStats: return "Stats";
        case TextId::TabWinter: return "Hiver";
        case TextId::On: return "Actif";
        case TextId::Off: return "Inactif";
        case TextId::Theme: return "Thème";
        case TextId::ThemeClassic: return "Classique";
        case TextId::ThemeFrosted: return "Givré";
        case TextId::ThemeLiquid: return "Liquide";
        case TextId::ThemeChristmas: return "Noël";

        case TextId::Spamming: return "Spamme";
        case TextId::Watching: return "En veille";
        case TextId::AssistCps: return "CPS de l'assist";
        case TextId::YourCps: return "Vos CPS";
        case TextId::AssistCpsSending: return "CPS de l'assist, envoi {:.0f}";
        case TextId::AssistOff: return "Assist désactivé";
        case TextId::TapOnCorner: return "Touchez Actif dans le coin";
        case TextId::FlyingStraight: return "Vol droit";
        case TextId::SteadyRhythm: return "Rythme régulier";
        case TextId::ModeIsOff: return "{} est désactivé";
        case TextId::TurnItOnInModes: return "Activez-le dans Modes";
        case TextId::SpamCps: return "Spam de {}+ CPS";
        case TextId::ToHandItOver: return "pour reprendre la main";
        case TextId::CpsOnScreen: return "CPS à l'écran";
        case TextId::Activity: return "Activité";
        case TextId::Clear: return "Effacer";
        case TextId::NothingYet: return "Rien encore";
        case TextId::SpamShipSection: return "Spammez un passage de vaisseau pour voir.";

        case TextId::Behavior: return "Comportement";
        case TextId::CpsByMode: return "CPS par mode";
        case TextId::TriggerCps: return "Seuil CPS";
        case TextId::Hold: return "Maintien";
        case TextId::GoStraight: return "Vol droit";
        case TextId::QuickStart: return "Départ rapide";
        case TextId::MatchMySpeed: return "Suivre mon rythme";
        case TextId::OtherModes: return "Autres modes";

        case TextId::ModeCube: return "Cube";
        case TextId::ModeShip: return "Vaisseau";
        case TextId::ModeBall: return "Balle";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Onde";
        case TextId::ModeRobot: return "Robot";
        case TextId::ModeSpider: return "Araignée";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Onde contrôlable";
        case TextId::PathLevel: return "Droit";
        case TextId::PathUp: return "Monter";
        case TextId::PathDown: return "Descendre";
        case TextId::AngleDegrees: return "Angle (degrés)";
        case TextId::PathClimbing: return "Montée";
        case TextId::PathFalling: return "Descente";

        case TextId::DiagTapInterval: return "Intervalle d'appui";
        case TextId::DiagConsistency: return "Régularité";
        case TextId::DiagHoldTime: return "Durée d'appui";
        case TextId::DiagShipDrift: return "Dérive vaisseau";
        case TextId::DiagOutputRate: return "CPS envoyés";
        case TextId::DiagWaveSteer: return "Direction onde";
        case TextId::DiagHandBack: return "Retour";
        case TextId::DiagTipsTitle: return "Sur les mesures";
        case TextId::DiagTipPlay: return "Les chiffres changent pendant le jeu.";
        case TextId::DiagTipDashes: return "Une mesure apparaît dès qu'il y a assez de données.";
        case TextId::DiagTapCount: return "{} appuis";
        case TextId::DiagJitterValue: return "écart {:.1f} ms";
        case TextId::DiagTargetCps: return "cible {:.1f} CPS";
        case TextId::DiagNeedTaps: return "tapotez quelques fois";
        case TextId::DiagInactive: return "inactif maintenant";
        case TextId::DiagHoldHint: return "appui moyen";
        case TextId::DiagDriftHint: return "0 = hauteur cible";
        case TextId::DiagWaveHint: return "maintien / pente";
        case TextId::DiagHandBackHint: return "temps de retour";

        case TextId::SavedLevels: return "Niveaux sauvegardés ({})";
        case TextId::ClearAll: return "Tout effacer";
        case TextId::Sure: return "Sûr ?";
        case TextId::Delete: return "Supprimer";
        case TextId::NoSavedLevels: return "Aucun niveau sauvegardé";
        case TextId::ChangeSettingToSave: return "Changez un réglage dans un niveau et il est sauvegardé ici.";
        case TextId::SavedCps: return "{} CPS";

        case TextId::HintMobile: return "Ouvrez-le depuis le menu pause";
        case TextId::HintPc: return "F5 l'ouvre, F7 l'active ou le coupe";
        case TextId::HintSpeed: return "Les vitesses sont des clics par seconde.";
        case TextId::HintModes: return "Il n'agit que dans les modes choisis.";
        case TextId::HintWave: return "Tenez plus pour monter, moins pour descendre.";
        case TextId::HintSaved: return "Les niveaux sauvegardés restent sur cet appareil.";
        case TextId::HintStats: return "Les stats se remplissent en tapant. Une mesure apparaît dès qu'il y a assez de données.";
        case TextId::HintWaveControl: return "Vous dirigez direct : tenez plus pour monter, moins pour descendre.";
        case TextId::HintWaveAuto: return "Droit garde la hauteur, Monter et Descendre inclinent.";
        case TextId::HintActive: return "Arrêtez de spammer ou tenez le bouton pour reprendre la main.";
        case TextId::HintSavedForLevel: return "Sauvegardé pour ce niveau.";
        case TextId::HintWinter: return "Enregistré avec vos réglages, pas par niveau.";
        case TextId::Recommended: return "Recommandé";
        case TextId::Save: return "Sauver";
        case TextId::ResetLevel: return "Réinitialiser";
        case TextId::AllSettings: return "Tous les réglages";

        case TextId::Snowfall: return "Neige";
        case TextId::SnowMotion: return "Mouvement";
        case TextId::SnowGentle: return "Douce";
        case TextId::SnowClassic: return "Classique";
        case TextId::SnowHeavy: return "Forte";
        case TextId::SnowBlizzard: return "Blizzard";
        case TextId::SnowDensity: return "Densité";
        case TextId::SnowSpeed: return "Vitesse";
        case TextId::SnowWind: return "Vent";
        case TextId::SnowSize: return "Taille";
        case TextId::SnowOpacity: return "Opacité";
        case TextId::SnowLights: return "Lumières";
        case TextId::SnowDecor: return "Décorations";
        case TextId::SnowQuality: return "Qualité";
        case TextId::QualityLow: return "Basse";
        case TextId::QualityMedium: return "Moyenne";
        case TextId::QualityHigh: return "Haute";
        case TextId::SnowGlass: return "Verre";

        case TextId::NotifAllCleared: return "Niveaux sauvegardés effacés";
        case TextId::NotifNothingToClear: return "Aucun niveau sauvegardé à effacer";
        case TextId::NotifTapClearAll: return "Touchez Tout effacer encore pour supprimer tous les niveaux sauvegardés";
        case TextId::NotifSavedDeleted: return "Niveau sauvegardé supprimé";
        case TextId::NotifCouldNotDelete: return "Impossible de supprimer ce niveau";
        case TextId::NotifTapDelete: return "Touchez Supprimer encore pour retirer ce niveau sauvegardé";
        case TextId::NotifRecommendedApplied: return "Réglages recommandés appliqués";
        case TextId::NotifLevelSaved: return "Profil du niveau sauvegardé";
        case TextId::NotifCouldNotSave: return "Impossible de sauvegarder ce niveau";
        case TextId::NotifTapReset: return "Touchez Réinitialiser encore pour revenir au défaut";
        case TextId::NotifLevelReset: return "Niveau remis par défaut";
        case TextId::NotifCouldNotReset: return "Impossible de réinitialiser ce niveau";
        case TextId::NotifAltFlowOn: return "Alt Flow activé";
        case TextId::NotifAltFlowOff: return "Alt Flow désactivé";
        case TextId::NotifProfileLimit: return "Alt Flow : limite de profils atteinte";
        case TextId::NotifOldCopy: return "Alt Flow : supprimez l'ancien alternate.altflow, deux copies cliquent ensemble";

        case TextId::TutQuickTourTitle: return "Visite rapide";
        case TextId::TutQuickTourText: return "Spammez vite et l'assist prend\nla main à un rythme régulier.\nVoici comment ça marche.";
        case TextId::TutOnOffTitle: return "Actif / inactif";
        case TextId::TutOnOffText: return "Active ou coupe l'assist.\nF7 fait pareil.";
        case TextId::TutOnOffMobile: return "Active ou coupe l'assist.";
        case TextId::TutReplayTitle: return "Revoir";
        case TextId::TutReplayText: return "Touchez ? à tout moment\npour revoir cette visite.";
        case TextId::TutMoveTitle: return "Bouger le panneau";
        case TextId::TutMoveText: return "Après la visite, tirez les points\nou une zone vide de la carte\npour bouger le panneau.";
        case TextId::TutPagesTitle: return "Pages";
        case TextId::TutPagesText: return "Direct, Rythme, Modes, Onde,\nSauves et Stats. Touchez pour\nchanger de page.";
        case TextId::TutLiveTitle: return "Direct";
        case TextId::TutLiveText: return "Vos CPS en jeu. Ils passent au\nvert et montrent le rythme de\nl'assist quand il agit.";
        case TextId::TutActivityTitle: return "Activité";
        case TextId::TutActivityText: return "Chaque prise et reprise\napparaît ici, avec sa durée\net ses clics.";
        case TextId::TutTriggerTitle: return "Seuil CPS";
        case TextId::TutTriggerText: return "Spammez à ce rythme ou plus,\nil prend la main. Arrêtez et\nvous reprenez la main.";
        case TextId::TutStraightTitle: return "Vol droit";
        case TextId::TutStraightText: return "Vaisseau, onde, UFO et swing\ngardent la hauteur de départ,\npour voler droit.";
        case TextId::TutCpsModeTitle: return "CPS par mode";
        case TextId::TutCpsModeText: return "La vitesse de clic par mode.\nPlus de CPS en onde fait\nun zigzag plus serré.";
        case TextId::TutRecommendedTitle: return "Recommandé";
        case TextId::TutRecommendedText: return "Remet chaque vitesse et mode\nsur le réglage recommandé.";
        case TextId::TutModesTitle: return "Modes";
        case TextId::TutModesText: return "Touchez un mode pour que\nl'assist aide dedans. Vaisseau,\nonde, UFO et swing sont prêts.";
        case TextId::TutWaveControlTitle: return "Onde contrôlable";
        case TextId::TutWaveControlText: return "Actif : vos clics dirigent\nl'onde. Inactif : le chemin\nde l'onde s'applique.";
        case TextId::TutWavePathTitle: return "Chemin de l'onde";
        case TextId::TutWavePathText: return "Droit garde l'onde plate.\nMonter et Descendre l'inclinent,\ncomme un spam en pente.";
        case TextId::TutAngleTitle: return "Angle";
        case TextId::TutAngleText: return "À quel point les chemins\nMonter et Descendre inclinent\nl'onde.";
        case TextId::TutDoneTitle: return "Tout est prêt";
        case TextId::TutDoneText: return "Ouvrez avec F5 ou le bouton\nAlt Flow du menu pause, puis\nspammez un vaisseau.";
        case TextId::TutDoneMobile: return "Ouvrez avec le bouton Alt Flow\ndu menu pause, puis spammez\nun vaisseau.";
        case TextId::TutNext: return "Suivant";
        case TextId::TutDone: return "Fini";
        case TextId::TutSkip: return "Passer";

        case TextId::LogProfilesReadFailed: return "profils de niveau illisibles - une copie a été gardée";
        case TextId::LogProfilesTooLarge: return "profils de niveau trop grands - repart de zéro";
        case TextId::LogTooManyProfiles: return "trop de profils de niveau - ce niveau n'a pas été sauvegardé";
        case TextId::LogHandedBack: return "main rendue{} - {:.1f}s - {} clics";
        case TextId::LogSwitchedOff: return " - coupé";
        case TextId::LogModeOff: return " - {} est désactivé";
        case TextId::LogTookOver: return "prise à {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", pilotage";
        case TextId::LogClimbing: return ", montée";
        case TextId::LogFalling: return ", descente";
        case TextId::LogFlyingStraight: return ", vol droit";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "l'ancienne copie (alternate.altflow) est encore active : supprimez-la, sinon deux assists cliquent ensemble";
        case TextId::LogRestart: return "main rendue - redémarrage - {} clics";
        case TextId::LogComplete: return "main rendue - fin - {} clics";
        case TextId::LogAssistOn: return "assist activé";
        case TextId::LogAssistOff: return "assist désactivé";
        case TextId::HudClimbing: return "montée {} cps";
        case TextId::HudFalling: return "descente {} cps";
        case TextId::HudStraight: return "droit {} cps";
        case TextId::HudAssist: return "assist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (assist inactif)";
        case TextId::HudOffMode: return "  (pas ce mode)";

        case TextId::UpdTitle: return "Mise à jour d'Alt Flow";
        case TextId::UpdAvailable: return "Mise à jour disponible";
        case TextId::UpdLater: return "Plus tard";
        case TextId::UpdUpdate: return "Mettre à jour";
        case TextId::UpdStarting: return "Démarrage...";
        case TextId::UpdTapCancel: return "Touchez pour annuler le téléchargement";
        case TextId::UpdCancelledTitle: return "Mise à jour annulée";
        case TextId::UpdCancelledStatus: return "La mise à jour n'a pas été installée";
        case TextId::UpdTapClose: return "Touchez pour fermer";
        case TextId::UpdReopen: return "Le jeu va se rouvrir";
        case TextId::UpdFailedTitle: return "Échec de la mise à jour";
        case TextId::UpdRestartHint: return "Relancez le jeu pour finir la mise à jour";
        case TextId::UpdProgressWithTotal: return "Téléchargement : {}% ({} Mo / {} Mo) @ {} Mo/s";
        case TextId::UpdProgressNoTotal: return "Téléchargement : {} Mo @ {} Mo/s";
        case TextId::UpdRestartOne: return "Mise à jour prête. Redémarrage dans 1 seconde...";
        case TextId::UpdRestartMany: return "Mise à jour prête. Redémarrage dans {} secondes...";
        case TextId::UpdErrFindMod: return "Fichier du mod installé introuvable";
        case TextId::UpdErrSave: return "Impossible d'enregistrer la mise à jour";
        case TextId::UpdErrSavedCheck: return "Impossible de vérifier la mise à jour enregistrée";
        case TextId::UpdErrReplace: return "Impossible de remplacer l'ancien fichier du mod";
        case TextId::UpdErrRestore: return "Impossible de remettre l'ancien fichier du mod";
        case TextId::UpdErrTimeout: return "Le téléchargement a échoué ou expiré";
        case TextId::UpdErrCode: return "Le téléchargement a échoué (code {})";
        case TextId::UpdErrNotMod: return "Le téléchargement n'était pas un fichier de mod";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
