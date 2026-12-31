#include "Diagnostics.h"

#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSysInfo>
#include <QUrlQuery>

#ifdef Q_OS_WIN
#include <array>
// clang-format off: appmodel.h needs windows.h before it
#include <windows.h>
#include <appmodel.h>
// clang-format on
#endif

using namespace Qt::StringLiterals;

namespace glate::shell {

QString packageType()
{
    if (qEnvironmentVariableIsSet("SNAP")) {
        return u"snap"_s;
    }
    if (qEnvironmentVariableIsSet("FLATPAK_ID")) {
        return u"flatpak"_s;
    }
    if (!storePackageFamily().isEmpty()) {
        return u"msstore"_s;
    }
    return u"none"_s;
}

QString storePackageFamily()
{
#ifdef Q_OS_WIN
    std::array<wchar_t, PACKAGE_FAMILY_NAME_MAX_LENGTH + 1> name{};
    auto length = static_cast<UINT32>(name.size());
    if (GetCurrentPackageFamilyName(&length, name.data()) == ERROR_SUCCESS) {
        return QString::fromWCharArray(name.data());
    }
#endif
    return {};
}

QString redactHome(QString text)
{
    const QString home = QDir::homePath();
    if (home.size() > 1) {
        text.replace(home, u"~"_s);
    }
    return text;
}

QString redactUrlQueries(const QString& text)
{
    // Qt writes "Error transferring <url> - server replied: ..." or "... - server replied
    // with status code 429", with spaces decoded, so a query runs up to that marker.
    static const QRegularExpression kQuery(
        u"(https?://[^\\s?#]+)[?#](?:[\\s\\S]*?(?= - server replied\\b)|\\S*)"_s);
    QString result = text;
    return result.replace(kQuery, u"\\1?..."_s);
}

QString urlsToHosts(const QString& text)
{
    static const QRegularExpression kUrl(u"https?://([^\\s/?#:]+)[^\\s]*"_s);
    // The query first: it may hold spaces.
    QString result = redactUrlQueries(text);
    return result.replace(kUrl, u"\\1"_s);
}

QString diagnosticsText(const QStringList& appLines)
{
    QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    if (desktop.isEmpty()) {
        desktop = u"unknown"_s;
    }
    QStringList lines{
        u"%1 %2"_s.arg(QCoreApplication::applicationName(), QCoreApplication::applicationVersion()),
        u"Qt %1 (built with %2)"_s.arg(QString::fromLatin1(qVersion()), QStringLiteral(QT_VERSION_STR)),
        u"OS: %1, kernel %2, %3"_s.arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion(),
                                       QSysInfo::currentCpuArchitecture()),
        u"Session: %1 (%2), package: %3"_s.arg(QGuiApplication::platformName(), desktop, packageType()),
    };
    lines.append(appLines);
    return redactHome(lines.join(u'\n'));
}

QString reportBody(const BugReport& report)
{
    const QString said = report.description.trimmed();
    return said.isEmpty() ? report.details : said + u"\n\n"_s + report.details;
}

QUrl issueUrl(const QUrl& newIssueUrl, const BugReport& report)
{
    // Encoded by hand: QUrlQuery leaves "+" as it is, which a form reads as a space.
    const auto encoded = [](const QString& text) {
        return QString::fromLatin1(QUrl::toPercentEncoding(text));
    };
    // The page refuses a longer address; the details always fit, so the text gives way.
    constexpr qsizetype kMaxBody = 6000;
    BugReport fitting = report;
    QString body = encoded(reportBody(fitting));
    while (body.size() > kMaxBody && !fitting.description.isEmpty()) {
        fitting.description.chop(qMax<qsizetype>(1, fitting.description.size() / 10));
        body = encoded(reportBody(fitting));
    }
    QUrlQuery query;
    query.addQueryItem(u"title"_s, encoded(report.title.trimmed()));
    query.addQueryItem(u"body"_s, body);
    QUrl url(newIssueUrl);
    url.setQuery(query);
    return url;
}

} // namespace glate::shell
