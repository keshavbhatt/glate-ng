#include "glateshell.h"

#include "Changelog.h"
#include "Diagnostics.h"
#include "Logging.h"
#include "Mail.h"
#include "textheight.h"

#include <AppCatalog.h>
#include <AppLinks.h>

#include <tk/ui/ui.h>

#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;
using namespace glate::shell;
using namespace tk::ui;

namespace {

constexpr auto kSeenVersionKey = "shell/whatsNewSeenVersion";

const QString kRepository = u"https://github.com/keshavbhatt/glate-ng"_s;
const QString kMail = u"keshavnrj@gmail.com"_s;

QUrl donateUrl()
{
    return QUrl(u"https://paypal.me/keshavnrj/9"_s);
}

QList<glate::shell::Release> bundledReleases()
{
    QFile file(u":/meta/com.ktechpit.glate.metainfo.xml"_s);
    if (!file.open(QIODevice::ReadOnly)) {
        qCWarning(lcApp) << "release notes are missing from the resources";
        return {};
    }
    return parseReleases(file.readAll());
}

QUrl rateUrl()
{
    const QString package = packageType();
    if (package == u"flatpak"_s)
        return QUrl(u"https://flathub.org/apps/com.ktechpit.glate"_s);
    if (package == u"snap"_s)
        return QUrl(u"snap://glate"_s);
    if (package == u"msstore"_s)
        return QUrl(u"ms-windows-store://review/?PFN="_s + storePackageFamily());
#ifdef Q_OS_WIN
    return QUrl(u"https://ktechpit.com/USS/public/product.php?slug=glate"_s);
#endif
    return QUrl(u"https://snapcraft.io/glate"_s);
}

struct Credit
{
    QString name;
    QString text;
    QString url; // of its licence
};

QList<Credit> credits()
{
    return {
        {GlateShell::tr("Offline translation"),
         GlateShell::tr("Engine and models by Mozilla (Firefox Translations). Models are downloaded on "
                        "demand from this project's mirror."),
         {}},
        {GlateShell::tr("Online translation"), GlateShell::tr("Google Translate web service."), {}},
        {GlateShell::tr("App name"), GlateShell::tr("Alan Pope helped choose the name."), {}},
        {GlateShell::tr("Interface translations"),
         GlateShell::tr("German, French, Brazilian Portuguese and Italian."),
         {}},
    };
}

QList<Credit> openSource()
{
    return {
        {u"Glate"_s, GlateShell::tr("GNU General Public License v3 or later"),
         kRepository + u"/blob/main/LICENSING.md"_s},
        {u"Firefox Translations"_s, GlateShell::tr("Mozilla Public License 2.0"),
         u"https://www.mozilla.org/MPL/2.0/"_s},
        {u"Compact Language Detector 2"_s, GlateShell::tr("Apache License 2.0"),
         u"https://www.apache.org/licenses/LICENSE-2.0"_s},
        {u"Qt 6"_s, GlateShell::tr("GNU Lesser General Public License v3"),
         u"https://www.gnu.org/licenses/lgpl-3.0.html"_s},
        {u"KtechpitApps"_s, GlateShell::tr("MIT License"),
         u"https://github.com/keshavbhatt/ktechpit-apps/blob/main/LICENSE"_s},
        {u"Lucide icons"_s, GlateShell::tr("ISC License, the Feather part MIT"),
         u"https://github.com/lucide-icons/lucide/blob/main/LICENSE"_s},
    };
}

// Another Ktechpit app as the shared sheets show it, with its own icon.
OtherApp otherApp(const ktechpit::AppInfo& app, const QString& place)
{
    constexpr int kIconPixels = 108; // drawn at 36, sharp up to three times that
    const ktechpit::AppCatalog* catalog = ktechpit::AppCatalog::instance();
    OtherApp other;
    other.icon = u"package"_s;
    other.name = app.name;
    other.line = app.summary;
    other.url = ktechpit::AppLinks::pageUrl(app, catalog->config().source, place);
    other.picture = QIcon(catalog->icon(app, kIconPixels));
    other.id = app.id;
    other.installed = ktechpit::AppLinks::isInstalled(app);
    return other;
}

} // namespace

GlateShell::GlateShell(QWidget* window, std::function<QStringList()> appLines)
    : QObject(window)
    , m_window(window)
    , m_appLines(std::move(appLines))
{
}

QString GlateShell::logDirectory()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(u"logs"_s);
}

QString GlateShell::logFilePath()
{
    return QDir(logDirectory()).filePath(u"glate.log"_s);
}

QString GlateShell::diagnostics() const
{
    return diagnosticsText(m_appLines ? m_appLines() : QStringList());
}

void GlateShell::showAbout()
{
    AboutInfo info;
    info.appName = QApplication::applicationName();
    info.version = QApplication::applicationVersion();
    info.picture = QIcon(u":/icons/app/icon-128.png"_s);
    info.versionDetails = diagnostics();
    info.shortcutsKey = QKeySequence(Qt::Key_F1);
    info.line = tr("Translate text and listen to it, online or on your computer.");
    info.madeBy = tr("Made by Keshav Bhatt (Ktechpit).");
    info.links = {
        {{}, tr("Product page"), QUrl(u"https://ktechpit.com/USS/public/product.php?slug=glate"_s)},
        {{}, tr("Source code"), QUrl(kRepository)},
        {{}, tr("Rate"), rateUrl()},
        {{}, tr("Donate"), donateUrl()},
    };
    // Two other Ktechpit apps, drawn anew each time About opens (ADR-010).
    if (const auto* catalog = ktechpit::AppCatalog::instance()) {
        for (const ktechpit::AppInfo& app : catalog->randomApps(2)) {
            info.moreApps.append(otherApp(app, u"about"_s));
        }
        info.allApps = true;
    }
    auto* sheet = new AboutSheet(info);
    connect(sheet, &AboutSheet::linkActivated, this, [](const QUrl& url) { QDesktopServices::openUrl(url); });
    connect(sheet, &AboutSheet::whatsNewRequested, this, &GlateShell::showWhatsNew);
    connect(sheet, &AboutSheet::reportRequested, this, [this] { showBugReport(); });
    connect(sheet, &AboutSheet::shortcutsRequested, this, &GlateShell::showShortcuts);
    connect(sheet, &AboutSheet::allAppsRequested, this, &GlateShell::showMoreApps);
    QPushButton* creditsLink = button(tr("Credits and licences"), Kind::Link);
    connect(creditsLink, &QPushButton::clicked, this, &GlateShell::showCredits);
    sheet->addFootLead(creditsLink);
    sheet->open(m_window);
}

void GlateShell::showCredits()
{
    auto* sheet = new Sheet(tr("Credits and licences"), nullptr, SheetWidth::Medium);
    auto* pages = new QStackedWidget(sheet);

    auto* people = new QWidget(pages);
    auto* column = new QVBoxLayout(people);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(gap::groups());
    for (const Credit& credit : credits()) {
        auto* block = new QVBoxLayout;
        block->setSpacing(gap::tight());
        block->addWidget(label(credit.name, Role::BodyStrong, Tone::Text, people));
        auto* text = new Paragraph(credit.text, people);
        setTone(text, Tone::Muted);
        block->addWidget(text);
        column->addLayout(block);
    }
    column->addStretch(1);
    pages->addWidget(people);

    auto* parts = new QWidget(pages);
    QVBoxLayout* rows = listColumn(parts);
    for (const Credit& part : openSource()) {
        auto* row = new ListRow(part.name, parts);
        row->setNote(part.text);
        QPushButton* read = button(tr("Read"), Kind::Flat, Size::Small, {}, row);
        read->setToolTip(tr("Read the licence of %1").arg(part.name));
        read->setAccessibleName(read->toolTip());
        connect(read, &QPushButton::clicked, row, [url = part.url] { QDesktopServices::openUrl(QUrl(url)); });
        row->addAction(read);
        rows->addWidget(row);
    }
    rows->addStretch(1);
    pages->addWidget(parts);

    auto* tabs = new Tabs({tr("Credits"), tr("Open source")}, sheet);
    connect(tabs, &Tabs::currentChanged, pages, &QStackedWidget::setCurrentIndex);
    sheet->body()->addWidget(tabs);
    sheet->body()->addWidget(pages, 1);
    sheet->setCloseFoot();
    sheet->open(m_window);
}

void GlateShell::showWhatsNew()
{
    const QList<glate::shell::Release> notes = bundledReleases();
    QList<tk::ui::Release> releases;
    for (const glate::shell::Release& note : notes) {
        tk::ui::Release release;
        release.version = note.version;
        release.intro = note.intro;
        for (const ReleaseGroup& group : note.groups) {
            release.groups.append({.heading = group.heading.isEmpty() ? tr("Changes") : group.heading,
                                   .items = group.items});
        }
        releases.append(release);
    }
    if (releases.isEmpty())
        return;
    auto* sheet = new WhatsNewSheet(releases);
    sheet->setCurrentRelease(int(releaseIndexFor(notes, QApplication::applicationVersion())));
    sheet->open(m_window);
}

void GlateShell::showBugReport(const QString& description)
{
    if (!description.isEmpty())
        m_reportDraft = description;
    const QString details = diagnostics();
    auto* sheet = new ReportSheet({.details = details.split(u'\n', Qt::SkipEmptyParts),
                                   .leftOut = tr("nothing from your translations")});
    sheet->setWidthPx(620);
    sheet->textArea()->setPlainText(m_reportDraft);
    glate::makeHeightAdjustable(sheet->textArea());
    connect(sheet->textArea(), &QPlainTextEdit::textChanged, this,
            [this, sheet] { m_reportDraft = sheet->textArea()->toPlainText(); });

    const auto report = [sheet, details] {
        constexpr int kTitle = 80;
        const QString said = sheet->textArea()->toPlainText();
        const QString line = said.trimmed().section(u'\n', 0, 0).trimmed();
        return BugReport{.title = line.size() > kTitle ? line.left(kTitle).trimmed() + u"..."_s : line,
                         .description = said,
                         .details = details};
    };
    const auto sent = [this, sheet](bool opened, const QString& toast) {
        if (!opened) {
            sheet->setFootLine(State::Error, tr("Nothing opened. Copy the details and write to %1.").arg(kMail));
            return;
        }
        m_reportDraft.clear();
        sheet->finish(true);
        showToast(m_window, toast);
    };
    QPushButton* mail = button(tr("Email it"), Kind::Default, Size::Default, u"send"_s);
    mail->setToolTip(tr("Opens your mail app with the report in it"));
    connect(mail, &QPushButton::clicked, sheet, [report, sent] {
        const BugReport written = report();
        sent(composeMail(kMail, written.title, reportBody(written)),
             GlateShell::tr("The report opened in your mail app"));
    });
    sheet->addFootLead(mail);
    connect(sheet, &ReportSheet::openPageRequested, sheet, [report, sent] {
        sent(QDesktopServices::openUrl(issueUrl(QUrl(kRepository + u"/issues/new"_s), report())),
             GlateShell::tr("The report page opened in your browser"));
    });
    sheet->open(m_window);
    sheet->textArea()->setFocus();
}

void GlateShell::showShortcuts()
{
    const QList<ShortcutGroup> groups = {
        {.id = u"translate"_s,
         .name = tr("Translate"),
         .rows = {{{}, tr("Translate"), u"Shift+Enter"_s},
                  {{}, tr("Swap the languages"), u"Ctrl+Shift+X"_s},
                  {{}, tr("Paste"), u"Ctrl+Shift+V"_s},
                  {{}, tr("Clear both texts"), u"Ctrl+Backspace"_s},
                  {{}, tr("Copy the translation"), u"Ctrl+Shift+C"_s},
                  {{}, tr("Share or export"), u"Ctrl+Shift+S"_s},
                  {{}, tr("Line by line"), u"Ctrl+L"_s}}},
        {.id = u"history"_s,
         .name = tr("History"),
         .rows = {{{}, tr("Open history"), u"Ctrl+H"_s},
                  {{}, tr("Open the chosen translation"), u"Enter"_s},
                  {{}, tr("Remove it"), u"Delete"_s}}},
        {.id = u"general"_s,
         .name = tr("General"),
         .rows = {{{}, tr("Settings"), u"Ctrl+,"_s},
                  {{}, tr("Main menu"), u"F10"_s},
                  {{}, tr("Keyboard shortcuts"), u"F1|Ctrl+/"_s},
                  {{}, tr("Quit"), u"Ctrl+Q"_s}}},
    };
    (new ShortcutSheet(groups))->open(m_window);
}

void GlateShell::showMoreApps()
{
    ktechpit::AppCatalog* catalog = ktechpit::AppCatalog::instance();
    if (catalog == nullptr)
        return;
    const QString place = u"menu"_s;
    auto* sheet = new MoreAppsSheet;
    const auto count = [catalog] {
        const qsizetype apps = catalog->allApps().size();
        return apps == 1 ? tr("1 app.") : tr("%1 apps.").arg(apps);
    };
    // Filled again when the list changes or an icon arrives; the search typed stays.
    const auto fill = [sheet, catalog, place] {
        QList<OtherApp> apps;
        for (const ktechpit::AppInfo& app : catalog->allApps()) {
            apps.append(otherApp(app, place));
        }
        sheet->setApps(apps);
    };
    const auto refreshing = [sheet] {
        sheet->setRefreshing(true);
        sheet->setStatus(tr("Getting the latest list..."));
    };
    fill();
    if (catalog->isRefreshing()) {
        refreshing();
    } else {
        sheet->setStatus(count());
    }
    connect(catalog, &ktechpit::AppCatalog::changed, sheet, fill);
    connect(catalog, &ktechpit::AppCatalog::iconReady, sheet, fill);
    connect(catalog, &ktechpit::AppCatalog::refreshFinished, sheet, [sheet, count](bool ok) {
        sheet->setRefreshing(false);
        sheet->setStatus(ok ? tr("Up to date: %1").arg(count())
                            : tr("Could not reach ktechpit.com; showing the saved list."));
    });
    connect(sheet, &MoreAppsSheet::refreshRequested, sheet, [refreshing, catalog] {
        refreshing();
        catalog->refresh();
    });
    connect(sheet, &MoreAppsSheet::getRequested, sheet, [catalog, place](const QString& id) {
        for (const ktechpit::AppInfo& app : catalog->allApps()) {
            if (app.id == id) {
                ktechpit::AppLinks::openGet(app, place);
                return;
            }
        }
    });
    connect(sheet, &MoreAppsSheet::linkActivated, sheet, [](const QUrl& url) { QDesktopServices::openUrl(url); });
    sheet->open(m_window);
}

void GlateShell::showWhatsNewIfUpdated()
{
    QSettings settings;
    const QString current = QApplication::applicationVersion();
    QString seen = settings.value(QLatin1String(kSeenVersionKey)).toString();
    // Before 4.5 nothing recorded the version; "firstRun" marks an existing install.
    if (seen.isEmpty() && settings.contains(u"firstRun"_s))
        seen = u"4.4"_s;
    settings.setValue(QLatin1String(kSeenVersionKey), current);
    if (shouldShowWhatsNew(seen, current)) {
        qCInfo(lcApp) << "updated from" << seen << "to" << current;
        // After the main window is up, so it opens on top of it.
        QTimer::singleShot(800, this, &GlateShell::showWhatsNew);
    }
}

void GlateShell::openLogFolder()
{
    QDir().mkpath(logDirectory());
    QDesktopServices::openUrl(QUrl::fromLocalFile(logDirectory()));
}

void GlateShell::openDonate()
{
    QDesktopServices::openUrl(donateUrl());
}
