// Auto Detect offline (ADR-014): the languages of short, real sentences.
#include "LanguageDetector.h"

#include <QtTest>

#include <array>

using glate::offline::Detection;
using glate::offline::detectLanguage;

namespace {

struct Sample
{
    const char* code;
    const char* sentence;
    const char* two;
};

// clang-format breaks right-to-left lines anew at every run.
// clang-format off
const std::array kSamples{
    Sample{.code = "en",
           .sentence = "Where can I leave my luggage?",
           .two = "The museum opens at nine. Tickets are sold at the entrance until four in the afternoon.",
    },
    Sample{.code = "fr",
           .sentence = "Où puis-je laisser mes bagages ?",
           .two = "Le musée ouvre à neuf heures. Les billets sont vendus à l'entrée jusqu'à seize heures.",
    },
    Sample{.code = "de",
           .sentence = "Wo kann ich mein Gepäck lassen?",
           .two = "Das Museum öffnet um neun Uhr. Die Karten werden bis sechzehn Uhr am Eingang verkauft.",
    },
    Sample{.code = "es",
           .sentence = "¿Dónde puedo dejar mi equipaje?",
           .two = "El museo abre a las nueve. Las entradas se venden en la puerta hasta las cuatro de la tarde.",
    },
    Sample{.code = "pt",
           .sentence = "Onde posso deixar a minha bagagem?",
           .two = "O museu abre às nove horas. Os bilhetes são vendidos na entrada até às quatro da tarde.",
    },
    Sample{.code = "it",
           .sentence = "Dove posso lasciare i miei bagagli?",
           .two = "Il museo apre alle nove. I biglietti si vendono all'ingresso fino alle quattro del pomeriggio.",
    },
    Sample{.code = "pl",
           .sentence = "Gdzie mogę zostawić bagaż?",
           .two = "Muzeum otwiera się o dziewiątej. Bilety są sprzedawane przy wejściu do czwartej po południu.",
    },
    Sample{.code = "cs",
           .sentence = "Kde si mohu nechat zavazadla?",
           .two = "Muzeum otevírá v devět hodin. Vstupenky se prodávají u vchodu do čtyř hodin odpoledne.",
    },
    Sample{.code = "nl",
           .sentence = "Waar kan ik mijn bagage achterlaten?",
           .two = "Het museum gaat om negen uur open. Kaartjes worden tot vier uur 's middags bij de ingang verkocht.",
    },
    Sample{.code = "sv",
           .sentence = "Var kan jag lämna mitt bagage?",
           .two = "Museet öppnar klockan nio. Biljetter säljs vid ingången fram till klockan fyra på eftermiddagen.",
    },
    Sample{.code = "da",
           .sentence = "Hvor kan jeg stille min bagage?",
           .two = "Museet åbner klokken ni. Billetter sælges ved indgangen indtil klokken fire om eftermiddagen.",
    },
    Sample{.code = "fi",
           .sentence = "Mihin voin jättää matkatavarani?",
           .two = "Museo avataan yhdeksältä. Lippuja myydään sisäänkäynnillä neljään asti iltapäivällä.",
    },
    Sample{.code = "hu",
           .sentence = "Hol hagyhatom a poggyászomat?",
           .two = "A múzeum kilenckor nyit. A jegyeket délután négyig árulják a bejáratnál.",
    },
    Sample{.code = "ro",
           .sentence = "Unde îmi pot lăsa bagajele?",
           .two = "Muzeul se deschide la ora nouă. Biletele se vând la intrare până la ora patru după-amiaza.",
    },
    Sample{.code = "tr",
           .sentence = "Bavulumu nereye bırakabilirim?",
           .two = "Müze saat dokuzda açılıyor. Biletler öğleden sonra dörde kadar girişte satılıyor.",
    },
    Sample{.code = "ru",
           .sentence = "Где я могу оставить багаж?",
           .two = "Музей открывается в девять часов. Билеты продаются у входа до четырёх часов дня.",
    },
    Sample{.code = "uk",
           .sentence = "Де я можу залишити багаж?",
           .two = "Музей відчиняється о дев'ятій годині. Квитки продаються біля входу до четвертої години дня.",
    },
    Sample{.code = "bg",
           .sentence = "Къде мога да оставя багажа си?",
           .two = "Музеят отваря в девет часа. Билетите се продават на входа до четири следобед.",
    },
    Sample{.code = "el",
           .sentence = "Πού μπορώ να αφήσω τις αποσκευές μου;",
           .two = "Το μουσείο ανοίγει στις εννέα. Τα εισιτήρια πωλούνται στην είσοδο μέχρι τις τέσσερις.",
    },
    Sample{.code = "ar",
           .sentence = "أين يمكنني ترك أمتعتي؟",
           .two = "يفتح المتحف في التاسعة. تباع التذاكر عند المدخل حتى الرابعة بعد الظهر.",
    },
    Sample{.code = "fa",
           .sentence = "کجا می‌توانم چمدانم را بگذارم؟",
           .two = "موزه ساعت نه باز می‌شود. بلیت‌ها تا ساعت چهار بعدازظهر در ورودی فروخته می‌شوند.",
    },
    Sample{.code = "iw",
           .sentence = "איפה אפשר להשאיר את המזוודות?",
           .two = "המוזיאון נפתח בתשע. כרטיסים נמכרים בכניסה עד ארבע אחר הצהריים.",
    },
    Sample{.code = "hi",
           .sentence = "मैं अपना सामान कहाँ छोड़ सकता हूँ?",
           .two = "संग्रहालय नौ बजे खुलता है। टिकट शाम चार बजे तक प्रवेश द्वार पर बिकते हैं।",
    },
    Sample{.code = "ja",
           .sentence = "荷物はどこに預けられますか？",
           .two = "美術館は九時に開きます。切符は午後四時まで入口で売っています。",
    },
    Sample{.code = "ko",
           .sentence = "짐을 어디에 맡길 수 있나요?",
           .two = "박물관은 아홉 시에 문을 엽니다. 표는 오후 네 시까지 입구에서 판매합니다.",
    },
    Sample{.code = "zh-CN",
           .sentence = "我可以把行李放在哪里？",
           .two = "博物馆九点开门。门票在入口处出售，直到下午四点。",
    },
};
// clang-format on

} // namespace

class TestLanguageDetector : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void findsTheLanguage();
    void tellsLookalikesApart_data();
    void tellsLookalikesApart();
    void saysWhenItIsNotSure_data();
    void saysWhenItIsNotSure();
    void takesAnyText();
};

// Closely related languages can be taken for each other, so this counts.
void TestLanguageDetector::findsTheLanguage()
{
    int sentences = 0;
    int two = 0;
    for (const Sample& sample : kSamples) {
        const QString code = QString::fromLatin1(sample.code);
        sentences += detectLanguage(QString::fromUtf8(sample.sentence)).language == code ? 1 : 0;
        const Detection longer = detectLanguage(QString::fromUtf8(sample.two));
        two += longer.language == code ? 1 : 0;
        QVERIFY2(!longer.isSure() || longer.language == code, sample.code);
    }
    QCOMPARE_GE(sentences, 24);
    QCOMPARE_GE(two, 25);
}

void TestLanguageDetector::tellsLookalikesApart_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("code");
    QTest::newRow("Norwegian") << QStringLiteral(u"Hvor kan jeg legge igjen bagasjen min?")
                               << QStringLiteral(u"no");
    QTest::newRow("Slovak") << QStringLiteral(u"Kde si môžem nechať batožinu?") << QStringLiteral(u"sk");
    QTest::newRow("Croatian") << QStringLiteral(u"Gdje mogu ostaviti prtljagu?") << QStringLiteral(u"hr");
    QTest::newRow("Catalan") << QStringLiteral(u"On puc deixar el meu equipatge?") << QStringLiteral(u"ca");
    QTest::newRow("Shared characters")
        << QStringLiteral(u"我可以把行李放在哪里？") << QStringLiteral(u"zh-CN");
    QTest::newRow("Traditional Chinese")
        << QStringLiteral(u"博物館九點開門。門票在入口處出售，直到下午四點。") << QStringLiteral(u"zh-TW");
}

void TestLanguageDetector::tellsLookalikesApart()
{
    QFETCH(const QString, text);
    QFETCH(const QString, code);
    QCOMPARE(detectLanguage(text).language, code);
}

void TestLanguageDetector::saysWhenItIsNotSure_data()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("empty") << QString();
    QTest::newRow("one word") << QStringLiteral(u"Taxi");
    QTest::newRow("numbers") << QStringLiteral(u"2026-12-30 14:00");
    QTest::newRow("signs") << QStringLiteral(u"?!? ... :-)");
}

void TestLanguageDetector::saysWhenItIsNotSure()
{
    QFETCH(const QString, text);
    QVERIFY(!detectLanguage(text).isSure());
}

void TestLanguageDetector::takesAnyText()
{
    const QString line = QStringLiteral(u"The museum opens at nine. Tickets are sold at the entrance.\n");
    QCOMPARE(detectLanguage(line.repeated(2000)).language, QStringLiteral(u"en"));
    const Detection broken = detectLanguage(QString(QChar(0xD800)) + QChar(0) + QChar(0xFFFF));
    QVERIFY(!broken.isSure());
    // The likely language comes first in what is offered.
    QCOMPARE(detectLanguage(QStringLiteral(u"Guten Morgen")).candidates.value(0), QStringLiteral(u"de"));
}

QTEST_GUILESS_MAIN(TestLanguageDetector)
#include "tst_language_detector.moc"
