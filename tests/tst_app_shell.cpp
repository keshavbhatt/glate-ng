#include "Changelog.h"
#include "Diagnostics.h"
#include "LogSink.h"
#include "Logging.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>

using namespace Qt::StringLiterals;
using namespace glate::shell;

namespace {

constexpr char kMetainfo[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<component type="desktop-application">
  <id>com.example.app</id>
  <description><p>Not a release.</p></description>
  <releases>
    <release version="2.0.0" date="2026-10-22">
      <description>
        <p>Big &amp; better.</p>
        <ul><li>One <code>thing</code></li><li>Two</li></ul>
        <p>Fixed</p><ul><li>Three</li></ul>
      </description>
      <url>https://example.org/2.0.0</url>
    </release>
    <release version="1.0" date="2026-01-01">
      <description><p>First.</p></description>
    </release>
  </releases>
</component>)";

} // namespace

class TestAppShell : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void parsesReleasesInOrder()
    {
        const QList<Release> releases = parseReleases(kMetainfo);
        QCOMPARE(releases.size(), 2);
        QCOMPARE(releases.at(0).version, u"2.0.0"_s);
        QCOMPARE(releases.at(0).date, u"2026-10-22"_s);
        QCOMPARE(releases.at(1).version, u"1.0"_s);
    }

    void notesAreAnIntroAndLists()
    {
        const Release release = parseReleases(kMetainfo).first();
        QCOMPARE(release.intro, u"Big & better."_s);
        QCOMPARE(release.groups.size(), 2);
        QCOMPARE(release.groups.at(0).heading, QString());
        QCOMPARE(release.groups.at(0).items, QStringList({u"One thing"_s, u"Two"_s}));
        QCOMPARE(release.groups.at(1).heading, u"Fixed"_s);
        QCOMPARE(release.groups.at(1).items, QStringList({u"Three"_s}));
    }

    void malformedXmlGivesNoReleases()
    {
        QVERIFY(parseReleases("<releases><release version=\"1\">").isEmpty());
    }

    void bundledMetainfoHasNotesForThisVersion()
    {
        QFile file(QStringLiteral(GLATE_METAINFO_PATH));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QList<Release> releases = parseReleases(file.readAll());
        QVERIFY(!releases.isEmpty());
        QCOMPARE(releases.first().version, QStringLiteral(GLATE_VERSION));
        QVERIFY(!releases.first().intro.isEmpty());
        QVERIFY(!releases.first().groups.isEmpty());
    }

    void whatsNewOnlyAfterAnUpdate()
    {
        QVERIFY(!shouldShowWhatsNew({}, u"1.0"_s));       // first run
        QVERIFY(!shouldShowWhatsNew(u"1.0"_s, u"1.0"_s)); // same version
        QVERIFY(shouldShowWhatsNew(u"0.9"_s, u"1.0"_s));  // updated
    }

    void opensOnTheRunningVersionOrTheNewest()
    {
        const QList<Release> releases = parseReleases(kMetainfo);
        QCOMPARE(releaseIndexFor(releases, u"1.0"_s), 1);
        QCOMPARE(releaseIndexFor(releases, u"3.0"_s), 0);
        QCOMPARE(releaseIndexFor({}, u"1.0"_s), -1);
    }

    void diagnosticsHoldNoHomePath()
    {
        const QString text = diagnosticsText({QDir::homePath() + u"/secret"_s});
        QVERIFY(!text.contains(QDir::homePath()));
        QVERIFY(text.contains(u"~/secret"_s));
        QVERIFY(text.contains(u"Qt "_s));
    }

    void urlQueriesAreDropped()
    {
        const QString message =
            u"Error transferring https://host/translate_a/single?client=gtx&q=secret text - "
            u"server replied: Bad Request"_s;
        const QString redacted = redactUrlQueries(message);
        QVERIFY(!redacted.contains(u"secret"_s));
        QVERIFY(!redacted.contains(u"text"_s));
        QVERIFY(redacted.endsWith(u"server replied: Bad Request"_s));
        QVERIFY(redacted.contains(u"https://host/translate_a/single?..."_s));
        QCOMPARE(redactUrlQueries(u"no url here"_s), u"no url here"_s);

        // HTTP/2 replies have no reason phrase, so Qt words it differently.
        const QString limited = redactUrlQueries(
            u"Error transferring https://host/translate_a/single?client=gtx&q=secret\nmore text - "
            u"server replied with status code 429"_s);
        QVERIFY(!limited.contains(u"secret"_s));
        QVERIFY(!limited.contains(u"text"_s));
        QVERIFY(limited.endsWith(u"server replied with status code 429"_s));
    }

    void shownErrorsNameOnlyTheServer()
    {
        QCOMPARE(urlsToHosts(u"Error transferring https://translate.googleapis.com/translate_a/"
                             "single?client=at&sl=en&tl=de - server replied with status code 429"_s),
                 u"Error transferring translate.googleapis.com - server replied with status code 429"_s);
        QCOMPARE(urlsToHosts(u"Error transferring https://www.google.com:443/speech?text=two words - "
                             "server replied: Bad Request"_s),
                 u"Error transferring www.google.com - server replied: Bad Request"_s);
        QCOMPARE(urlsToHosts(u"Host translate.googleapis.com not found"_s),
                 u"Host translate.googleapis.com not found"_s);
    }

    void issueUrlCarriesTitleAndBody()
    {
        const QUrl url = issueUrl(QUrl(u"https://github.com/o/r/issues/new"_s),
                                  {.title = u"  C++ broke "_s, .description = u"Steps"_s, .details = u"App 1"_s});
        const QUrlQuery query(url);
        QCOMPARE(url.host(), u"github.com"_s);
        QCOMPARE(query.queryItemValue(u"title"_s, QUrl::FullyDecoded), u"C++ broke"_s);
        QCOMPARE(query.queryItemValue(u"body"_s, QUrl::FullyDecoded), u"Steps\n\nApp 1"_s);
        QVERIFY(url.toString(QUrl::FullyEncoded).contains(u"C%2B%2B"_s));
    }

    void aLongReportKeepsItsDetails()
    {
        const QUrl url = issueUrl(QUrl(u"https://github.com/o/r/issues/new"_s),
                                  {.title = u"T"_s, .description = QString(9000, u'\u0416'), .details = u"App 1"_s});
        QVERIFY(url.toString(QUrl::FullyEncoded).size() < 7000);
        QVERIFY(QUrlQuery(url).queryItemValue(u"body"_s, QUrl::FullyDecoded).endsWith(u"App 1"_s));
    }

    void logSinkKeepsLinesAndWritesTheFile()
    {
        LogSink::install();
        LogSink::install(); // idempotent
        const QTemporaryDir dir;
        const QString path = dir.filePath(u"logs/test.log"_s);
        LogSink::setLogFile(path, 400);
        QCOMPARE(LogSink::logFilePath(), path);
        for (int i = 0; i < 20; ++i) {
            qCWarning(lcOffline) << "event" << i;
        }
        const QStringList lines = LogSink::recentLines(3);
        QCOMPARE(lines.size(), 3);
        QVERIFY(lines.last().contains(u"[glate.offline] warning: event 19"_s));
        QVERIFY(QFile::exists(path));
        QVERIFY(QFile::exists(path + u".1"_s)); // rotated past 400 bytes
        LogSink::setLogFile({});
        QVERIFY(LogSink::logFilePath().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestAppShell)
#include "tst_app_shell.moc"
