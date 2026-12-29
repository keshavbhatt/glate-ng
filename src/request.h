#ifndef REQUEST_H
#define REQUEST_H

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkReply;

// One online translation. Google refuses some of the client names it knows
// (429 or 403) depending on the network, so a refused request is sent again
// under the next name; a connection that fails is tried once more.
class Request : public QObject {
  Q_OBJECT

public:
  explicit Request(QObject *parent = nullptr);

  // The browser the app presents itself as to Google's web services.
  static QString userAgent();

  // For tests: another server, and how long it may stay silent.
  void setEndpoint(const QUrl &endpoint);
  void setTransferTimeout(int milliseconds);

public slots:
  // Language codes as Google writes them; from may be "auto".
  void translate(const QString &from, const QString &to, const QString &text);

signals:
  void requestStarted();
  void requestFinished(QString rep);
  // httpStatus is 0 when the server never answered.
  void downloadError(QString errorString, int httpStatus);

private:
  void send();
  void handleReply(QNetworkReply *reply);

  QUrl m_endpoint;
  int m_timeout;
  QString m_from;
  QString m_to;
  QByteArray m_body;
  int m_refusals = 0;
  bool m_reconnected = false;
};

#endif // REQUEST_H
