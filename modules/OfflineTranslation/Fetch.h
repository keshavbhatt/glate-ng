#pragma once

#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

#include <chrono>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;
class QTcpSocket;

namespace glate::offline {

// One GET that does not wait on a dead address. A server's name can stand for several
// addresses, and Qt tries them one after the other, each for as long as the whole
// request may take. When nothing has arrived after `patience`, every address is tried
// at once and the request goes to the first that answers. Nothing is repeated once the
// first byte is here, so whoever reads the bytes sees one answer.
class Fetch : public QObject
{
    Q_OBJECT

public:
    struct Options
    {
        std::chrono::milliseconds patience{6'000};
        std::chrono::milliseconds timeout{30'000}; // without a byte, for the last try
        // The addresses of a host; the system's own lookup when empty (for tests).
        std::function<QList<QHostAddress>(const QString& host)> addresses;
    };

    Fetch(QNetworkAccessManager* network, const QUrl& url, Options options, QObject* parent = nullptr);
    ~Fetch() override;
    Fetch(const Fetch&) = delete;
    Fetch& operator=(const Fetch&) = delete;
    Fetch(Fetch&&) = delete;
    Fetch& operator=(Fetch&&) = delete;

    // The answer. Only to be read from readyRead() and finished().
    [[nodiscard]] QNetworkReply* reply() const { return m_reply; }
    // Ends it; finished() follows with an error.
    void abort();

Q_SIGNALS:
    void readyRead();
    void finished();

private:
    void send(const QNetworkRequest& request);
    void lookElsewhere();
    void tryAddresses(const QList<QHostAddress>& addresses);
    void sendTo(const QHostAddress& address);
    void dropProbes();

    QPointer<QNetworkAccessManager> m_network;
    Options m_options;
    QNetworkReply* m_reply = nullptr; // null once the access manager took it along
    QTimer m_patience;
    QUrl m_stalled; // where the first try got stuck, after any redirect
    QList<QTcpSocket*> m_probes;
    int m_lookup = -1;
};

} // namespace glate::offline
