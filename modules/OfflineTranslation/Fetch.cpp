#include "Fetch.h"

#include <QHostInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTcpSocket>

#include <utility>

namespace glate::offline {

namespace {

QNetworkRequest requestFor(const QUrl& url, std::chrono::milliseconds timeout)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(timeout);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Glate"));
    return request;
}

} // namespace

Fetch::Fetch(QNetworkAccessManager* network, const QUrl& url, Options options, QObject* parent)
    : QObject(parent)
    , m_network(network)
    , m_options(std::move(options))
{
    m_patience.setSingleShot(true);
    m_patience.setInterval(m_options.patience);
    connect(&m_patience, &QTimer::timeout, this, &Fetch::lookElsewhere);
    send(requestFor(url, m_options.timeout));
    if (!url.host().isEmpty()) {
        m_patience.start();
        // Each server on the way gets the same patience.
        connect(m_reply, &QNetworkReply::redirected, &m_patience, qOverload<>(&QTimer::start));
    }
}

Fetch::~Fetch()
{
    if (m_lookup != -1) {
        QHostInfo::abortHostLookup(m_lookup);
    }
    dropProbes();
    if (m_reply != nullptr) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }
}

void Fetch::abort()
{
    m_patience.stop();
    dropProbes();
    m_reply->abort();
}

void Fetch::send(const QNetworkRequest& request)
{
    m_reply = m_network->get(request);
    connect(m_reply, &QObject::destroyed, this, [this] { m_reply = nullptr; });
    connect(m_reply, &QNetworkReply::readyRead, this, [this] {
        m_patience.stop();
        dropProbes();
        Q_EMIT readyRead();
    });
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        m_patience.stop();
        dropProbes();
        Q_EMIT finished();
    });
}

// The first try goes on meanwhile: a server that is only slow still gets to answer.
void Fetch::lookElsewhere()
{
    m_stalled = m_reply->url();
    const QString host = m_stalled.host();
    if (m_options.addresses) {
        tryAddresses(m_options.addresses(host));
        return;
    }
    m_lookup = QHostInfo::lookupHost(host, this, [this](const QHostInfo& info) {
        m_lookup = -1;
        if (m_reply->isRunning()) {
            tryAddresses(info.addresses());
        }
    });
}

void Fetch::tryAddresses(const QList<QHostAddress>& addresses)
{
    const int port = m_stalled.port(m_stalled.scheme() == u"https" ? 443 : 80);
    for (const QHostAddress& address : addresses) {
        auto* probe = new QTcpSocket(this);
        m_probes.append(probe);
        connect(probe, &QTcpSocket::connected, this, [this, address] {
            dropProbes();
            sendTo(address);
        });
        probe->connectToHost(address, static_cast<quint16>(port));
    }
}

void Fetch::dropProbes()
{
    for (QTcpSocket* probe : std::exchange(m_probes, {})) {
        probe->disconnect(this);
        probe->abort();
        probe->deleteLater();
    }
}

// The same request to one address, still as a request to the host: its name goes into
// the header and is the one the certificate has to be for.
void Fetch::sendTo(const QHostAddress& address)
{
    qInfo("offline models: %s did not answer, trying another of its addresses",
          qUtf8Printable(m_stalled.host()));
    m_reply->disconnect(this);
    m_reply->disconnect(&m_patience);
    m_reply->abort();
    m_reply->deleteLater();

    QUrl url = m_stalled;
    url.setHost(address.toString());
    QNetworkRequest request = requestFor(url, m_options.timeout);
    request.setPeerVerifyName(m_stalled.host());
    request.setRawHeader("Host", m_stalled.authority(QUrl::FullyEncoded | QUrl::RemoveUserInfo).toLatin1());
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false); // it names the host by the address
    send(request);
}

} // namespace glate::offline
