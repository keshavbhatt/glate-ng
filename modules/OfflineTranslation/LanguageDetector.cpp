#include "LanguageDetector.h"

#include "Languages.h"

#include <QByteArray>
#include <QStringView>

#include <algorithm>
#include <array>
#include <cstdio> // compact_lang_det.h uses FILE without including it
#include <public/compact_lang_det.h>
#include <public/encodings.h>

namespace glate::offline {

namespace {

// More than this adds nothing to the answer.
constexpr qsizetype kLongestText = 20000;

// Common characters that only traditional Chinese has.
constexpr QStringView kTraditional =
    u"來個們傳價億兩動務區員問單嗎國園圖場壞夢學實寫對師幾廳張從愛憶應據數時書會東條業樂樣機歡歲"
    u"歷氣沒溫灣為無現產畫當發種節絡統經網縣義聯聲聽臺與舊萬藥處號裡見視親覺訂試話該認語說誰課調"
    u"請謝識議護讀變讓讚責貴買費資賣車軟這連進運過達遠適選還邊郵鄉鄰醫針銀鋼錄錢錯鎮鐘鐵長門開間"
    u"閱關陰陽隊階際隨險雖雙離難雲電靜響頁順須預領頭題顏願類風飛飯養餓館馬騎驗體髮鬧魚鳥麗麵麼黃"
    u"點齊龍";

struct Answer
{
    CLD2::Language best = CLD2::UNKNOWN_LANGUAGE;
    std::array<CLD2::Language, 3> top{};
    bool sure = false;
};

Answer ask(const QByteArray& text, int flags)
{
    const CLD2::CLDHints hints{
        .content_language_hint = nullptr,
        .tld_hint = nullptr,
        .encoding_hint = CLD2::UNKNOWN_ENCODING,
        .language_hint = CLD2::UNKNOWN_LANGUAGE,
    };
    Answer answer;
    std::array<int, 3> percent{};
    std::array<double, 3> score{};
    int bytes = 0;
    answer.best = CLD2::ExtDetectLanguageSummary(text.constData(), static_cast<int>(text.size()), true,
                                                 &hints, flags, answer.top.data(), percent.data(),
                                                 score.data(), nullptr, &bytes, &answer.sure);
    return answer;
}

// Empty for "unknown" and for the script-only answers CLD2 gives ("xx-Copt").
QString codeOf(CLD2::Language language)
{
    if (language == CLD2::UNKNOWN_LANGUAGE || language == CLD2::TG_UNKNOWN_LANGUAGE) {
        return {};
    }
    const QString code = QString::fromLatin1(CLD2::LanguageCode(language));
    if (code.startsWith(u"xx")) {
        return {};
    }
    if (code == u"zh") {
        return QStringLiteral("zh-CN");
    }
    return toGlateCode(code); // zh-Hant; iw and no are glate's codes already
}

// CLD2 calls short simplified text traditional when both scripts share its characters.
bool hasTraditional(const QString& text)
{
    return std::ranges::any_of(text, [](QChar character) { return kTraditional.contains(character); });
}

} // namespace

Detection detectLanguage(const QString& text)
{
    const QByteArray utf8 = text.left(kLongestText).toUtf8();
    const auto chinese = [plain = !hasTraditional(text)](const QString& code) {
        return code == u"zh-TW" && plain ? QStringLiteral("zh-CN") : code;
    };
    Detection detection;
    const Answer careful = ask(utf8, 0);
    if (careful.sure) {
        detection.language = chinese(codeOf(careful.best));
    }
    const Answer guess = ask(utf8, CLD2::kCLDFlagBestEffort);
    const auto add = [&detection, &chinese](CLD2::Language language) {
        const QString code = chinese(codeOf(language));
        if (!code.isEmpty() && !detection.candidates.contains(code)) {
            detection.candidates.append(code);
        }
    };
    add(careful.sure ? careful.best : guess.best);
    for (const CLD2::Language language : guess.top) {
        add(language);
    }
    return detection;
}

} // namespace glate::offline
