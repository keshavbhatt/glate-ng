#include "request.h"

#include "Diagnostics.h"
#include "Logging.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

#include <array>

namespace {

constexpr int kTransferTimeoutMs = 20000;
constexpr int kForbidden = 403;
constexpr int kTooManyRequests = 429;

// All three answer in the same format.
constexpr std::array<const char *, 3> kClients = {"dict-chrome-ex", "at", "gtx"};

// The client that was accepted last, kept while the app runs so that later
// translations do not start with one that is refused.
int s_client = 0;

} // namespace

Request::Request(QObject *parent)
    : QObject(parent),
      m_endpoint(QStringLiteral(
          "https://translate.googleapis.com/translate_a/single")),
      m_timeout(kTransferTimeoutMs) {}

QString Request::userAgent() {
  return QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/159.0.0.0 Safari/537.36");
}

void Request::setEndpoint(const QUrl &endpoint) { m_endpoint = endpoint; }

void Request::setTransferTimeout(int milliseconds) { m_timeout = milliseconds; }

void Request::translate(const QString &from, const QString &to,
                        const QString &text) {
  m_from = from;
  m_to = to;
  // In the body: a URL has room for only a few hundred non-Latin characters.
  m_body = "q=" + QUrl::toPercentEncoding(text);
  m_refusals = 0;
  m_reconnected = false;
  emit requestStarted();
  send();
}

void Request::send() {
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("client"),
                     QString::fromLatin1(kClients.at(static_cast<size_t>(s_client))));
  query.addQueryItem(QStringLiteral("sl"), m_from);
  query.addQueryItem(QStringLiteral("tl"), m_to);
  query.addQueryItem(QStringLiteral("dt"), QStringLiteral("t"));
  QUrl url(m_endpoint);
  url.setQuery(query);

  QNetworkRequest request(url);
  request.setHeader(QNetworkRequest::UserAgentHeader, userAgent());
  request.setHeader(
      QNetworkRequest::ContentTypeHeader,
      QStringLiteral("application/x-www-form-urlencoded;charset=UTF-8"));
  request.setTransferTimeout(m_timeout);

  // A manager per attempt, so that a retry gets a new connection.
  auto *manager = new QNetworkAccessManager(this);
  connect(manager, &QNetworkAccessManager::finished, this,
          [this, manager](QNetworkReply *reply) {
            reply->deleteLater();
            manager->deleteLater();
            handleReply(reply);
          });
  manager->post(request, m_body);
}

void Request::handleReply(QNetworkReply *reply) {
  if (reply->error() == QNetworkReply::NoError) {
    emit requestFinished(QString::fromUtf8(reply->readAll()));
    return;
  }

  const int status =
      reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  const bool refused = status == kTooManyRequests || status == kForbidden;
  if (refused && ++m_refusals < static_cast<int>(kClients.size())) {
    qCInfo(glate::shell::lcNetwork)
        << "client" << kClients.at(static_cast<size_t>(s_client))
        << "refused with status" << status << "- trying the next one";
    s_client = (s_client + 1) % static_cast<int>(kClients.size());
    send();
    return;
  }

  const bool timedOut = reply->error() == QNetworkReply::OperationCanceledError ||
                        reply->error() == QNetworkReply::TimeoutError;
  if (status == 0 && !timedOut && !m_reconnected) {
    m_reconnected = true;
    qCInfo(glate::shell::lcNetwork).noquote()
        << "connection failed, trying once more:"
        << glate::shell::redactUrlQueries(reply->errorString());
    send();
    return;
  }

  emit downloadError(reply->errorString(), status);
}
