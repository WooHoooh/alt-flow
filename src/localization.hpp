#pragma once

// Languages, the text keys shared by the whole mod, and the font choice that lets every
// language draw its own letters. The words live in src/lang/<language>.hpp, one file per
// language. This header has no Geode dependency, so tests/localization_test.cpp can check it.

#include <string_view>

namespace aa {

enum class Lang { English, PortugueseBR, Spanish, Russian, German, French, Italian, Polish, Turkish };

inline constexpr int kLangCount = 9;

struct LangOption {
    Lang lang;
    char const* key;  // stable saved / setting code
    char const* name; // English name shown in the Geode setting list
};

inline constexpr LangOption kLangOptions[kLangCount] = {
    {Lang::English, "en", "English"},
    {Lang::PortugueseBR, "pt-br", "Portuguese (Brazil)"},
    {Lang::Spanish, "es", "Spanish"},
    {Lang::Russian, "ru", "Russian"},
    {Lang::German, "de", "German"},
    {Lang::French, "fr", "French"},
    {Lang::Italian, "it", "Italian"},
    {Lang::Polish, "pl", "Polish"},
    {Lang::Turkish, "tr", "Turkish"},
};

inline constexpr char const* kDefaultLanguage = "English";

// The language for a setting value. Both the stable code ("pt-br") and the English name
// ("Portuguese (Brazil)") are accepted; anything else falls back to English.
inline Lang langFromKey(std::string_view value) {
    for (auto const& option : kLangOptions) {
        if (value == option.key || value == option.name) return option.lang;
    }
    return Lang::English;
}

inline constexpr char const* langKey(Lang lang) {
    for (auto const& option : kLangOptions) {
        if (option.lang == lang) return option.key;
    }
    return "en";
}

inline constexpr char const* langName(Lang lang) {
    for (auto const& option : kLangOptions) {
        if (option.lang == lang) return option.name;
    }
    return "English";
}

// Every piece of text the player can see. English lives in lang/english.hpp with the rest.
enum class TextId {
    None,
    TabLive,
    TabSpeed,
    TabModes,
    TabWave,
    TabSaved,
    TabStats,
    TabWinter,
    On,
    Off,
    Theme,
    ThemeClassic,
    ThemeFrosted,
    ThemeLiquid,
    ThemeChristmas,

    Spamming,
    Watching,
    AssistCps,
    YourCps,
    AssistCpsSending,
    AssistOff,
    TapOnCorner,
    FlyingStraight,
    SteadyRhythm,
    ModeIsOff,
    TurnItOnInModes,
    SpamCps,
    ToHandItOver,
    CpsOnScreen,
    Activity,
    Clear,
    NothingYet,
    SpamShipSection,

    Behavior,
    CpsByMode,
    TriggerCps,
    Hold,
    GoStraight,
    QuickStart,
    MatchMySpeed,
    OtherModes,

    ModeCube,
    ModeShip,
    ModeBall,
    ModeUfo,
    ModeWave,
    ModeRobot,
    ModeSpider,
    ModeSwing,

    ControllableWave,
    PathLevel,
    PathUp,
    PathDown,
    AngleDegrees,
    PathClimbing,
    PathFalling,

    DiagTapInterval,
    DiagConsistency,
    DiagHoldTime,
    DiagShipDrift,
    DiagOutputRate,
    DiagWaveSteer,
    DiagHandBack,
    DiagTipsTitle,
    DiagTipPlay,
    DiagTipDashes,
    DiagTapCount,
    DiagJitterValue,
    DiagTargetCps,
    DiagNeedTaps,
    DiagInactive,
    DiagHoldHint,
    DiagDriftHint,
    DiagWaveHint,
    DiagHandBackHint,

    SavedLevels,
    ClearAll,
    Sure,
    Delete,
    NoSavedLevels,
    ChangeSettingToSave,
    SavedCps,

    HintMobile,
    HintPc,
    HintSpeed,
    HintModes,
    HintWave,
    HintSaved,
    HintStats,
    HintWaveControl,
    HintWaveAuto,
    HintActive,
    HintSavedForLevel,
    HintWinter,
    Recommended,
    Save,
    ResetLevel,
    AllSettings,

    Snowfall,
    SnowMotion,
    SnowGentle,
    SnowClassic,
    SnowHeavy,
    SnowBlizzard,
    SnowDensity,
    SnowSpeed,
    SnowWind,
    SnowSize,
    SnowOpacity,
    SnowLights,
    SnowDecor,
    SnowQuality,
    QualityLow,
    QualityMedium,
    QualityHigh,
    SnowGlass,

    NotifAllCleared,
    NotifNothingToClear,
    NotifTapClearAll,
    NotifSavedDeleted,
    NotifCouldNotDelete,
    NotifTapDelete,
    NotifRecommendedApplied,
    NotifLevelSaved,
    NotifCouldNotSave,
    NotifTapReset,
    NotifLevelReset,
    NotifCouldNotReset,
    NotifAltFlowOn,
    NotifAltFlowOff,
    NotifProfileLimit,
    NotifOldCopy,

    TutQuickTourTitle,
    TutQuickTourText,
    TutOnOffTitle,
    TutOnOffText,
    TutOnOffMobile,
    TutReplayTitle,
    TutReplayText,
    TutMoveTitle,
    TutMoveText,
    TutPagesTitle,
    TutPagesText,
    TutLiveTitle,
    TutLiveText,
    TutActivityTitle,
    TutActivityText,
    TutTriggerTitle,
    TutTriggerText,
    TutStraightTitle,
    TutStraightText,
    TutCpsModeTitle,
    TutCpsModeText,
    TutRecommendedTitle,
    TutRecommendedText,
    TutModesTitle,
    TutModesText,
    TutWaveControlTitle,
    TutWaveControlText,
    TutWavePathTitle,
    TutWavePathText,
    TutAngleTitle,
    TutAngleText,
    TutDoneTitle,
    TutDoneText,
    TutDoneMobile,
    TutNext,
    TutDone,
    TutSkip,

    LogProfilesReadFailed,
    LogProfilesTooLarge,
    LogTooManyProfiles,
    LogHandedBack,
    LogSwitchedOff,
    LogModeOff,
    LogTookOver,
    LogSteering,
    LogClimbing,
    LogFalling,
    LogFlyingStraight,
    LogModeSwitch,
    LogOldCopy,
    LogRestart,
    LogComplete,
    LogAssistOn,
    LogAssistOff,
    HudClimbing,
    HudFalling,
    HudStraight,
    HudAssist,
    HudCps,
    HudOffAssist,
    HudOffMode,

    UpdTitle,
    UpdAvailable,
    UpdLater,
    UpdUpdate,
    UpdStarting,
    UpdTapCancel,
    UpdCancelledTitle,
    UpdCancelledStatus,
    UpdTapClose,
    UpdReopen,
    UpdFailedTitle,
    UpdRestartHint,
    UpdProgressWithTotal,
    UpdProgressNoTotal,
    UpdRestartOne,
    UpdRestartMany,
    UpdErrFindMod,
    UpdErrSave,
    UpdErrSavedCheck,
    UpdErrReplace,
    UpdErrRestore,
    UpdErrTimeout,
    UpdErrCode,
    UpdErrNotMod,
};

} // namespace aa

#include "lang/english.hpp"
#include "lang/portuguese_br.hpp"
#include "lang/spanish.hpp"
#include "lang/russian.hpp"
#include "lang/german.hpp"
#include "lang/french.hpp"
#include "lang/italian.hpp"
#include "lang/polish.hpp"
#include "lang/turkish.hpp"

namespace aa {

inline char const* text(Lang lang, TextId id) {
    switch (lang) {
        case Lang::PortugueseBR: return detail::textPortugueseBr(id);
        case Lang::Spanish: return detail::textSpanish(id);
        case Lang::Russian: return detail::textRussian(id);
        case Lang::German: return detail::textGerman(id);
        case Lang::French: return detail::textFrench(id);
        case Lang::Italian: return detail::textItalian(id);
        case Lang::Polish: return detail::textPolish(id);
        case Lang::Turkish: return detail::textTurkish(id);
        case Lang::English:
        default: return detail::textEnglish(id);
    }
}

// Every language uses the bundled Inter bitmap fonts: Inter SemiBold for display text and Inter
// Regular for body text, which carry accents, Cyrillic and Turkish letters.
// Geode keeps mod resources in a folder named after the mod ID, so the game finds them only by the
// "mod-id/name" path (what the "..."_spr literal makes). A bare name is searched only in the
// game's own fonts, and CCLabelBMFont::create then returns nullptr.
#ifdef GEODE_MOD_ID
#define AA_FONT_FILE(name) GEODE_MOD_ID "/" name
#else
#define AA_FONT_FILE(name) name
#endif
inline char const* fontFor(Lang, bool display) {
    return display ? AA_FONT_FILE("altflow-display.fnt") : AA_FONT_FILE("altflow-body.fnt");
}
#undef AA_FONT_FILE

// Mode order matches kModes in main.cpp and panel.cpp: cube, ship, ball, ufo, wave, robot, spider, swing.
inline char const* modeText(Lang lang, int mode) {
    static constexpr TextId ids[8] = {
        TextId::ModeCube, TextId::ModeShip, TextId::ModeBall, TextId::ModeUfo,
        TextId::ModeWave, TextId::ModeRobot, TextId::ModeSpider, TextId::ModeSwing,
    };
    if (mode < 0 || mode >= 8) return "";
    return text(lang, ids[mode]);
}

inline char const* modeKeyText(Lang lang, std::string_view key) {
    static constexpr char const* keys[8] = {"cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"};
    for (int i = 0; i < 8; ++i) {
        if (key == keys[i]) return modeText(lang, i);
    }
    return "";
}

} // namespace aa
