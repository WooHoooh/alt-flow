#pragma once

namespace aa::detail {

inline char const* textEnglish(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Live";
        case TextId::TabSpeed: return "Speed";
        case TextId::TabModes: return "Modes";
        case TextId::TabSaved: return "Saved";
        case TextId::TabStats: return "Stats";
        case TextId::On: return "On";
        case TextId::Off: return "Off";
        case TextId::Theme: return "Theme";

        case TextId::Spamming: return "Spamming";
        case TextId::AssistCps: return "Assist CPS";
        case TextId::YourCps: return "Your CPS";
        case TextId::AssistCpsSending: return "Assist CPS, sending {:.0f}";
        case TextId::AssistOff: return "Assist is off";
        case TextId::FlyingStraight: return "Flying straight";
        case TextId::SteadyRhythm: return "Steady rhythm";
        case TextId::ModeIsOff: return "{} is off";
        case TextId::TurnItOnInModes: return "Turn it on in Modes";
        case TextId::SpamCps: return "Spam {}+ CPS";
        case TextId::ToHandItOver: return "to hand it over";
        case TextId::CpsOnScreen: return "CPS on screen";
        case TextId::Activity: return "Activity";
        case TextId::Clear: return "Clear";
        case TextId::NothingYet: return "Nothing yet";
        case TextId::SpamShipSection: return "Spam a ship section to see it work.";

        case TextId::Behavior: return "Behavior";
        case TextId::CpsByMode: return "CPS by mode";
        case TextId::TriggerCps: return "Trigger CPS";
        case TextId::Hold: return "Hold";
        case TextId::GoStraight: return "Go straight";
        case TextId::DodgeWalls: return "Dodge walls";
        case TextId::QuickStart: return "Quick start";
        case TextId::MatchMySpeed: return "Match my speed";
        case TextId::OtherModes: return "Other modes";

        case TextId::ModeCube: return "Cube";
        case TextId::ModeShip: return "Ship";
        case TextId::ModeBall: return "Ball";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Wave";
        case TextId::ModeRobot: return "Robot";
        case TextId::ModeSpider: return "Spider";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Controllable wave";
        case TextId::PathLevel: return "Level";
        case TextId::PathUp: return "Up";
        case TextId::PathDown: return "Down";
        case TextId::AngleDegrees: return "Angle (degrees)";
        case TextId::PathClimbing: return "Climbing";
        case TextId::PathFalling: return "Falling";

        case TextId::DiagTapInterval: return "Tap interval";
        case TextId::DiagConsistency: return "Consistency";
        case TextId::DiagHoldTime: return "Hold time";
        case TextId::DiagShipDrift: return "Ship drift";
        case TextId::DiagOutputRate: return "Output CPS";
        case TextId::DiagWaveSteer: return "Wave steer";
        case TextId::DiagHandBack: return "Hand-back";
        case TextId::DiagTipPlay: return "Numbers update while you play.";
        case TextId::DiagTipDashes: return "A reading appears when there is enough data.";
        case TextId::DiagTapCount: return "{} taps";
        case TextId::DiagJitterValue: return "jitter {:.1f} ms";
        case TextId::DiagTargetCps: return "target {:.1f} CPS";
        case TextId::DiagNeedTaps: return "tap a few times";
        case TextId::DiagInactive: return "not active now";
        case TextId::DiagHoldHint: return "average hold";
        case TextId::DiagDriftHint: return "0 = target height";
        case TextId::DiagWaveHint: return "hold share / slope";
        case TextId::DiagHandBackHint: return "time to return control";

        case TextId::SavedLevels: return "Saved levels ({})";
        case TextId::ClearAll: return "Clear all";
        case TextId::Delete: return "Delete";
        case TextId::NoSavedLevels: return "No saved levels yet";
        case TextId::ChangeSettingToSave: return "Change a setting in a level and it saves here.";
        case TextId::SavedCps: return "{} CPS";
        case TextId::TabSettings: return "Settings";
        case TextId::ThisLevel: return "This level";
        case TextId::PanelTitle: return "Panel";
        case TextId::PanelSize: return "Size";
        case TextId::Animations: return "Animations";
        case TextId::Language: return "Language";
        case TextId::CheckUpdates: return "Check for updates";
        case TextId::Keys: return "Keys";
        case TextId::KeyPanel: return "Open the panel";
        case TextId::KeyToggle: return "Turn on or off";
        case TextId::KeyWaiting: return "press a key...";
        case TextId::KeyNone: return "not set";
        case TextId::HandBackQuick: return "Quick";
        case TextId::HandBackOriginal: return "Original";
        case TextId::Cancel: return "Cancel";
        case TextId::ResetAll: return "Reset all settings";
        case TextId::ResetAllText: return "Every setting goes back to how it was at the start.";
        case TextId::ResetLevelText: return "This level goes back to your default settings.";
        case TextId::ClearAllText: return "Every saved level is deleted. This cannot be undone.";

        case TextId::HintModes: return "It only takes over in the modes you pick.";
        case TextId::HintWaveControl: return "You steer directly: hold longer to climb, shorter to fall.";
        case TextId::Recommended: return "Recommended";
        case TextId::Save: return "Save";
        case TextId::ResetLevel: return "Reset level";
        case TextId::AllSettings: return "All settings";

        case TextId::NotifAllCleared: return "All saved levels cleared";
        case TextId::NotifSavedDeleted: return "Saved level deleted";
        case TextId::NotifCouldNotDelete: return "Could not delete this level";
        case TextId::NotifRecommendedApplied: return "Recommended settings applied";
        case TextId::NotifLevelSaved: return "Level profile saved";
        case TextId::NotifCouldNotSave: return "Could not save this level";
        case TextId::NotifLevelReset: return "Level reset to default";
        case TextId::NotifCouldNotReset: return "Could not reset this level";
        case TextId::NotifAltFlowOn: return "Alt Flow on";
        case TextId::NotifAltFlowOff: return "Alt Flow off";
        case TextId::NotifProfileLimit: return "Alt Flow: level profile limit reached";
        case TextId::NotifOldCopy: return "Alt Flow: delete the old alternate.altflow, two copies click at once";

        case TextId::TutQuickTourTitle: return "Quick tour";
        case TextId::TutQuickTourText: return "Spam fast enough and the\nassist takes over at a steady\nspeed. Here's how it works.";
        case TextId::TutLiveTitle: return "Live";
        case TextId::TutLiveText: return "Your CPS while you play. It\nturns green and shows the\nassist's speed when it's on.";
        case TextId::TutTriggerTitle: return "Trigger CPS";
        case TextId::TutTriggerText: return "Spam this fast or faster and\nit takes over. Stop and you\nget control back.";
        case TextId::TutCpsModeTitle: return "CPS by mode";
        case TextId::TutCpsModeText: return "How fast it clicks in each\nmode. Higher wave CPS makes\na tighter zigzag.";
        case TextId::TutModesTitle: return "Modes";
        case TextId::TutModesText: return "Tap a gamemode to let the\nassist help there. Ship, wave,\nUFO and swing start on.";
        case TextId::TutWavePathTitle: return "Wave path";
        case TextId::TutWavePathText: return "Level keeps the wave flat. Up\nand Down tilt it, like climbing\nor falling wave spam.";
        case TextId::TutDoneTitle: return "You're set";
        case TextId::TutDoneText: return "Open this with F5 or the Alt\nFlow button in the pause menu,\nthen spam a ship section.";
        case TextId::TutDoneMobile: return "Open this with the Alt Flow\nbutton in the pause menu, then\nspam a ship section.";
        case TextId::TutNext: return "Next";
        case TextId::TutDone: return "Done";
        case TextId::TutSkip: return "Skip";

        case TextId::LogProfilesReadFailed: return "level profiles could not be read - a backup was kept";
        case TextId::LogProfilesTooLarge: return "level profiles were too large to read - started fresh";
        case TextId::LogTooManyProfiles: return "too many level profiles - this level was not saved";
        case TextId::LogHandedBack: return "handed back{} - {:.1f}s - {} clicks";
        case TextId::LogSwitchedOff: return " - switched off";
        case TextId::LogModeOff: return " - {} is off";
        case TextId::LogTookOver: return "took over at {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", steering";
        case TextId::LogClimbing: return ", climbing";
        case TextId::LogFalling: return ", falling";
        case TextId::LogFlyingStraight: return ", flying straight";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "the old copy (alternate.altflow) is still on: delete it, or two assists click at once";
        case TextId::LogRestart: return "handed back - restart - {} clicks";
        case TextId::LogComplete: return "handed back - complete - {} clicks";
        case TextId::LogAssistOn: return "assist on";
        case TextId::LogAssistOff: return "assist off";
        case TextId::HudClimbing: return "climbing {} cps";
        case TextId::HudFalling: return "falling {} cps";
        case TextId::HudStraight: return "straight {} cps";
        case TextId::HudAssist: return "assist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (assist off)";
        case TextId::HudOffMode: return "  (not this mode)";

        case TextId::UpdTitle: return "Updating Alt Flow";
        case TextId::UpdAvailable: return "Update available";
        case TextId::UpdLater: return "Later";
        case TextId::UpdUpdate: return "Update";
        case TextId::UpdStarting: return "Starting...";
        case TextId::UpdTapCancel: return "Tap to cancel the download";
        case TextId::UpdCancelledTitle: return "Update cancelled";
        case TextId::UpdCancelledStatus: return "The update was not installed";
        case TextId::UpdTapClose: return "Tap to close";
        case TextId::UpdReopen: return "The game will reopen";
        case TextId::UpdFailedTitle: return "Update failed";
        case TextId::UpdRestartHint: return "Restart the game to finish the update";
        case TextId::UpdProgressWithTotal: return "Downloading: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Downloading: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Update complete. Restarting in 1 second...";
        case TextId::UpdRestartMany: return "Update complete. Restarting in {} seconds...";
        case TextId::UpdErrFindMod: return "Could not find the installed mod file";
        case TextId::UpdErrSave: return "Could not save the update";
        case TextId::UpdErrSavedCheck: return "The saved update could not be checked";
        case TextId::UpdErrReplace: return "Could not replace the old mod file";
        case TextId::UpdErrRestore: return "Could not put the old mod file back";
        case TextId::UpdErrTimeout: return "The download failed or timed out";
        case TextId::UpdErrCode: return "The download failed (code {})";
        case TextId::UpdErrNotMod: return "The download was not a mod file";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
