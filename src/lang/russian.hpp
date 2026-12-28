#pragma once

namespace aa::detail {

inline char const* textRussian(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Живое";
        case TextId::TabSpeed: return "Темп";
        case TextId::TabModes: return "Режимы";
        case TextId::TabWave: return "Волна";
        case TextId::TabSaved: return "Сохран.";
        case TextId::TabStats: return "Стат.";
        case TextId::TabWinter: return "Зима";
        case TextId::On: return "Вкл";
        case TextId::Off: return "Выкл";
        case TextId::Theme: return "Тема";
        case TextId::ThemeClassic: return "Классика";
        case TextId::ThemeFrosted: return "Матовый";
        case TextId::ThemeLiquid: return "Жидкий";
        case TextId::ThemeChristmas: return "Рождество";

        case TextId::Spamming: return "Спамит";
        case TextId::Watching: return "Ждёт";
        case TextId::AssistCps: return "CPS ассиста";
        case TextId::YourCps: return "Ваши CPS";
        case TextId::AssistCpsSending: return "CPS ассиста, шлёт {:.0f}";
        case TextId::AssistOff: return "Ассист выключен";
        case TextId::TapOnCorner: return "Нажмите Вкл в углу";
        case TextId::FlyingStraight: return "Ровный полёт";
        case TextId::SteadyRhythm: return "Ровный ритм";
        case TextId::ModeIsOff: return "{} выкл.";
        case TextId::TurnItOnInModes: return "Включите в Режимах";
        case TextId::SpamCps: return "Спамьте от {}+ CPS";
        case TextId::ToHandItOver: return "чтобы вернуть контроль";
        case TextId::CpsOnScreen: return "CPS на экране";
        case TextId::Activity: return "Журнал";
        case TextId::Clear: return "Очистить";
        case TextId::NothingYet: return "Пока пусто";
        case TextId::SpamShipSection: return "Спамьте участок корабля, чтобы увидеть.";

        case TextId::Behavior: return "Поведение";
        case TextId::CpsByMode: return "CPS по режимам";
        case TextId::TriggerCps: return "Порог CPS";
        case TextId::Hold: return "Удержание";
        case TextId::GoStraight: return "Ровный полёт";
        case TextId::QuickStart: return "Быстрый старт";
        case TextId::MatchMySpeed: return "Под мой темп";
        case TextId::OtherModes: return "Другие режимы";

        case TextId::ModeCube: return "Куб";
        case TextId::ModeShip: return "Корабль";
        case TextId::ModeBall: return "Шар";
        case TextId::ModeUfo: return "НЛО";
        case TextId::ModeWave: return "Волна";
        case TextId::ModeRobot: return "Робот";
        case TextId::ModeSpider: return "Паук";
        case TextId::ModeSwing: return "Свинг";

        case TextId::ControllableWave: return "Управляемая волна";
        case TextId::PathLevel: return "Ровно";
        case TextId::PathUp: return "Вверх";
        case TextId::PathDown: return "Вниз";
        case TextId::AngleDegrees: return "Угол (градусы)";
        case TextId::PathClimbing: return "Подъём";
        case TextId::PathFalling: return "Спуск";

        case TextId::DiagTapInterval: return "Интервал нажатий";
        case TextId::DiagConsistency: return "Стабильность";
        case TextId::DiagHoldTime: return "Время удержания";
        case TextId::DiagShipDrift: return "Снос корабля";
        case TextId::DiagOutputRate: return "Частота CPS";
        case TextId::DiagWaveSteer: return "Курс волны";
        case TextId::DiagHandBack: return "Возврат";
        case TextId::DiagTipsTitle: return "О показателях";
        case TextId::DiagTipPlay: return "Числа обновляются во время игры.";
        case TextId::DiagTipDashes: return "Значение появится, когда данных станет достаточно.";
        case TextId::DiagTapCount: return "{} нажатий";
        case TextId::DiagJitterValue: return "разброс {:.1f} мс";
        case TextId::DiagTargetCps: return "цель {:.1f} CPS";
        case TextId::DiagNeedTaps: return "нажмите пару раз";
        case TextId::DiagInactive: return "сейчас неактивно";
        case TextId::DiagHoldHint: return "среднее удержание";
        case TextId::DiagDriftHint: return "0 = нужная высота";
        case TextId::DiagWaveHint: return "удержание / наклон";
        case TextId::DiagHandBackHint: return "время до возврата";

        case TextId::SavedLevels: return "Сохранено ({})";
        case TextId::ClearAll: return "Очистить всё";
        case TextId::Sure: return "Точно?";
        case TextId::Delete: return "Удалить";
        case TextId::NoSavedLevels: return "Пока нет сохранений";
        case TextId::ChangeSettingToSave: return "Измените настройку в уровне, и он сохранится здесь.";
        case TextId::SavedCps: return "{} CPS";

        case TextId::HintMobile: return "Откройте из меню паузы";
        case TextId::HintPc: return "F5 открывает, F7 включает и выключает";
        case TextId::HintSpeed: return "Скорости — клики в секунду.";
        case TextId::HintModes: return "Работает только в выбранных режимах.";
        case TextId::HintWave: return "Держите дольше — вверх, короче — вниз.";
        case TextId::HintSaved: return "Сохранения остаются на этом устройстве.";
        case TextId::HintStats: return "Статистика растёт при нажатиях. Значение появится, когда данных станет достаточно.";
        case TextId::HintWaveControl: return "Вы ведёте сами: держите дольше — вверх, короче — вниз.";
        case TextId::HintWaveAuto: return "Ровно держит высоту, Вверх и Вниз наклоняют.";
        case TextId::HintActive: return "Хватит спамить или зажмите кнопку, чтобы вернуть контроль.";
        case TextId::HintSavedForLevel: return "Сохранено для этого уровня.";
        case TextId::HintWinter: return "Хранится с настройками, не для уровня.";
        case TextId::Recommended: return "Рекоменд.";
        case TextId::Save: return "Сохранить";
        case TextId::ResetLevel: return "Сбросить уровень";
        case TextId::AllSettings: return "Все настройки";

        case TextId::Snowfall: return "Снег";
        case TextId::SnowMotion: return "Движение";
        case TextId::SnowGentle: return "Лёгкий";
        case TextId::SnowClassic: return "Обычный";
        case TextId::SnowHeavy: return "Сильный";
        case TextId::SnowBlizzard: return "Метель";
        case TextId::SnowDensity: return "Плотность";
        case TextId::SnowSpeed: return "Скорость";
        case TextId::SnowWind: return "Ветер";
        case TextId::SnowSize: return "Размер";
        case TextId::SnowOpacity: return "Яркость";
        case TextId::SnowLights: return "Гирлянда";
        case TextId::SnowDecor: return "Украшения";
        case TextId::SnowQuality: return "Качество";
        case TextId::QualityLow: return "Низкое";
        case TextId::QualityMedium: return "Среднее";
        case TextId::QualityHigh: return "Высокое";
        case TextId::SnowGlass: return "Стекло";

        case TextId::NotifAllCleared: return "Сохранения очищены";
        case TextId::NotifNothingToClear: return "Нет сохранений для очистки";
        case TextId::NotifTapClearAll: return "Нажмите Очистить всё ещё раз, чтобы удалить все сохранения";
        case TextId::NotifSavedDeleted: return "Сохранение удалено";
        case TextId::NotifCouldNotDelete: return "Не удалось удалить уровень";
        case TextId::NotifTapDelete: return "Нажмите Удалить ещё раз, чтобы убрать это сохранение";
        case TextId::NotifRecommendedApplied: return "Рекомендуемые настройки применены";
        case TextId::NotifLevelSaved: return "Профиль уровня сохранён";
        case TextId::NotifCouldNotSave: return "Не удалось сохранить уровень";
        case TextId::NotifTapReset: return "Нажмите Сбросить уровень ещё раз для настроек по умолчанию";
        case TextId::NotifLevelReset: return "Уровень сброшен по умолчанию";
        case TextId::NotifCouldNotReset: return "Не удалось сбросить уровень";
        case TextId::NotifAltFlowOn: return "Alt Flow включён";
        case TextId::NotifAltFlowOff: return "Alt Flow выключен";
        case TextId::NotifProfileLimit: return "Alt Flow: достигнут лимит профилей уровней";
        case TextId::NotifOldCopy: return "Alt Flow: удалите старый alternate.altflow, две копии кликают вместе";

        case TextId::TutQuickTourTitle: return "Быстрый тур";
        case TextId::TutQuickTourText: return "Спамьте быстро, и ассист\nвозьмёт ровный темп.\nВот как это работает.";
        case TextId::TutOnOffTitle: return "Вкл / выкл";
        case TextId::TutOnOffText: return "Включает и выключает ассист.\nF7 тоже работает.";
        case TextId::TutOnOffMobile: return "Включает и выключает ассист.";
        case TextId::TutReplayTitle: return "Повтор";
        case TextId::TutReplayText: return "Нажмите ? в любой момент,\nчтобы пройти тур снова.";
        case TextId::TutMoveTitle: return "Двигать панель";
        case TextId::TutMoveText: return "После тура тяните за точки\nили пустое место карточки,\nчтобы двигать панель.";
        case TextId::TutPagesTitle: return "Страницы";
        case TextId::TutPagesText: return "Живое, Темп, Режимы, Волна,\nСохран. и Стат. Нажмите,\nчтобы сменить страницу.";
        case TextId::TutLiveTitle: return "Живое";
        case TextId::TutLiveText: return "Ваши CPS в игре. Становятся\nзелёными и показывают темп\nассиста, когда он включён.";
        case TextId::TutActivityTitle: return "Журнал";
        case TextId::TutActivityText: return "Каждый захват и возврат\nвидны здесь: время и число\nкликов.";
        case TextId::TutTriggerTitle: return "Порог CPS";
        case TextId::TutTriggerText: return "Спамьте так или быстрее —\nассист включится. Стоп — и\nуправление вернётся.";
        case TextId::TutStraightTitle: return "Ровный полёт";
        case TextId::TutStraightText: return "Корабль, волна, НЛО и свинг\nдержат высоту старта,\nчтобы лететь ровно.";
        case TextId::TutCpsModeTitle: return "CPS по режимам";
        case TextId::TutCpsModeText: return "Скорость кликов в каждом\nрежиме. Больше CPS волны —\nкруче зигзаг.";
        case TextId::TutRecommendedTitle: return "Рекоменд.";
        case TextId::TutRecommendedText: return "Возвращает все скорости\nи режимы к рекомендуемым.";
        case TextId::TutModesTitle: return "Режимы";
        case TextId::TutModesText: return "Нажмите режим, чтобы ассист\nпомогал в нём. Корабль,\nволна, НЛО и свинг включены.";
        case TextId::TutWaveControlTitle: return "Управляемая волна";
        case TextId::TutWaveControlText: return "Вкл: ваши клики ведут волну\nнапрямую. Выкл: работает\nпуть волны ниже.";
        case TextId::TutWavePathTitle: return "Путь волны";
        case TextId::TutWavePathText: return "Ровно держит волну прямо.\nВверх и Вниз наклоняют, как\nспам вверх или вниз.";
        case TextId::TutAngleTitle: return "Угол";
        case TextId::TutAngleText: return "Насколько пути Вверх и Вниз\nнаклоняют волну.";
        case TextId::TutDoneTitle: return "Готово";
        case TextId::TutDoneText: return "Откройте по F5 или кнопкой\nAlt Flow в меню паузы, затем\nспамьте участок корабля.";
        case TextId::TutDoneMobile: return "Откройте кнопкой Alt Flow\nв меню паузы, затем спамьте\nучасток корабля.";
        case TextId::TutNext: return "Далее";
        case TextId::TutDone: return "Готово";
        case TextId::TutSkip: return "Пропуск";

        case TextId::LogProfilesReadFailed: return "не удалось прочитать профили уровней - сохранена копия";
        case TextId::LogProfilesTooLarge: return "профили уровней слишком большие - начато заново";
        case TextId::LogTooManyProfiles: return "слишком много профилей уровней - уровень не сохранён";
        case TextId::LogHandedBack: return "управление возвращено{} - {:.1f}с - {} кликов";
        case TextId::LogSwitchedOff: return " - выключено";
        case TextId::LogModeOff: return " - {} выкл.";
        case TextId::LogTookOver: return "взял управление на {:.0f} cps - {}{}";
        case TextId::LogSteering: return ", ведёт";
        case TextId::LogClimbing: return ", подъём";
        case TextId::LogFalling: return ", спуск";
        case TextId::LogFlyingStraight: return ", ровный полёт";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "старая копия (alternate.altflow) всё ещё включена: удалите её, иначе две копии кликают вместе";
        case TextId::LogRestart: return "управление возвращено - рестарт - {} кликов";
        case TextId::LogComplete: return "управление возвращено - финиш - {} кликов";
        case TextId::LogAssistOn: return "ассист включён";
        case TextId::LogAssistOff: return "ассист выключен";
        case TextId::HudClimbing: return "подъём {} cps";
        case TextId::HudFalling: return "спуск {} cps";
        case TextId::HudStraight: return "ровно {} cps";
        case TextId::HudAssist: return "ассист {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (ассист выкл.)";
        case TextId::HudOffMode: return "  (не этот режим)";

        case TextId::UpdTitle: return "Обновление Alt Flow";
        case TextId::UpdAvailable: return "Доступно обновление";
        case TextId::UpdLater: return "Позже";
        case TextId::UpdUpdate: return "Обновить";
        case TextId::UpdStarting: return "Запуск...";
        case TextId::UpdTapCancel: return "Нажмите, чтобы отменить загрузку";
        case TextId::UpdCancelledTitle: return "Обновление отменено";
        case TextId::UpdCancelledStatus: return "Обновление не установлено";
        case TextId::UpdTapClose: return "Нажмите, чтобы закрыть";
        case TextId::UpdReopen: return "Игра откроется заново";
        case TextId::UpdFailedTitle: return "Ошибка обновления";
        case TextId::UpdRestartHint: return "Перезапустите игру, чтобы завершить обновление";
        case TextId::UpdProgressWithTotal: return "Загрузка: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "Загрузка: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Обновление готово. Перезапуск через 1 секунду...";
        case TextId::UpdRestartMany: return "Обновление готово. Перезапуск через {} секунд...";
        case TextId::UpdErrFindMod: return "Не найден файл установленного мода";
        case TextId::UpdErrSave: return "Не удалось сохранить обновление";
        case TextId::UpdErrSavedCheck: return "Не удалось проверить сохранённое обновление";
        case TextId::UpdErrReplace: return "Не удалось заменить старый файл мода";
        case TextId::UpdErrRestore: return "Не удалось вернуть старый файл мода";
        case TextId::UpdErrTimeout: return "Загрузка не удалась или истекло время";
        case TextId::UpdErrCode: return "Загрузка не удалась (код {})";
        case TextId::UpdErrNotMod: return "Загруженный файл не является модом";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
