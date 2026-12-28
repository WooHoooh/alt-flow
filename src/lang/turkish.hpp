#pragma once

namespace aa::detail {

inline char const* textTurkish(TextId id) {
    switch (id) {
        case TextId::TabLive: return "Canlı";
        case TextId::TabSpeed: return "Hız";
        case TextId::TabModes: return "Modlar";
        case TextId::TabWave: return "Dalga";
        case TextId::TabSaved: return "Kayıtlı";
        case TextId::TabStats: return "Veri";
        case TextId::TabWinter: return "Kış";
        case TextId::On: return "Açık";
        case TextId::Off: return "Kapalı";
        case TextId::Theme: return "Tema";
        case TextId::ThemeClassic: return "Klasik";
        case TextId::ThemeFrosted: return "Buzlu";
        case TextId::ThemeLiquid: return "Sıvı";
        case TextId::ThemeChristmas: return "Noel";

        case TextId::Spamming: return "Spam";
        case TextId::Watching: return "Bekliyor";
        case TextId::AssistCps: return "Asist CPS";
        case TextId::YourCps: return "Senin CPS";
        case TextId::AssistCpsSending: return "Asist CPS, gönderiyor {:.0f}";
        case TextId::AssistOff: return "Asist kapalı";
        case TextId::TapOnCorner: return "Köşedeki Açık'a dokun";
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
        case TextId::DiagTipsTitle: return "Okumalar hakkında";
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
        case TextId::Sure: return "Emin misin?";
        case TextId::Delete: return "Sil";
        case TextId::NoSavedLevels: return "Henüz kayıtlı seviye yok";
        case TextId::ChangeSettingToSave: return "Bir seviyede ayarı değiştir, burada kaydedilir.";
        case TextId::SavedCps: return "{} CPS";

        case TextId::HintMobile: return "Duraklat menüsünden aç";
        case TextId::HintPc: return "F5 açar, F7 açar veya kapatır";
        case TextId::HintSpeed: return "Hızlar saniyedeki tıklamadır.";
        case TextId::HintModes: return "Sadece seçtiğin modlarda çalışır.";
        case TextId::HintWave: return "Daha uzun tut tırman, kısa tut düş.";
        case TextId::HintSaved: return "Kayıtlı seviyeler bu cihazda kalır.";
        case TextId::HintStats: return "Veriler dokundukça dolar. Yeterli veri olunca bir değer görünür.";
        case TextId::HintWaveControl: return "Doğrudan sen yönlendir: uzun tut tırman, kısa tut düş.";
        case TextId::HintWaveAuto: return "Düz yüksekliği korur, Yukarı ve Aşağı eğer.";
        case TextId::HintActive: return "Spamı bırak veya düğmeyi tut, kontrol geri gelsin.";
        case TextId::HintSavedForLevel: return "Bu seviye için kaydedildi.";
        case TextId::HintWinter: return "Ayarlarınla kaydedilir, seviyeye göre değil.";
        case TextId::Recommended: return "Önerilen";
        case TextId::Save: return "Kaydet";
        case TextId::ResetLevel: return "Seviyeyi sıfırla";
        case TextId::AllSettings: return "Tüm ayarlar";

        case TextId::Snowfall: return "Kar";
        case TextId::SnowMotion: return "Hareket";
        case TextId::SnowGentle: return "Hafif";
        case TextId::SnowClassic: return "Klasik";
        case TextId::SnowHeavy: return "Yoğun";
        case TextId::SnowBlizzard: return "Tipi";
        case TextId::SnowDensity: return "Yoğunluk";
        case TextId::SnowSpeed: return "Hız";
        case TextId::SnowWind: return "Rüzgar";
        case TextId::SnowSize: return "Boyut";
        case TextId::SnowOpacity: return "Opaklık";
        case TextId::SnowLights: return "Işıklar";
        case TextId::SnowDecor: return "Süsler";
        case TextId::SnowQuality: return "Kalite";
        case TextId::QualityLow: return "Düşük";
        case TextId::QualityMedium: return "Orta";
        case TextId::QualityHigh: return "Yüksek";
        case TextId::SnowGlass: return "Cam";

        case TextId::NotifAllCleared: return "Kayıtlı seviyeler silindi";
        case TextId::NotifNothingToClear: return "Silinecek kayıtlı seviye yok";
        case TextId::NotifTapClearAll: return "Tüm kayıtlı seviyeleri silmek için Tümünü sil'e tekrar dokun";
        case TextId::NotifSavedDeleted: return "Kayıtlı seviye silindi";
        case TextId::NotifCouldNotDelete: return "Bu seviye silinemedi";
        case TextId::NotifTapDelete: return "Bu kayıtlı seviyeyi kaldırmak için Sil'e tekrar dokun";
        case TextId::NotifRecommendedApplied: return "Önerilen ayarlar uygulandı";
        case TextId::NotifLevelSaved: return "Seviye profili kaydedildi";
        case TextId::NotifCouldNotSave: return "Bu seviye kaydedilemedi";
        case TextId::NotifTapReset: return "Varsayılanı kullanmak için Seviyeyi sıfırla'ya tekrar dokun";
        case TextId::NotifLevelReset: return "Seviye varsayılana sıfırlandı";
        case TextId::NotifCouldNotReset: return "Bu seviye sıfırlanamadı";
        case TextId::NotifAltFlowOn: return "Alt Flow açık";
        case TextId::NotifAltFlowOff: return "Alt Flow kapalı";
        case TextId::NotifProfileLimit: return "Alt Flow: seviye profili sınırına ulaşıldı";
        case TextId::NotifOldCopy: return "Alt Flow: eski alternate.altflow'u sil, iki kopya birlikte tıklar";

        case TextId::TutQuickTourTitle: return "Hızlı tur";
        case TextId::TutQuickTourText: return "Yeterince hızlı spamla, asist\ndüzenli hızla devralır.\nNasıl çalıştığı böyle.";
        case TextId::TutOnOffTitle: return "Aç / kapa";
        case TextId::TutOnOffText: return "Asisti açar veya kapatır.\nF7 de aynısını yapar.";
        case TextId::TutOnOffMobile: return "Asisti açar veya kapatır.";
        case TextId::TutReplayTitle: return "Tekrar oynat";
        case TextId::TutReplayText: return "Bu turu yeniden görmek için\nistediğin an ?'a dokun.";
        case TextId::TutMoveTitle: return "Paneli taşı";
        case TextId::TutMoveText: return "Tur bitince noktaları veya\nkartın boş bir yerini sürükle,\npaneli taşı.";
        case TextId::TutPagesTitle: return "Sayfalar";
        case TextId::TutPagesText: return "Canlı, Hız, Modlar, Dalga,\nKayıtlı ve Veri. Sayfayı\ndeğiştirmek için birine dokun.";
        case TextId::TutLiveTitle: return "Canlı";
        case TextId::TutLiveText: return "Oynarken CPS'in. Asist\naçıkken yeşile döner ve\nonun hızını gösterir.";
        case TextId::TutActivityTitle: return "Etkinlik";
        case TextId::TutActivityText: return "Her devralma ve bırakma\nburada; süresi ve tıklama\nsayısıyla.";
        case TextId::TutTriggerTitle: return "Tetik CPS";
        case TextId::TutTriggerText: return "Bu kadar hızlı veya daha\nhızlı spamla, devralır. Dur,\nkontrol geri gelsin.";
        case TextId::TutStraightTitle: return "Düz uç";
        case TextId::TutStraightText: return "Gemi, dalga, UFO ve swing\nbaşlangıç yüksekliğini korur,\ndüz uçarsın.";
        case TextId::TutCpsModeTitle: return "Moda göre CPS";
        case TextId::TutCpsModeText: return "Her modda tıklama hızı.\nDaha yüksek dalga CPS'i daha\nsıkı zikzak yapar.";
        case TextId::TutRecommendedTitle: return "Önerilen";
        case TextId::TutRecommendedText: return "Her hızı ve modu önerilen\nayara geri döndürür.";
        case TextId::TutModesTitle: return "Modlar";
        case TextId::TutModesText: return "Asistin yardım etmesini\nistediğin moda dokun. Gemi,\ndalga, UFO ve swing açık.";
        case TextId::TutWaveControlTitle: return "Kontrol edilebilir dalga";
        case TextId::TutWaveControlText: return "Açık: kendi tıklamaların dalgayı\ndoğrudan yönlendirir. Kapalı:\naşağıdaki yol geçerli.";
        case TextId::TutWavePathTitle: return "Dalga yolu";
        case TextId::TutWavePathText: return "Düz dalgayı düz tutar.\nYukarı ve Aşağı eğer, tırmanan\nveya düşen spam gibi.";
        case TextId::TutAngleTitle: return "Açı";
        case TextId::TutAngleText: return "Otomatik Yukarı ve Aşağı\nyollarının dalgayı ne kadar\neğdiği.";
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
