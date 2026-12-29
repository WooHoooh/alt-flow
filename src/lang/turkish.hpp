#pragma once

namespace aa::detail {

inline char const* textTurkish(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Canlı";
        case TextId::TabSpeed: return "Hız";
        case TextId::TabModes: return "Modlar";
        case TextId::TabSaved: return "Kayıtlı";
        case TextId::TabStats: return "Veri";
        case TextId::On: return "Açık";
        case TextId::Off: return "Kapalı";
        case TextId::Theme: return "Tema";

        case TextId::Spamming: return "Spam";
        case TextId::AssistCps: return "Asist CPS";
        case TextId::YourCps: return "Senin CPS";
        case TextId::AssistCpsSending: return "Asist CPS, gönderiyor {:.0f}";
        case TextId::AssistOff: return "Asist kapalı";
        case TextId::FlyingStraight: return "Düz uçuş";
        case TextId::SteadyRhythm: return "Düzenli ritim";
        case TextId::ModeIsOff: return "{} kapalı";
        case TextId::TurnItOnInModes: return "Modlar'da aç";
        case TextId::SpamCps: return "{}+ CPS spamla";
        case TextId::ToHandItOver: return "kontrolü almak için";
        case TextId::CpsOnScreen: return "Ekranda CPS";
        case TextId::Activity: return "Etkinlik";
        case TextId::Clear: return "Temizle";
        case TextId::NothingYet: return "Henüz yok";
        case TextId::SpamShipSection: return "Çalıştığını görmek için gemi bölümü spamla.";

        case TextId::Behavior: return "Davranış";
        case TextId::CpsByMode: return "Moda göre CPS";
        case TextId::TriggerCps: return "Tetik CPS";
        case TextId::Hold: return "Basılı tut";
        case TextId::GoStraight: return "Düz uç";
        case TextId::DodgeWalls: return "Duvarlardan kaç";
        case TextId::QuickStart: return "Hızlı başlangıç";
        case TextId::MatchMySpeed: return "Ritmime uy";
        case TextId::OtherModes: return "Diğer modlar";

        case TextId::ModeCube: return "Küp";
        case TextId::ModeShip: return "Gemi";
        case TextId::ModeBall: return "Top";
        case TextId::ModeUfo: return "UFO";
        case TextId::ModeWave: return "Dalga";
        case TextId::ModeRobot: return "Robot";
        case TextId::ModeSpider: return "Örümcek";
        case TextId::ModeSwing: return "Swing";

        case TextId::ControllableWave: return "Kontrol edilebilir dalga";
        case TextId::PathLevel: return "Düz";
        case TextId::PathUp: return "Yukarı";
        case TextId::PathDown: return "Aşağı";
        case TextId::AngleDegrees: return "Açı (derece)";
        case TextId::PathClimbing: return "Tırmanış";
        case TextId::PathFalling: return "Düşüş";

        case TextId::DiagTapInterval: return "Dokunma aralığı";
        case TextId::DiagConsistency: return "Tutarlılık";
        case TextId::DiagHoldTime: return "Basılı tutma";
        case TextId::DiagShipDrift: return "Gemi kayması";
        case TextId::DiagOutputRate: return "Çıkış CPS";
        case TextId::DiagWaveSteer: return "Dalga yönü";
        case TextId::DiagHandBack: return "Geri verme";
        case TextId::DiagTipPlay: return "Sayılar oynarken güncellenir.";
        case TextId::DiagTipDashes: return "Yeterli veri olunca bir değer görünür.";
        case TextId::DiagTapCount: return "{} dokunuş";
        case TextId::DiagJitterValue: return "sapma {:.1f} ms";
        case TextId::DiagTargetCps: return "hedef {:.1f} CPS";
        case TextId::DiagNeedTaps: return "birkaç kez dokun";
        case TextId::DiagInactive: return "şu an etkin değil";
        case TextId::DiagHoldHint: return "ortalama basış";
        case TextId::DiagDriftHint: return "0 = hedef yükseklik";
        case TextId::DiagWaveHint: return "basış / eğim";
        case TextId::DiagHandBackHint: return "geri verme süresi";

        case TextId::SavedLevels: return "Kayıtlı seviyeler ({})";
        case TextId::ClearAll: return "Tümünü sil";
        case TextId::Delete: return "Sil";
        case TextId::NoSavedLevels: return "Henüz kayıtlı seviye yok";
        case TextId::ChangeSettingToSave: return "Bir seviyede ayarı değiştir, burada kaydedilir.";
        case TextId::SavedCps: return "{} CPS";
        case TextId::TabSettings: return "Ayarlar";
        case TextId::ThisLevel: return "Bu seviye";
        case TextId::PanelTitle: return "Panel";
        case TextId::PanelSize: return "Boyut";
        case TextId::Animations: return "Animasyonlar";
        case TextId::Language: return "Dil";
        case TextId::CheckUpdates: return "Güncellemeleri denetle";
        case TextId::Keys: return "Tuşlar";
        case TextId::KeyPanel: return "Paneli aç";
        case TextId::KeyToggle: return "Aç veya kapat";
        case TextId::KeyWaiting: return "bir tuşa bas...";
        case TextId::KeyNone: return "tuş yok";
        case TextId::HandBackQuick: return "Hızlı";
        case TextId::HandBackOriginal: return "Orijinal";
        case TextId::Cancel: return "İptal";
        case TextId::ResetAll: return "Tüm ayarları sıfırla";
        case TextId::ResetAllText: return "Tüm ayarlar baştaki haline döner.";
        case TextId::ResetLevelText: return "Bu seviye varsayılan ayarlarına döner.";
        case TextId::ClearAllText: return "Kayıtlı tüm seviyeler silinir. Bu geri alınamaz.";

        case TextId::HintModes: return "Sadece seçtiğin modlarda çalışır.";
        case TextId::HintWaveControl: return "Doğrudan sen yönlendir: uzun tut tırman, kısa tut düş.";
        case TextId::Recommended: return "Önerilen";
        case TextId::Save: return "Kaydet";
        case TextId::ResetLevel: return "Seviyeyi sıfırla";
        case TextId::AllSettings: return "Tüm ayarlar";

        case TextId::NotifAllCleared: return "Kayıtlı seviyeler silindi";
        case TextId::NotifSavedDeleted: return "Kayıtlı seviye silindi";
        case TextId::NotifCouldNotDelete: return "Bu seviye silinemedi";
        case TextId::NotifRecommendedApplied: return "Önerilen ayarlar uygulandı";
        case TextId::NotifLevelSaved: return "Seviye profili kaydedildi";
        case TextId::NotifCouldNotSave: return "Bu seviye kaydedilemedi";
        case TextId::NotifLevelReset: return "Seviye varsayılana sıfırlandı";
        case TextId::NotifCouldNotReset: return "Bu seviye sıfırlanamadı";
        case TextId::NotifAltFlowOn: return "Alt Flow açık";
        case TextId::NotifAltFlowOff: return "Alt Flow kapalı";
        case TextId::NotifProfileLimit: return "Alt Flow: seviye profili sınırına ulaşıldı";
        case TextId::NotifOldCopy: return "Alt Flow: eski alternate.altflow'u sil, iki kopya birlikte tıklar";

        case TextId::TutQuickTourTitle: return "Hızlı tur";
        case TextId::TutQuickTourText: return "Yeterince hızlı spamla, asist\ndüzenli hızla devralır.\nNasıl çalıştığı böyle.";
        case TextId::TutLiveTitle: return "Canlı";
        case TextId::TutLiveText: return "Oynarken CPS'in. Asist\naçıkken yeşile döner ve\nonun hızını gösterir.";
        case TextId::TutTriggerTitle: return "Tetik CPS";
        case TextId::TutTriggerText: return "Bu kadar hızlı veya daha\nhızlı spamla, devralır. Dur,\nkontrol geri gelsin.";
        case TextId::TutCpsModeTitle: return "Moda göre CPS";
        case TextId::TutCpsModeText: return "Her modda tıklama hızı.\nDaha yüksek dalga CPS'i daha\nsıkı zikzak yapar.";
        case TextId::TutModesTitle: return "Modlar";
        case TextId::TutModesText: return "Asistin yardım etmesini\nistediğin moda dokun. Gemi,\ndalga, UFO ve swing açık.";
        case TextId::TutWavePathTitle: return "Dalga yolu";
        case TextId::TutWavePathText: return "Düz dalgayı düz tutar.\nYukarı ve Aşağı eğer, tırmanan\nveya düşen spam gibi.";
        case TextId::TutDoneTitle: return "Hazırsın";
        case TextId::TutDoneText: return "F5 veya duraklat menüsündeki\nAlt Flow düğmesiyle aç, sonra\nbir gemi bölümü spamla.";
        case TextId::TutDoneMobile: return "Duraklat menüsündeki Alt Flow\ndüğmesiyle aç, sonra bir\ngemi bölümü spamla.";
        case TextId::TutNext: return "İleri";
        case TextId::TutDone: return "Bitti";
        case TextId::TutSkip: return "Geç";

        case TextId::LogProfilesReadFailed: return "seviye profilleri okunamadı - yedek alındı";
        case TextId::LogProfilesTooLarge: return "seviye profilleri okumak için çok büyük - sıfırdan başlandı";
        case TextId::LogTooManyProfiles: return "çok fazla seviye profili - bu seviye kaydedilmedi";
        case TextId::LogHandedBack: return "kontrol geri verildi{} - {:.1f}s - {} tıklama";
        case TextId::LogSwitchedOff: return " - kapatıldı";
        case TextId::LogModeOff: return " - {} kapalı";
        case TextId::LogTookOver: return "{:.0f} cps ile devraldı - {}{}";
        case TextId::LogSteering: return ", yönlendiriyor";
        case TextId::LogClimbing: return ", tırmanıyor";
        case TextId::LogFalling: return ", düşüyor";
        case TextId::LogFlyingStraight: return ", düz uçuyor";
        case TextId::LogModeSwitch: return "{} -> {} - {:.0f} cps";
        case TextId::LogOldCopy: return "eski kopya (alternate.altflow) hâlâ açık: sil, yoksa iki asist birlikte tıklar";
        case TextId::LogRestart: return "kontrol geri verildi - yeniden başlatma - {} tıklama";
        case TextId::LogComplete: return "kontrol geri verildi - bitiş - {} tıklama";
        case TextId::LogAssistOn: return "asist açık";
        case TextId::LogAssistOff: return "asist kapalı";
        case TextId::HudClimbing: return "tırmanıyor {} cps";
        case TextId::HudFalling: return "düşüyor {} cps";
        case TextId::HudStraight: return "düz {} cps";
        case TextId::HudAssist: return "asist {} cps";
        case TextId::HudCps: return "{} cps{}";
        case TextId::HudOffAssist: return "  (asist kapalı)";
        case TextId::HudOffMode: return "  (bu mod değil)";

        case TextId::UpdTitle: return "Alt Flow güncelleniyor";
        case TextId::UpdAvailable: return "Güncelleme mevcut";
        case TextId::UpdLater: return "Sonra";
        case TextId::UpdUpdate: return "Güncelle";
        case TextId::UpdStarting: return "Başlıyor...";
        case TextId::UpdTapCancel: return "İndirmeyi iptal etmek için dokun";
        case TextId::UpdCancelledTitle: return "Güncelleme iptal edildi";
        case TextId::UpdCancelledStatus: return "Güncelleme kurulmadı";
        case TextId::UpdTapClose: return "Kapatmak için dokun";
        case TextId::UpdReopen: return "Oyun yeniden açılacak";
        case TextId::UpdFailedTitle: return "Güncelleme başarısız";
        case TextId::UpdRestartHint: return "Güncellemeyi bitirmek için oyunu yeniden başlat";
        case TextId::UpdProgressWithTotal: return "İndiriliyor: {}% ({} MB / {} MB) @ {} MB/s";
        case TextId::UpdProgressNoTotal: return "İndiriliyor: {} MB @ {} MB/s";
        case TextId::UpdRestartOne: return "Güncelleme hazır. 1 saniye içinde yeniden başlıyor...";
        case TextId::UpdRestartMany: return "Güncelleme hazır. {} saniye içinde yeniden başlıyor...";
        case TextId::UpdErrFindMod: return "Kurulu mod dosyası bulunamadı";
        case TextId::UpdErrSave: return "Güncelleme kaydedilemedi";
        case TextId::UpdErrSavedCheck: return "Kayıtlı güncelleme denetlenemedi";
        case TextId::UpdErrReplace: return "Eski mod dosyası değiştirilemedi";
        case TextId::UpdErrRestore: return "Eski mod dosyası geri konamadı";
        case TextId::UpdErrTimeout: return "İndirme başarısız veya zaman aşımı";
        case TextId::UpdErrCode: return "İndirme başarısız (kod {})";
        case TextId::UpdErrNotMod: return "İndirilen dosya mod dosyası değildi";

        case TextId::None:
        default: return "";
    }
}

} // namespace aa::detail
