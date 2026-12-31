#include "ModelManager.h"
#include "test_catalog.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

using glate::offline::Fetch;
using glate::offline::ModelManager;
using glate::offline::ModelStore;
using namespace glate::test;

namespace {

void writeFile(const QString& path, const QByteArray& content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

// Answers every request with the file of that name in `folder`; a silent one only
// takes the connection.
class Server : public QTcpServer
{
public:
    explicit Server(QString folder, bool silent = false)
        : m_folder(std::move(folder))
        , m_silent(silent)
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            QTcpSocket* socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] { answer(socket); });
        });
    }

    QByteArray lastRequest;
    int requests = 0;

private:
    void answer(QTcpSocket* socket)
    {
        lastRequest = socket->readAll();
        ++requests;
        if (m_silent) {
            return;
        }
        QFile file(m_folder + QString::fromLatin1(lastRequest.split(' ').value(1)));
        const bool found = file.open(QIODevice::ReadOnly);
        const QByteArray body = found ? file.readAll() : QByteArray();
        socket->write((found ? QByteArray("HTTP/1.1 200 OK") : QByteArray("HTTP/1.1 404 Not Found")) +
                      "\r\nConnection: close\r\nContent-Length: " + QByteArray::number(body.size()) +
                      "\r\n\r\n" + body);
        socket->disconnectFromHost();
    }

    QString m_folder;
    bool m_silent;
};

} // namespace

// Serves a catalogue and its assets from file:// URLs, which Qt Network reads
// through the same reply interface as https.
class TestModelManager : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    QString m_served;
    QUrl m_catalogUrl;

    void publish(const QJsonArray& models)
    {
        writeFile(QDir(m_served).filePath(QStringLiteral("catalog.json")),
                  catalogJson(models, QUrl::fromLocalFile(m_served + u'/').toString()));
    }

private Q_SLOTS:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_served = QDir(m_dir.path()).filePath(QStringLiteral("served"));
        QDir(m_served).removeRecursively();
        QDir(m_dir.path()).removeRecursively();
        QVERIFY(QDir().mkpath(m_served));
        for (const QString& name : {
                 QStringLiteral("model.ende.bin"),
                 QStringLiteral("lex.ende.bin"),
                 QStringLiteral("vocab.ende.spm"),
             }) {
            writeFile(QDir(m_served).filePath(QStringLiteral("x-") + name), name.toUtf8());
        }
        m_catalogUrl = QUrl::fromLocalFile(QDir(m_served).filePath(QStringLiteral("catalog.json")));
        publish({sampleEntry()});
    }

    void fetchesAndCachesTheCatalogue()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        {
            ModelManager manager(&store, m_catalogUrl);
            QSignalSpy changed(&manager, &ModelManager::catalogChanged);
            manager.refreshCatalog();
            QVERIFY(changed.wait());
            QVERIFY(manager.catalog().has_value());
            QCOMPARE(manager.catalog()->models.size(), 1);
        }
        const ModelManager again(&store, m_catalogUrl);
        QVERIFY(again.catalog().has_value());

        const ModelManager elsewhere(&store, QUrl(QStringLiteral("https://example.org/other.json")));
        QVERIFY(!elsewhere.catalog().has_value());
    }

    void installsAVerifiedModel()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store, m_catalogUrl);
        QSignalSpy changed(&manager, &ModelManager::catalogChanged);
        manager.refreshCatalog();
        QVERIFY(changed.wait());

        QSignalSpy installed(&manager, &ModelManager::installed);
        const QSignalSpy progress(&manager, &ModelManager::downloadProgress);
        manager.install(QStringLiteral("en-de"));
        QVERIFY(manager.isQueued(QStringLiteral("en-de")));
        QVERIFY(installed.wait());
        QCOMPARE(installed.first().first().toString(), QStringLiteral("en-de"));
        QVERIFY(!progress.isEmpty());
        QVERIFY(store.find(QStringLiteral("en-de")).has_value());
        QVERIFY(!manager.isQueued(QStringLiteral("en-de")));
        QVERIFY(manager.updatesAvailable().isEmpty());

        const QSignalSpy removed(&manager, &ModelManager::removed);
        QVERIFY(manager.remove(QStringLiteral("en-de")));
        QCOMPARE(removed.size(), 1);
        QVERIFY(!store.find(QStringLiteral("en-de")).has_value());
    }

    void refusesAFileThatDoesNotMatchItsChecksum()
    {
        writeFile(QDir(m_served).filePath(QStringLiteral("x-lex.ende.bin")), "tampered!!!!");
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store, m_catalogUrl);
        QSignalSpy changed(&manager, &ModelManager::catalogChanged);
        manager.refreshCatalog();
        QVERIFY(changed.wait());

        QSignalSpy failed(&manager, &ModelManager::installFailed);
        manager.install(QStringLiteral("en-de"));
        QVERIFY(failed.wait());
        QVERIFY(failed.first().at(1).toString().contains(QStringLiteral("lex.ende.bin")));
        QVERIFY(!store.find(QStringLiteral("en-de")).has_value());
        QVERIFY(!QFileInfo::exists(store.stagingDirectoryFor(QStringLiteral("en-de"))));
    }

    void reportsUpdates()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store, m_catalogUrl);
        QSignalSpy changed(&manager, &ModelManager::catalogChanged);
        manager.refreshCatalog();
        QVERIFY(changed.wait());
        QSignalSpy installed(&manager, &ModelManager::installed);
        manager.install(QStringLiteral("en-de"));
        QVERIFY(installed.wait());

        publish({sampleEntry(QStringLiteral("2.2"))});
        manager.refreshCatalog();
        QVERIFY(changed.wait());
        QCOMPARE(manager.updatesAvailable(), QStringList{QStringLiteral("en-de")});
    }

    // The name leads to an address that never answers; another of its addresses does.
    void goesOnToAnAddressThatAnswers()
    {
        Server dead(m_served, true);
        Server alive(m_served);
        QVERIFY(dead.listen(QHostAddress::LocalHost));
        if (!alive.listen(QHostAddress(QStringLiteral("127.0.0.2")), dead.serverPort())) {
            QSKIP("no second local address here");
        }
        const QString root = QStringLiteral("http://localhost:%1/").arg(dead.serverPort());
        writeFile(QDir(m_served).filePath(QStringLiteral("catalog.json")),
                  catalogJson({sampleEntry()}, root));

        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store, QUrl(root + QStringLiteral("catalog.json")));
        QStringList asked;
        Fetch::Options options;
        // Long enough for Qt to go from ::1, where nobody listens, to 127.0.0.1 on Windows.
        options.patience = std::chrono::milliseconds(800);
        options.addresses = [&asked](const QString& host) {
            asked.append(host);
            return QList<QHostAddress>{QHostAddress(QStringLiteral("127.0.0.2"))};
        };
        manager.setFetchOptions(options);
        QSignalSpy changed(&manager, &ModelManager::catalogChanged);
        const QSignalSpy failed(&manager, &ModelManager::catalogFailed);
        manager.refreshCatalog();
        QVERIFY(changed.wait());
        QVERIFY(failed.isEmpty());
        QCOMPARE(asked, QStringList{QStringLiteral("localhost")});
        QCOMPARE(dead.requests, 1);
        QCOMPARE(alive.requests, 1);
        const QByteArray name = "host: localhost:" + QByteArray::number(dead.serverPort()) + "\r\n";
        QVERIFY2(alive.lastRequest.toLower().contains(name), alive.lastRequest.constData());

        // The files of a language take the same way.
        QSignalSpy installed(&manager, &ModelManager::installed);
        manager.install(QStringLiteral("en-de"));
        QVERIFY(installed.wait());
        QCOMPARE(alive.requests, 4);
    }

    void saysThereIsNoConnectionWhenNoAddressAnswers()
    {
        Server dead(m_served, true);
        QVERIFY(dead.listen(QHostAddress::LocalHost));
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store,
                             QUrl(QStringLiteral("http://localhost:%1/catalog.json").arg(dead.serverPort())));
        Fetch::Options options;
        options.patience = std::chrono::milliseconds(100);
        options.timeout = std::chrono::milliseconds(600);
        options.addresses = [](const QString&) { return QList<QHostAddress>(); };
        manager.setFetchOptions(options);
        QSignalSpy failed(&manager, &ModelManager::catalogFailed);
        manager.refreshCatalog();
        QVERIFY(failed.wait());
        QCOMPARE(failed.first().first().toString(), QStringLiteral("No connection to the server"));
        // And it can be asked again.
        manager.refreshCatalog();
        QVERIFY(failed.wait());
    }

    void ignoresUnknownIds()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store, m_catalogUrl);
        manager.install(QStringLiteral("en-xx"));
        QVERIFY(!manager.isQueued(QStringLiteral("en-xx")));
    }
};

QTEST_GUILESS_MAIN(TestModelManager)
#include "tst_model_manager.moc"
