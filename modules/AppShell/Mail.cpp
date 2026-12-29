#include "Mail.h"

#include "Diagnostics.h"

#include <QDesktopServices>
#include <QStringList>

#ifdef GLATE_MAIL_PORTAL
#include <QDBusConnection>
#include <QDBusMessage>
#include <QVariantMap>
#endif

using namespace Qt::StringLiterals;

namespace glate::shell {

namespace {

#ifdef GLATE_MAIL_PORTAL
constexpr int kPortalTimeoutMs = 5000;

bool composeWithPortal(const QString& address, const QString& subject, const QString& body)
{
    QVariantMap options;
    if (!address.isEmpty()) {
        options.insert(u"address"_s, address);
    }
    if (!subject.isEmpty()) {
        options.insert(u"subject"_s, subject);
    }
    options.insert(u"body"_s, body);
    QDBusMessage message = QDBusMessage::createMethodCall(
        u"org.freedesktop.portal.Desktop"_s, u"/org/freedesktop/portal/desktop"_s,
        u"org.freedesktop.portal.Email"_s, u"ComposeEmail"_s);
    message << QString() << options;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, kPortalTimeoutMs);
    return reply.type() == QDBusMessage::ReplyMessage;
}
#endif

} // namespace

QUrl mailUrl(const QString& address, const QString& subject, const QString& body)
{
    const auto encoded = [](const QString& text) {
        return QString::fromLatin1(QUrl::toPercentEncoding(text));
    };
    QStringList query;
    if (!subject.isEmpty()) {
        query.append(u"subject="_s + encoded(subject));
    }
    if (!body.isEmpty()) {
        query.append(u"body="_s + encoded(body));
    }
    QUrl url(u"mailto:"_s + address);
    url.setQuery(query.join(u'&'));
    return url;
}

bool composeMail(const QString& address, const QString& subject, const QString& body)
{
#ifdef GLATE_MAIL_PORTAL
    // In a sandbox QDesktopServices hands mailto links to the same portal, but with
    // line breaks left as "%0A" in the message.
    if (packageType() != u"none"_s && composeWithPortal(address, subject, body)) {
        return true;
    }
#endif
    return QDesktopServices::openUrl(mailUrl(address, subject, body));
}

} // namespace glate::shell
