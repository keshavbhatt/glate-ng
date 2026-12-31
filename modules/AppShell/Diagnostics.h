#pragma once

#include <QString>
#include <QStringList>
#include <QUrl>

namespace glate::shell {

// The system details shown in About and attached to bug reports. Callers add
// their own lines (offline engine state, theme); the text must never contain
// translated text, history or a path under the home directory.
[[nodiscard]] QString diagnosticsText(const QStringList& appLines);

// "snap", "flatpak" or "none", from the sandbox environment.
[[nodiscard]] QString packageType();
// The family name of the Microsoft Store package this runs from; empty outside one.
[[nodiscard]] QString storePackageFamily();

// Replaces the home directory in text with "~", for log lines in reports.
[[nodiscard]] QString redactHome(QString text);

// Drops the query of every http(s) URL in text: request URLs carry the text
// being translated, which must stay out of logs and reports.
[[nodiscard]] QString redactUrlQueries(const QString& text);

// Replaces every http(s) URL in text with its server name, for messages on
// screen: a request URL is long and tells the user nothing more.
[[nodiscard]] QString urlsToHosts(const QString& text);

// A prefilled report: what the user wrote, then the system details.
struct BugReport
{
    QString title;
    QString description;
    QString details;
};

[[nodiscard]] QString reportBody(const BugReport& report);
[[nodiscard]] QUrl issueUrl(const QUrl& newIssueUrl, const BugReport& report);

} // namespace glate::shell
