#include "translationreply.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestTranslationReply : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keepsTheParagraphsOfTheSource()
    {
        const auto pairs = translationreply::sentences(
            uR"([[["Buen día. ","Good day. "],["El tren sale.\n\n","The train leaves.\n\n"],["Gracias.","Thanks."]],null,"en"])"_s);
        QCOMPARE(pairs.size(), 3);
        QCOMPARE(pairs.at(1), (QStringList{u"El tren sale.\n\n"_s, u"The train leaves.\n\n"_s}));
        QCOMPARE(translationreply::text(pairs), u"Buen día. El tren sale.\n\nGracias."_s);
    }

    void readsOnlyTheSentences()
    {
        const auto pairs = translationreply::sentences(uR"([[["Hallo","Hello"]],null,"en",[["x","y"]]])"_s);
        QCOMPARE(translationreply::text(pairs), u"Hallo"_s);
    }

    void namesTheLanguageItFound()
    {
        QCOMPARE(translationreply::detected(uR"([[["Hello","Hallo"]],null,"de"])"_s), u"de"_s);
        QCOMPARE(translationreply::detected(uR"([[["Hello","x"]],null,"jw"])"_s), u"jv"_s);
        QVERIFY(translationreply::detected(uR"([[["Hello","Hallo"]]])"_s).isEmpty());
        QVERIFY(translationreply::detected(QString()).isEmpty());
    }

    void offlineLinesComeBackAsTheyWere()
    {
        const QList<QStringList> lines{{u"Eins"_s, u"One"_s}, {QString(), QString()}, {u"Zwei"_s, u"Two"_s}};
        const auto pairs = translationreply::sentences(translationreply::fromLines(lines));
        QCOMPARE(translationreply::text(pairs), u"Eins\n\nZwei"_s);
        QCOMPARE(pairs.size(), 3);
    }

    void otherAnswersAreEmpty_data()
    {
        QTest::addColumn<QString>("reply");
        QTest::newRow("nothing") << QString();
        QTest::newRow("a web page") << u"<html></html>"_s;
        QTest::newRow("no sentences") << u"[null,null,\"en\"]"_s;
        QTest::newRow("an object") << u"{\"error\":1}"_s;
    }

    void otherAnswersAreEmpty()
    {
        QFETCH(const QString, reply);
        QVERIFY(translationreply::sentences(reply).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestTranslationReply)
#include "tst_translation_reply.moc"
