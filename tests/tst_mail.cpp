#include "Mail.h"

#ifdef GLATE_MAIL_PORTAL
#include "fake_portal.h"
#endif

#include <QTest>
#include <QThread>
#include <QUrlQuery>

#include <memory>

using namespace Qt::StringLiterals;
using namespace glate::shell;

class TestMail : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
#ifdef GLATE_MAIL_PORTAL
        m_bus = std::make_unique<glate::tests::PrivateBus>();
        const QString address =
            m_bus->address().isEmpty() ? u"unix:path=/nonexistent/glate-test-bus"_s : m_bus->address();
        qputenv("DBUS_SESSION_BUS_ADDRESS", address.toUtf8());
#endif
    }

    void urlKeepsEveryCharacter()
    {
        const QString body = u"a & b #1 100% 1+1\nn\u00e4chste"_s;
        const QUrl url = mailUrl(u"a@example.org"_s, u"Hi & bye"_s, body);
        QCOMPARE(url.scheme(), u"mailto"_s);
        QCOMPARE(url.path(), u"a@example.org"_s);
        const QUrlQuery query(url);
        QCOMPARE(query.queryItemValue(u"subject"_s, QUrl::FullyDecoded), u"Hi & bye"_s);
        QCOMPARE(query.queryItemValue(u"body"_s, QUrl::FullyDecoded), body);
    }

    void portalGetsRealLineBreaks()
    {
#ifdef GLATE_MAIL_PORTAL
        if (m_bus->address().isEmpty()) {
            QSKIP("dbus-daemon is not installed");
        }
        const glate::tests::FakePortal portal(m_bus->address());
        QVERIFY(portal.isRegistered());
        qputenv("SNAP", "/snap/glate/x1");
        // On its own thread: the call blocks, and the fake portal answers from this one.
        bool opened = false;
        const std::unique_ptr<QThread> caller(QThread::create(
            [&opened] { opened = composeMail(u"a@example.org"_s, u"Hi"_s, u"one\n\ntwo & three"_s); }));
        caller->start();
        QTRY_VERIFY(caller->isFinished());
        qunsetenv("SNAP");
        QVERIFY(opened);
        QCOMPARE(portal.composedMail().value(u"address"_s).toString(), u"a@example.org"_s);
        QCOMPARE(portal.composedMail().value(u"subject"_s).toString(), u"Hi"_s);
        QCOMPARE(portal.composedMail().value(u"body"_s).toString(), u"one\n\ntwo & three"_s);
#else
        QSKIP("no portal on this platform");
#endif
    }

private:
#ifdef GLATE_MAIL_PORTAL
    std::unique_ptr<glate::tests::PrivateBus> m_bus;
#endif
};

QTEST_GUILESS_MAIN(TestMail)
#include "tst_mail.moc"
