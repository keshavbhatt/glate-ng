#include "request.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QUrlQuery>

#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

struct Received
{
    QByteArray method;
    QByteArray head;
    QString client;
    QByteArray body;
};

QUrl localUrl(quint16 port)
{
    QUrl url(u"http://127.0.0.1/single"_s);
    url.setPort(port);
    return url;
}

/// Answers each request with the status `answer` returns; 0 drops the connection
/// and a negative one never answers.
class FakeServer : public QTcpServer
{
    Q_OBJECT

public:
    explicit FakeServer(std::function<int(const Received&)> answer)
        : m_answer(std::move(answer))
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            QTcpSocket* socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
        });
        m_listening = listen(QHostAddress::LocalHost);
    }

    [[nodiscard]] bool isReady() const { return m_listening; }
    [[nodiscard]] QUrl url() const { return localUrl(serverPort()); }
    [[nodiscard]] const QList<Received>& received() const { return m_received; }

private:
    void read(QTcpSocket* socket)
    {
        QByteArray& data = m_data[socket];
        data += socket->readAll();
        const qsizetype end = data.indexOf("\r\n\r\n");
        if (end < 0) {
            return;
        }
        const QByteArray head = data.left(end);
        qsizetype length = 0;
        for (const QByteArray& line : head.split('\n')) {
            if (line.toLower().startsWith("content-length:")) {
                length = line.mid(line.indexOf(':') + 1).trimmed().toLongLong();
            }
        }
        if (data.size() < end + 4 + length) {
            return;
        }
        const QList<QByteArray> start = head.left(head.indexOf('\r')).split(' ');
        const QUrlQuery query(QUrl(QString::fromLatin1(start.value(1))));
        const Received request{
            .method = start.value(0),
            .head = head,
            .client = query.queryItemValue(u"client"_s),
            .body = data.mid(end + 4, length),
        };
        m_data.remove(socket);
        m_received.append(request);
        const int status = m_answer(request);
        if (status < 0) {
            return;
        }
        if (status > 0) {
            socket->write("HTTP/1.1 " + QByteArray::number(status) +
                          " X\r\nContent-Length: 2\r\nConnection: close\r\n\r\nok");
        }
        socket->disconnectFromHost();
    }

    std::function<int(const Received&)> m_answer;
    QHash<QTcpSocket*, QByteArray> m_data;
    QList<Received> m_received;
    bool m_listening = false;
};

} // namespace

class TestRequest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void sendsTheWholeTextInTheBody()
    {
        const FakeServer server([](const Received&) { return 200; });
        QVERIFY(server.isReady());
        Request request;
        request.setEndpoint(server.url());
        const QSignalSpy finished(&request, &Request::requestFinished);
        const QString text = u"1+1=2 & 100% #1\n"_s + QString(4900, QChar(0x0416));
        request.translate(u"auto"_s, u"de"_s, text);
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(finished.first().first().toString(), u"ok"_s);
        const Received& sent = server.received().constFirst();
        QCOMPARE(sent.method, QByteArray("POST"));
        QVERIFY(sent.body.startsWith("q="));
        QVERIFY(!sent.body.contains('+'));
        QCOMPARE(QUrl::fromPercentEncoding(sent.body.mid(2)), text);
        QVERIFY(sent.head.contains("sl=auto&tl=de"));
        QVERIFY(sent.head.contains("Chrome/"));
    }

    void aRefusedClientGivesWayToTheNext()
    {
        QString refused;
        const FakeServer server([&refused](const Received& request) {
            if (refused.isEmpty()) {
                refused = request.client;
            }
            return request.client == refused ? 429 : 200;
        });
        Request request;
        request.setEndpoint(server.url());
        const QSignalSpy finished(&request, &Request::requestFinished);
        const QSignalSpy failed(&request, &Request::downloadError);
        const QSignalSpy started(&request, &Request::requestStarted);
        request.translate(u"en"_s, u"de"_s, u"hello"_s);
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(failed.count(), 0);
        QCOMPARE(started.count(), 1);
        QCOMPARE(server.received().size(), 2);

        // The next translation starts with the client that was accepted.
        Request second;
        second.setEndpoint(server.url());
        const QSignalSpy secondFinished(&second, &Request::requestFinished);
        second.translate(u"en"_s, u"de"_s, u"hello"_s);
        QTRY_COMPARE(secondFinished.count(), 1);
        QCOMPARE(server.received().size(), 3);
    }

    void everyClientRefusedReportsTheStatusOnce()
    {
        const FakeServer server([](const Received&) { return 429; });
        Request request;
        request.setEndpoint(server.url());
        const QSignalSpy failed(&request, &Request::downloadError);
        request.translate(u"en"_s, u"de"_s, u"secret"_s);
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.first().at(1).toInt(), 429);
        QVERIFY(!failed.first().at(0).toString().contains(u"secret"_s));
        QCOMPARE(server.received().size(), 3);
        QSet<QString> clients;
        for (const Received& sent : server.received()) {
            clients.insert(sent.client);
        }
        QCOMPARE(clients.size(), 3);
    }

    void otherErrorsAreNotRepeated()
    {
        const FakeServer server([](const Received&) { return 400; });
        Request request;
        request.setEndpoint(server.url());
        const QSignalSpy failed(&request, &Request::downloadError);
        request.translate(u"en"_s, u"de"_s, u"hello"_s);
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.first().at(1).toInt(), 400);
        QCOMPARE(server.received().size(), 1);
    }

    void aFailedConnectionIsTriedOnceMore()
    {
        // A port nobody listens on.
        QTcpServer probe;
        QVERIFY(probe.listen(QHostAddress::LocalHost));
        const QUrl url = localUrl(probe.serverPort());
        probe.close();
        QTest::ignoreMessage(QtInfoMsg, QRegularExpression(u"connection failed, trying once more"_s));
        Request request;
        request.setEndpoint(url);
        const QSignalSpy failed(&request, &Request::downloadError);
        request.translate(u"en"_s, u"de"_s, u"hello"_s);
        // Windows takes two seconds to say that nobody listens.
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 20000);
        QCOMPARE(failed.first().at(1).toInt(), 0);
    }

    void aSilentServerTimesOut()
    {
        const FakeServer server([](const Received&) { return -1; });
        Request request;
        request.setEndpoint(server.url());
        request.setTransferTimeout(200);
        const QSignalSpy failed(&request, &Request::downloadError);
        request.translate(u"en"_s, u"de"_s, u"hello"_s);
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.first().at(1).toInt(), 0);
        QCOMPARE(server.received().size(), 1);
    }
};

QTEST_GUILESS_MAIN(TestRequest)
#include "tst_request.moc"
