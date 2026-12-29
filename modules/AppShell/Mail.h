#pragma once

#include <QString>
#include <QUrl>

namespace glate::shell {

[[nodiscard]] QUrl mailUrl(const QString& address, const QString& subject, const QString& body);

// Opens a new message in the user's mail app; nothing is sent. Every part may be
// empty. False when no mail app could be opened.
bool composeMail(const QString& address, const QString& subject, const QString& body);

} // namespace glate::shell
