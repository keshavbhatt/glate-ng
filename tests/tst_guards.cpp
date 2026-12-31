// The design system's guards over the main window and every sheet, in both themes, at larger text
// and in a small window: no dead button, no unnamed field, no clipped text, no overlap, no dialog
// window and no scroll bar that stops short. With GLATE_GRAB_DIR set, every state is saved as a
// picture too, to be put beside its mock.

#include "GlateLicenseConfig.h"
#include "ModelManager.h"
#include "ModelStore.h"
#include "WindowChrome.h"
#include "accountdialog.h"
#include "audioexportdialog.h"
#include "glateshell.h"
#include "history.h"
#include "historysheet.h"
#include "licenseservice.h"
#include "linebyline.h"
#include "mainview.h"
#include "mainwindow.h"
#include "offlinemodelsdialog.h"
#include "planscomparisiondialog.h"
#include "settings.h"
#include "sharewidget.h"
#include "systemtraymanager.h"
#include "test_catalog.h"
#include "theme.h"
#include "utils.h"
#include "voices.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QEnterEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMainWindow>
#include <QMenu>
#include <QNetworkProxy>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextLayout>
#include <QToolButton>
#include <QTranslator>
#include <QWindow>

#include <AppCatalog.h>
#include <algorithm>
#include <memory>
#include <tk/ui/testing.h>
#include <tk/ui/ui.h>

using namespace glate::test;
using Status = AccountLicenseManager::LicenseStatus;

namespace {

struct Look
{
    const char* name;
    tk::ui::Theme theme;
    qreal text;
    QSize window;
    const char* language = nullptr; // the interface in it: longer words than English
};
constexpr Look kLooks[] = {
    {.name = "light", .theme = tk::ui::Theme::Light, .text = 1.0, .window = {1024, 640}},
    {.name = "dark", .theme = tk::ui::Theme::Dark, .text = 1.0, .window = {1024, 640}},
    {.name = "large", .theme = tk::ui::Theme::Light, .text = 1.25, .window = {1024, 640}},
    {.name = "largest", .theme = tk::ui::Theme::Dark, .text = 1.5, .window = {1024, 640}},
    {.name = "small", .theme = tk::ui::Theme::Light, .text = 1.0, .window = {720, 460}},
    {.name = "tightest", .theme = tk::ui::Theme::Light, .text = 1.1, .window = {720, 460}},
    {.name = "wide", .theme = tk::ui::Theme::Dark, .text = 1.1, .window = {1920, 1040}},
    {
        .name = "german",
        .theme = tk::ui::Theme::Light,
        .text = 1.1,
        .window = {720, 460},
        .language = "de_DE",
    },
    {
        .name = "french",
        .theme = tk::ui::Theme::Dark,
        .text = 1.5,
        .window = {1024, 640},
        .language = "fr_FR",
    },
    {
        .name = "italian",
        .theme = tk::ui::Theme::Light,
        .text = 1.1,
        .window = {720, 460},
        .language = "it_IT",
    },
    {
        .name = "portuguese",
        .theme = tk::ui::Theme::Dark,
        .text = 1.5,
        .window = {1024, 640},
        .language = "pt_BR",
    },
};

QString source()
{
    return QStringLiteral(
        "The museum opens at nine.\nTickets are sold at the entrance.\n\nThe last guided tour "
        "starts at four in the afternoon and takes about an hour.");
}

QString result()
{
    return QStringLiteral("Le musée ouvre à neuf heures.\nLes billets sont vendus à l'entrée.\n\nLa "
                          "dernière visite guidée commence à 16 heures et dure environ une heure.");
}

QHash<QString, QString> names()
{
    return {
        {QStringLiteral("ar"), QStringLiteral("Arabic")},
        {QStringLiteral("bn"), QStringLiteral("Bengali")},
        {QStringLiteral("fr"), QStringLiteral("French")},
        {QStringLiteral("de"), QStringLiteral("German")},
        {QStringLiteral("it"), QStringLiteral("Italian")},
        {QStringLiteral("pl"), QStringLiteral("Polish")},
        {QStringLiteral("pt"), QStringLiteral("Portuguese (Portugal, Brazil)")},
        {QStringLiteral("es"), QStringLiteral("Spanish")},
        {QStringLiteral("zh-CN"), QStringLiteral("Chinese (Simplified)")},
    };
}

// A part shown before it has a place in a window opens as one of its own for a moment, and
// Glate's title bar then settles on it (4.7.0, "Add a language..." in Settings).
class StrayWindows : public QObject
{
public:
    QStringList names;

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        const auto* widget = event->type() == QEvent::Show ? qobject_cast<QWidget*>(watched) : nullptr;
        if (widget != nullptr && widget->isWindow() && widget->windowType() == Qt::Window &&
            qobject_cast<const MainWindow*>(widget) == nullptr) {
            const auto* button = qobject_cast<const QAbstractButton*>(widget);
            names.append(QString::fromLatin1(widget->metaObject()->className()) + QLatin1Char(' ') +
                         (button != nullptr ? button->text() : widget->objectName()));
        }
        return false;
    }
};

} // namespace

class TestGuards : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    std::unique_ptr<MainWindow> m_window;
    QUrl m_url;
    QString m_where; // the look being walked
    QStringList m_faults;

    void check(QWidget* root, const QString& what)
    {
        QTest::qWait(40);
        // A row replaced a moment ago is placed by the next layout: measure what stays.
        for (int pass = 0; pass < 3; ++pass) {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        }
        for (const QString& fault : tk::ui::testing::allFaults(root)) {
            m_faults << QStringLiteral("%1, %2: %3").arg(m_where, what, fault);
        }
        for (const QScrollArea* area : root->findChildren<QScrollArea*>()) {
            const QWidget* body = area->widget();
            if (area->isVisible() && body != nullptr && body->width() > area->viewport()->width() &&
                !area->horizontalScrollBar()->isVisible()) {
                m_faults << QStringLiteral("%1, %2: the right side is cut off").arg(m_where, what);
            }
        }
        const QString dir = qEnvironmentVariable("GLATE_GRAB_DIR");
        if (!dir.isEmpty()) {
            QDir().mkpath(dir);
            root->grab().save(dir + u'/' + what + u'-' + m_where + QStringLiteral(".png"));
        }
    }

    tk::ui::Sheet* openSheet()
    {
        for (auto* sheet : m_window->findChildren<tk::ui::Sheet*>()) {
            if (sheet->isOpen() && sheet->isVisible()) {
                return sheet;
            }
        }
        return nullptr;
    }

    void closeSheets()
    {
        while (tk::ui::Sheet* sheet = openSheet()) {
            sheet->finish(false);
            QTest::qWait(1);
        }
    }

    void checkSheet(const QString& what)
    {
        QVERIFY2(openSheet() != nullptr, qPrintable(what));
        check(m_window.get(), what);
        closeSheets();
    }

    void open(tk::ui::Sheet* sheet, const QString& what)
    {
        sheet->open(m_window.get());
        checkSheet(what);
    }

    // Found by its English name in any language of the interface.
    [[nodiscard]] QAction* menuItem(const char* name) const
    {
        for (QAction* action : m_window->actions()) {
            for (const char* context : {"GlateShell", "MainWindow", "AboutSheet", "AccountSheet"}) {
                if (action->text().startsWith(QCoreApplication::translate(context, name))) {
                    return action;
                }
            }
        }
        return nullptr;
    }

    static History* fill(QObject* parent, int count)
    {
        auto* history = new History(parent);
        history->clear();
        for (int i = 0; i < count; ++i) {
            HistoryRecord record;
            record.id = QStringLiteral("r%1").arg(i);
            record.from = QStringLiteral("English");
            record.to =
                i % 3 == 0 ? QStringLiteral("Portuguese (Portugal, Brazil)") : QStringLiteral("French");
            record.src1 = i % 2 == 0 ? source() : QStringLiteral("Where can I leave my luggage?");
            record.src2 = i % 2 == 0 ? result() : QStringLiteral("Où puis-je laisser mes bagages ?");
            record.when = QDateTime::currentDateTime().addSecs(-3600LL * 9 * i);
            record.offline = i % 4 == 0;
            history->restore(record);
        }
        return history;
    }

    QUrl publish()
    {
        const QString served = m_dir.filePath(QStringLiteral("served"));
        QDir().mkpath(served);
        QJsonArray models;
        const QByteArray content(300000, 'x');
        const QStringList codes = names().keys();
        for (const QString& code : codes) {
            const QString side = code == QStringLiteral("zh-CN") ? QStringLiteral("zh") : code;
            for (const auto& [from, to] :
                 {std::pair{side, QStringLiteral("en")}, std::pair{QStringLiteral("en"), side}}) {
                QJsonArray files;
                for (const char* kind : {"model", "lex", "vocab"}) {
                    const QString name = QStringLiteral("%1.%2%3.bin").arg(QLatin1String(kind), from, to);
                    files.append(fileJson(QString::fromLatin1(kind), name, content));
                    QFile file(QDir(served).filePath(QStringLiteral("x-") + name));
                    // Polish is listed but not there: its download fails.
                    if (code != QStringLiteral("pl") && file.open(QIODevice::WriteOnly)) {
                        file.write(content);
                    }
                }
                models.append(entryJson(from, to, QStringLiteral("1.0"), files));
            }
        }
        QFile catalog(QDir(served).filePath(QStringLiteral("catalog.json")));
        if (catalog.open(QIODevice::WriteOnly)) {
            catalog.write(catalogJson(models, QUrl::fromLocalFile(served + u'/').toString()));
        }
        return QUrl::fromLocalFile(catalog.fileName());
    }

    void mainWindow()
    {
        auto* view = m_window->findChild<MainView*>();
        check(m_window.get(), QStringLiteral("main-first"));
        for (const QAbstractButton* button : std::initializer_list<const QAbstractButton*>{
                 view->history,
                 view->lineByline,
                 view->switch_lang,
                 view->paste,
                 view->clear,
                 view->copy,
                 view->share,
             }) {
            if (button->shortcut().isEmpty()) {
                m_faults << QStringLiteral("%1: %2 has lost its keys").arg(m_where, button->objectName());
            }
        }
        view->src1->setPlainText(source());
        view->clearState();
        view->src2->setPlainText(result());
        check(m_window.get(), QStringLiteral("main-result"));
        view->setCaption(
            MainWindow::tr("Google is limiting requests, so this was translated on this computer"));
        view->showNote(
            tk::ui::State::Warning,
            MainWindow::tr("Glate translates 5,000 characters at a time. The last %L1 were left out.")
                .arg(214),
            MainWindow::tr("Put the rest in next"), [] {});
        check(m_window.get(), QStringLiteral("main-note"));
        view->clearNote();
        view->setCaption({});
        tk::ui::showToast(m_window.get(), MainWindow::tr("Translation copied"));
        check(m_window.get(), QStringLiteral("main-toast"));
        for (const auto* toast : m_window->findChildren<tk::ui::Toast*>()) {
            const QRect shown(toast->mapTo(m_window.get(), QPoint()), toast->size());
            const QRect button(view->translate->mapTo(m_window.get(), QPoint()), view->translate->size());
            if (toast->isVisible() && shown.bottom() >= button.top()) {
                m_faults << QStringLiteral("%1: the toast covers the tools under the texts").arg(m_where);
            }
            for (auto* close : toast->findChildren<QToolButton*>()) {
                close->click();
            }
        }
        QTRY_VERIFY(m_window->findChildren<tk::ui::Toast*>().isEmpty());
        const int idle = view->translate->width();
        tk::ui::setBusy(view->translate, view->translate->text());
        view->setResultOld(true);
        check(m_window.get(), QStringLiteral("main-working"));
        if (view->translate->width() != idle) {
            m_faults << QStringLiteral("%1: Translate changes its width while it works").arg(m_where);
        }
        tk::ui::setBusy(view->translate, {});
        view->setResultOld(false);
        auto* menu = m_window->findChild<QMenu*>(QStringLiteral("mainMenu"));
        QVERIFY(menu != nullptr);
        check(menu, QStringLiteral("menu-main"));
        const SystemTrayManager* tray = m_window->findChild<SystemTrayManager*>();
        check(tray->menu(), QStringLiteral("menu-tray"));
        // The desktop draws it: what is no plain item comes out as an empty row.
        const auto items = tray->menu()->actions();
        for (const QAction* item : items) {
            QVERIFY(item->isSeparator() || !item->text().isEmpty());
        }
    }

    void settings()
    {
        auto* settings = m_window->findChild<Settings*>();
        glate::voices::setVoice(QStringLiteral("pt"), QStringLiteral("pt-BR/female"));
        glate::voices::setVoice(QStringLiteral("pl"), QStringLiteral("male"));
        for (const auto& [page, name] : {
                 std::pair{Settings::Translation, "settings-translation"},
                 std::pair{Settings::QuickTranslate, "settings-quick"},
                 std::pair{Settings::Appearance, "settings-appearance"},
                 std::pair{Settings::General, "settings-general"},
             }) {
            settings->open(m_window.get(), page);
            checkSheet(QString::fromLatin1(name));
        }
        glate::voices::clearVoice(QStringLiteral("pt"));
        glate::voices::clearVoice(QStringLiteral("pl"));
    }

    void shell()
    {
        for (const char* name : {
                 "Keyboard shortcuts",
                 "What's new",
                 "Report a problem",
                 "About Glate",
                 "More apps from Ktechpit",
                 "Account",
                 "Welcome tour",
             }) {
            QAction* item = menuItem(name);
            QVERIFY2(item != nullptr, name);
            item->trigger();
            checkSheet(QString::fromLatin1(name).toLower().replace(u' ', u'-').remove(u'\''));
        }
    }

    void lists()
    {
        QObject keep;
        open(new HistorySheet(fill(&keep, 40)), QStringLiteral("history"));
        auto* searched = new HistorySheet(fill(&keep, 40));
        searched->searchField()->setText(QStringLiteral("luggage"));
        open(searched, QStringLiteral("history-search"));
        auto* nothing = new HistorySheet(fill(&keep, 40));
        nothing->searchField()->setText(QStringLiteral("gepack x"));
        open(nothing, QStringLiteral("history-none"));
        open(new HistorySheet(fill(&keep, 0)), QStringLiteral("history-empty"));

        const QStringList from = source().split(u'\n');
        const QStringList to = result().split(u'\n');
        QList<QStringList> lines;
        for (int i = 0; i < from.size(); ++i) {
            lines.append({to.at(i), from.at(i)});
        }
        open(new LineByLine(lines, QStringLiteral("English"), QStringLiteral("French")),
             QStringLiteral("line-by-line"));
        open(new Share(result(), QStringLiteral("fr")), QStringLiteral("share"));
        auto* audio = new AudioExportDialog(result(), QStringLiteral("pt"));
        audio->open(m_window.get());
        check(m_window.get(), QStringLiteral("audio"));
        audio->findChild<tk::ui::Switch*>()->setChecked(true);
        checkSheet(QStringLiteral("audio-echo"));
    }

    void languages()
    {
        using namespace glate::offline;
        QDir(m_dir.filePath(QStringLiteral("models"))).removeRecursively();
        ModelStore store(m_dir.filePath(QStringLiteral("models")));
        ModelManager manager(&store, publish());
        auto* sheet = new OfflineModelsDialog(&manager, &store, names());
        sheet->open(m_window.get());
        QTRY_VERIFY(manager.catalog().has_value());
        check(m_window.get(), QStringLiteral("languages-first"));
        sheet->downloadLanguages({QStringLiteral("fr"), QStringLiteral("de"), QStringLiteral("pl")});
        check(m_window.get(), QStringLiteral("languages-downloading"));
        QTRY_VERIFY(store.installed().size() == 4);
        QTRY_VERIFY(m_window->findChildren<QPushButton*>(QStringLiteral("action")).size() >= 9);
        check(m_window.get(), QStringLiteral("languages-done"));
        sheet->findChild<QLineEdit*>()->setText(QStringLiteral("zz"));
        checkSheet(QStringLiteral("languages-none"));

        ModelStore empty(m_dir.filePath(QStringLiteral("none")));
        ModelManager lost(&empty, QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("none.json"))));
        const QSignalSpy failed(&lost, &ModelManager::catalogFailed);
        (new OfflineModelsDialog(&lost, &empty, names()))->open(m_window.get());
        QTRY_VERIFY(!failed.isEmpty());
        checkSheet(QStringLiteral("languages-failed"));
    }

    // A plan for a time that ends in `days`, or ended that long ago.
    static Status plan(int days)
    {
        Status status;
        status.active = days > 0;
        status.hasPaidAccess = status.active;
        status.licenseType = QStringLiteral("time-based");
        status.expiryTimestamp = QDateTime::currentDateTime().addDays(days).toSecsSinceEpoch();
        return status;
    }

    void pro()
    {
        auto* manager = m_window->findChild<AccountLicenseManager*>();
        using Feature = LicenseService::Feature;
        for (const auto& [feature, name] : {
                 std::pair{Feature::Offline, "pro-offline"},
                 std::pair{Feature::Audio, "pro-audio"},
                 std::pair{Feature::Link, "pro-link"},
                 std::pair{Feature::ReadAloud, "pro-read"},
             }) {
            open(new ProQuestion(feature, manager), QString::fromLatin1(name));
        }
        open(new PlansSheet(manager), QStringLiteral("plans"));

        const Status none;
        Status trial;
        trial.evaluationActive = true;
        trial.evaluationDaysRemaining = 12;
        trial.evaluationEndTimestamp = QDateTime::currentDateTime().addDays(12).toSecsSinceEpoch();
        Status lifetime;
        lifetime.active = true;
        lifetime.licenseType = QStringLiteral("lifetime");
        Status failed = lifetime;
        failed.fromNetworkError = true;
        Status until = lifetime;
        until.licenseType = QStringLiteral("yearly");
        until.expiryTimestamp = QDateTime::currentDateTime().addDays(200).toSecsSinceEpoch();
        for (const auto& [status, name] : {
                 std::pair{none, "account-free"},
                 std::pair{trial, "account-trial"},
                 std::pair{lifetime, "account-forever"},
                 std::pair{until, "account-until"},
                 std::pair{failed, "account-failed"},
                 std::pair{plan(5), "account-soon"},
                 std::pair{plan(-3), "account-ended"},
             }) {
            open(new AccountSheet(manager, status), QString::fromLatin1(name));
        }

        // The line shown once over the texts.
        auto* view = m_window->findChild<MainView*>();
        Status over;
        over.evaluationEndTimestamp = QDateTime::currentDateTime().addDays(-1).toSecsSinceEpoch();
        for (const auto& [status, name] :
             {std::pair{over, "ended-trial"}, std::pair{plan(5), "ending-plan"}}) {
            view->clearNote();
            QSettings().remove(QStringLiteral("shell/toldAbout"));
            emit manager->licenseStatusUpdated(status);
            const QSignalSpy checked(manager, &AccountLicenseManager::licenseCheckInProgressChanged);
            emit manager->licenseCheckInProgressChanged(false);
            if (view->note() == nullptr) { // Ktechpit is asked first: wait until that has failed
                // Windows takes seconds to say that nobody listens. A question put while the one of the
                // start is still out joins it, and both end with one signal.
                QTRY_VERIFY_WITH_TIMEOUT(checked.size() >= 2 && !checked.constLast().constFirst().toBool(),
                                         30000);
                emit manager->licenseStatusUpdated(status);
                emit manager->licenseCheckInProgressChanged(false);
            }
            QVERIFY2(view->note() != nullptr, name);
            check(m_window.get(), QString::fromLatin1(name));
            view->clearNote();
        }
    }

public:
    // Stands in for the browser.
    Q_INVOKABLE void keepUrl(const QUrl& url) { m_url = url; }

private Q_SLOTS:
    void initTestCase()
    {
        // A home of its own: the looks run side by side.
        for (const char* place : {"XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME"}) {
            qputenv(place, m_dir.filePath(QString::fromLatin1(place)).toLocal8Bit());
        }
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope,
                           m_dir.filePath(QStringLiteral("XDG_CONFIG_HOME")));
#ifdef Q_OS_WIN
        // The profile and the registry do not follow those variables.
        QCoreApplication::setOrganizationName(
            QStringLiteral("glate-test-%1").arg(QCoreApplication::applicationPid()));
#else
        QCoreApplication::setOrganizationName(QStringLiteral("glate-test"));
#endif
        QCoreApplication::setApplicationName(QStringLiteral("Glate"));
        QCoreApplication::setApplicationVersion(QStringLiteral(GLATE_VERSION));
        QApplication::setQuitOnLastWindowClosed(false);
        // Nothing here may reach the internet.
        QNetworkProxy::setApplicationProxy({QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), 9});
        ktechpit::CatalogConfig config;
        config.hostAppId = QStringLiteral("glate");
        config.refreshDelayMs = 3600 * 1000;
        ktechpit::AppCatalog::init(config);
        glate::applyTheme(*qApp);
        tk::ui::setAnimationsOff(true); // pictures of sheets that have opened
    }

    void guards_data()
    {
        QTest::addColumn<int>("look");
        for (int i = 0; const Look& look : kLooks) {
            QTest::newRow(look.name) << i++;
        }
    }

    void guards()
    {
        QFETCH(const int, look);
        const Look& now = kLooks[look];
        m_where = QString::fromLatin1(now.name);
        m_faults.clear();
        QTranslator translator;
        if (now.language != nullptr) {
            QVERIFY(translator.load(
                QStringLiteral(GLATE_QM_DIR "/Glate_%1.qm").arg(QString::fromLatin1(now.language))));
            QCoreApplication::installTranslator(&translator);
            // Every group of texts is filed under the name its class has while it runs.
            for (const auto& [context, text] : {
                     std::pair{"tk::ui::SettingsSheet", "Search settings"},
                     std::pair{"glate::voices", "Female"},
                     std::pair{"ktechpit::AppStrip", "See all"},
                     std::pair{"MainWindow", "Translate offline"},
                 }) {
                QVERIFY2(QCoreApplication::translate(context, text) != QString::fromLatin1(text), context);
            }
        }
        tk::ui::setTheme(now.theme);
        tk::ui::setTextSize(now.text);
        QSettings().setValue(QStringLiteral("shell/whatsNewSeenVersion"), QStringLiteral(GLATE_VERSION));
        StrayWindows strays;
        qApp->installEventFilter(&strays);
        m_window = std::make_unique<MainWindow>();
        m_window->resize(now.window);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        // On Free, where the Pro labels take room too.
        emit m_window->findChild<AccountLicenseManager*>()->licenseStatusUpdated(Status());

        mainWindow();
        settings();
        shell();
        lists();
        languages();
        pro();
        m_window.reset();
        for (const QString& stray : std::as_const(strays.names)) {
            m_faults << QStringLiteral("opens as a window of its own: %1").arg(stray);
        }
        m_faults.removeDuplicates();
        QVERIFY2(m_faults.isEmpty(), qPrintable(u'\n' + m_faults.join(u'\n')));
    }

    // Where things stand: the word in the menu, and what is said once.
    void everyPlanIsNamed()
    {
        Status trial;
        trial.evaluationActive = true;
        trial.hasPaidAccess = true;
        trial.evaluationEndTimestamp = QDateTime::currentDateTime().addDays(1).toSecsSinceEpoch();
        QCOMPARE(standingOf(trial), Standing::Trial);
        // Nothing outside Account says that the trial ends.
        QVERIFY(standingWord(trial).isEmpty());
        QVERIFY(endingOf(trial).event.isEmpty());

        Status over = trial;
        over.evaluationActive = false;
        over.hasPaidAccess = false;
        over.evaluationEndTimestamp = QDateTime::currentDateTime().addDays(-1).toSecsSinceEpoch();
        QCOMPARE(standingOf(over), Standing::Free);
        QCOMPARE(standingWord(over), QStringLiteral("Free"));
        QVERIFY(endingOf(over).ofTrial);
        over.evaluationEndTimestamp = QDateTime::currentDateTime().addDays(-90).toSecsSinceEpoch();
        QVERIFY(endingOf(over).event.isEmpty()); // old news

        Status lifetime;
        lifetime.active = true;
        lifetime.licenseType = QStringLiteral("lifetime");
        QCOMPARE(standingOf(lifetime), Standing::Forever);
        QCOMPARE(standingWord(lifetime), QStringLiteral("Forever"));

        QCOMPARE(standingOf(plan(200)), Standing::Until);
        QVERIFY(standingWord(plan(200)).startsWith(QStringLiteral("Until ")));
        QCOMPARE(standingOf(plan(14)), Standing::EndsSoon);
        QVERIFY(endingOf(plan(14)).event.isEmpty());
        QVERIFY(!endingOf(plan(7)).event.isEmpty());
        QCOMPARE(standingOf(plan(-3)), Standing::Ended);
        QCOMPARE(standingWord(plan(-3)), QStringLiteral("Free"));
        QVERIFY(!endingOf(plan(-3)).event.isEmpty());
        QVERIFY(endingOf(plan(-90)).event.isEmpty());
    }

    void freeReadsTwentyTextsADay()
    {
        AccountLicenseManager manager(glateAccountLicenseConfig());
        LicenseService* service = LicenseService::instance();
        service->setAccountManager(&manager);
        service->setHasPaidAccess(false);
        manager.setStoreValue(QStringLiteral("license/tts_free/plays"), 0);
        const QSignalSpy asked(service, &LicenseService::proNeeded);
        for (int i = 0; i < 20; ++i) {
            QVERIFY(service->checkTtsAccess());
        }
        QVERIFY(asked.isEmpty());
        QVERIFY(!service->checkTtsAccess());
        QCOMPARE(asked.size(), 1);
        manager.setStoreValue(QStringLiteral("license/tts_free/plays"), 0);
        service->setAccountManager(nullptr);
    }

    void theEndIsSaidOnce()
    {
        QSettings().remove(QStringLiteral("shell/toldAbout"));
        Status over;
        over.evaluationEndTimestamp = QDateTime::currentDateTime().addDays(-1).toSecsSinceEpoch();
        const auto answer = [this](const Status& status) {
            auto* manager = m_window->findChild<AccountLicenseManager*>();
            emit manager->licenseStatusUpdated(status);
            emit manager->licenseCheckInProgressChanged(false);
        };
        const auto start = [this] {
            m_window = std::make_unique<MainWindow>();
            m_window->show();
            QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        };
        start();
        const auto* view = m_window->findChild<MainView*>();
        answer(over); // asks Ktechpit first
        QVERIFY(view->note() == nullptr);
        answer(over);
        QVERIFY(view->note() != nullptr);
        // Bought meanwhile: the line goes.
        answer(plan(200));
        QVERIFY(view->note() == nullptr);

        start();
        view = m_window->findChild<MainView*>();
        answer(over);
        answer(over);
        QVERIFY(view->note() == nullptr);
        m_window.reset();
        QSettings().remove(QStringLiteral("shell/toldAbout"));
    }

    // The old list of voices named a language by its place.
    void anOldVoiceIsKept()
    {
        using namespace glate;
        QSettings settings;
        const auto polish = voices::languages().indexOf(QStringLiteral("pl"));
        QVERIFY(polish > 0);
        settings.setValue(QStringLiteral("voiceGender"), (2 * polish) + 3);
        voices::migrate();
        QCOMPARE(voices::voiceFor(QStringLiteral("pl")).gender, QStringLiteral("male"));
        QCOMPARE(voices::voiceFor(QStringLiteral("fr")).gender, QStringLiteral("female"));
        QVERIFY(!QSettings().contains(QStringLiteral("voiceGender")));
        voices::clearVoice(QStringLiteral("pl"));
        QCOMPARE(voices::voiceFor(QStringLiteral("pl")).gender, QStringLiteral("female"));
        voices::setVoice(QStringLiteral("pt"), QStringLiteral("pt-BR/male"));
        QCOMPARE(voices::voiceFor(QStringLiteral("pt")).accent, QStringLiteral("pt-BR"));
        voices::clearVoice(QStringLiteral("pt"));
    }

    // Pressing a row's button replaces the row: Tab goes on from the same place.
    void theKeyboardStaysOnItsRow()
    {
        using namespace glate::offline;
        ModelStore store(m_dir.filePath(QStringLiteral("models")));
        ModelManager manager(&store, publish());
        QWidget window;
        window.resize(900, 640);
        window.show();
        window.activateWindow();
        auto* sheet = new OfflineModelsDialog(&manager, &store, names());
        sheet->open(&window);
        const auto action = [sheet](const char* code) -> QPushButton* {
            for (const auto* row :
                 sheet->findChildren<QWidget*>(QStringLiteral("language_") + QLatin1String(code))) {
                if (!row->isHidden()) {
                    return row->findChild<QPushButton*>(QStringLiteral("action"));
                }
            }
            return nullptr;
        };
        QTRY_VERIFY(action("fr") != nullptr);
        QVERIFY(QTest::qWaitForWindowActive(&window));
        action("fr")->setFocus(Qt::TabFocusReason);
        QTest::keyClick(action("fr"), Qt::Key_Space);
        QTRY_COMPARE(store.installed().size(), 2);
        QTRY_COMPARE(action("fr")->text(), QStringLiteral("Remove"));
        QCOMPARE(QApplication::focusWidget(), action("fr"));
        QTest::keyClick(action("fr"), Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), action("de"));
    }

    // Offline without Pro, from Settings: the question opens over it, and Cancel or the free way
    // leave the switch as it was.
    void theProQuestionLeavesTheChoiceAsItWas()
    {
        m_window = std::make_unique<MainWindow>();
        m_window->resize(1024, 640);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        LicenseService::instance()->setHasPaidAccess(false);
        auto* settings = m_window->findChild<Settings*>();
        settings->setOfflineModeChecked(false);
        for (const bool freeWay : {false, true}) {
            settings->open(m_window.get());
            auto* offline = settings->sheet()->findChild<tk::ui::Switch*>();
            if (!offline->isEnabled()) {
                QSKIP("this build has no offline translation");
            }
            offline->click();
            const auto* question = qobject_cast<ProQuestion*>(openSheet());
            QVERIFY(question != nullptr);
            QVERIFY(!offline->isChecked());
            if (freeWay) {
                const auto buttons = question->findChildren<QPushButton*>();
                const auto way = std::ranges::find_if(buttons, [](const QPushButton* button) {
                    return button->text() == ProQuestion::freeWay(LicenseService::Feature::Offline);
                });
                QVERIFY(way != buttons.end());
                (*way)->click();
            } else {
                question->cancelButton()->click();
            }
            QTRY_COMPARE(openSheet(), settings->sheet());
            QVERIFY(!offline->isChecked());
            QVERIFY(!QSettings().value(QLatin1String(Settings::kKeyOfflineMode)).toBool());
            closeSheets();
            QTRY_VERIFY(settings->sheet() == nullptr);
        }
        m_window.reset();
    }

    // The browser opens the checkout: Account takes the place of the question, and Ktechpit is asked
    // when the user comes back.
    void theCheckoutLeavesAccountOpen()
    {
        // Nothing leaves this computer.
        QNetworkProxy::setApplicationProxy(
            QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), 9));
        QDesktopServices::setUrlHandler(QStringLiteral("https"), this, "keepUrl");
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        auto* manager = m_window->findChild<AccountLicenseManager*>();
        QTest::qWait(500); // the check of the start
        emit manager->licenseStatusUpdated(Status());
        QSignalSpy checking(manager, &AccountLicenseManager::licenseCheckInProgressChanged);
        const auto comeBack = [] { emit qApp->applicationStateChanged(Qt::ApplicationActive); };
        comeBack();
        QCOMPARE(checking.count(), 0); // nothing was bought

        for (const bool overPlans : {false, true}) {
            m_url.clear();
            auto* question = new ProQuestion(LicenseService::Feature::Audio, manager);
            auto* share = new Share(result(), QStringLiteral("fr"));
            share->open(m_window.get());
            question->openOver(share);
            tk::ui::Sheet* asked = question;
            if (overPlans) {
                asked = new PlansSheet(manager);
                asked->openOver(question);
            }
            asked->primaryButton()->click();
            QVERIFY(m_url.path().endsWith(QStringLiteral("checkout.php")));
            QTRY_VERIFY(qobject_cast<AccountSheet*>(openSheet()) != nullptr);
            openSheet()->finish(false);
            QTRY_COMPARE(openSheet(), share); // not the question again
            closeSheets();
        }
        comeBack();
        QVERIFY(checking.count() > 0);
        QCOMPARE(checking.first().first().toBool(), true);
        QTRY_COMPARE(checking.last().first().toBool(), false);

        Status bought;
        bought.active = true;
        bought.hasPaidAccess = true;
        emit manager->licenseStatusUpdated(bought);
        QTRY_VERIFY(m_window->findChild<tk::ui::Toast*>() != nullptr);
        checking.clear();
        comeBack();
        QCOMPARE(checking.count(), 0);
        QDesktopServices::unsetUrlHandler(QStringLiteral("https"));
        QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
        m_window.reset();
    }

    // The tour's buttons go to the place itself and the tour comes back; its example never takes
    // the place of a text.
    void theTourLeadsThere()
    {
        m_window = std::make_unique<MainWindow>();
        m_window->resize(1024, 640);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        const auto* view = m_window->findChild<MainView*>();
        view->src1->clear();
        const auto press = [this](const QString& words) {
            const auto buttons = openSheet()->findChildren<QPushButton*>();
            const auto found = std::ranges::find_if(
                buttons, [&words](const QPushButton* button) { return button->text() == words; });
            if (found == buttons.end()) {
                return false;
            }
            (*found)->click();
            return true;
        };
        menuItem("Welcome tour")->trigger();
        const QPointer<tk::ui::Sheet> tour = openSheet();
        QVERIFY(tour != nullptr);
        for (const char* words : {"Voices...", "Languages...", "Choose keys..."}) {
            if (!press(QString::fromLatin1(words))) {
                continue; // no offline translation in this build, or the keys work here
            }
            QVERIFY2(openSheet() != nullptr && openSheet() != tour, words);
            openSheet()->finish(false);
            QTRY_COMPARE(openSheet(), tour.data());
        }
        QVERIFY(press(QStringLiteral("Try an example")));
        QTRY_VERIFY(openSheet() == nullptr);
        QVERIFY(!view->src1->toPlainText().isEmpty());

        menuItem("Welcome tour")->trigger();
        QVERIFY(!press(QStringLiteral("Try an example")));
        closeSheets();
        m_window.reset();
    }

    // No Pro label in the trial or once Pro is bought.
    void theProLabelIsForFreeOnly()
    {
        QSettings().remove(QStringLiteral("shell/translationCount"));
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        m_window->findChild<MainView*>()->src1->clear();
        auto* manager = m_window->findChild<AccountLicenseManager*>();
        Status trial;
        trial.evaluationActive = true;
        trial.hasPaidAccess = true;
        Status bought;
        bought.active = true;
        bought.hasPaidAccess = true;
        const auto labels = [](const QWidget* place) {
            const auto marks = place->findChildren<QWidget*>(QStringLiteral("proMark"));
            return static_cast<int>(
                std::ranges::count_if(marks, [](const QWidget* mark) { return mark->isVisible(); }));
        };
        for (const auto& [status, shown] :
             {std::pair{trial, 0}, std::pair{Status(), 1}, std::pair{bought, 0}}) {
            emit manager->licenseStatusUpdated(status);
            QTRY_COMPARE(labels(m_window->findChild<MainView*>()), shown);
            menuItem("Welcome tour")->trigger();
            const auto buttons = openSheet()->findChildren<QPushButton*>();
            const bool offline = std::ranges::any_of(buttons, [](const QPushButton* button) {
                return button->text() == QStringLiteral("Languages...");
            });
            QTRY_COMPARE(labels(openSheet()), offline ? shown : 0);
            closeSheets();
            m_window->findChild<ModeMark*>()->click();
            auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
            QVERIFY(menu != nullptr);
            const auto actions = menu->actions();
            QCOMPARE(
                std::ranges::count_if(actions, [](const QAction* a) { return a->property("pro").toBool(); }),
                shown);
            menu->close();
            (new Share(result(), QStringLiteral("fr")))->open(m_window.get());
            QTRY_COMPARE(labels(openSheet()), 2 * shown); // the link and the audio
            closeSheets();
        }
        m_window.reset();
    }

    // A removed translation comes back in its place.
    void historyTakesBackWhatWasRemoved()
    {
        QObject keep;
        History* history = fill(&keep, 5);
        const HistoryRecord third = history->records().at(2);
        QVERIFY(history->remove(third.id));
        QCOMPARE(history->records().size(), 4);
        history->restore(third);
        history->loadHistory(); // from the files
        QCOMPARE(history->records().size(), 5);
        QCOMPARE(history->records().at(2).id, third.id);
        QCOMPARE(history->records().at(2).src2, third.src2);
        QVERIFY(history->clear());
        QVERIFY(history->records().isEmpty());
    }

    // Removed is gone from the disk, lines included; Undo brings them back.
    void nothingIsLeftOfWhatWasRemoved()
    {
        QObject keep;
        const QDir cache(utils::returnPath(QStringLiteral("cache")));
        const auto put = [&cache](const QString& id) {
            QFile file(cache.filePath(id + QStringLiteral(".glate")));
            return file.open(QIODevice::WriteOnly) && file.write("[]") == 2;
        };
        const auto has = [&cache](const QString& id) { return cache.exists(id + QStringLiteral(".glate")); };
        History* history = fill(&keep, 3);
        QVERIFY(put(QStringLiteral("r0")) && put(QStringLiteral("r1")) && put(QStringLiteral("old")));
        const auto taken = history->take(QStringLiteral("r1"));
        QVERIFY(taken.has_value());
        QVERIFY(!has(QStringLiteral("r1")));
        history->restore(*taken);
        QVERIFY(has(QStringLiteral("r1")));
        const History next; // the next start
        QVERIFY(!has(QStringLiteral("old")));
        QVERIFY(has(QStringLiteral("r0")));
        QVERIFY(history->clear());
        QVERIFY(cache.entryList({QStringLiteral("*.glate")}).isEmpty());
    }

    void longTextsAreCutForReading()
    {
        QVERIFY(utils::splitText(QString(), 10).isEmpty());
        const QString exact(1400, u'a');
        QCOMPARE(utils::splitText(exact, 1400), QStringList{exact}); // it never ended here
        QCOMPARE(utils::splitText(QStringLiteral("One two. Three four"), 12),
                 (QStringList{QStringLiteral("One two."), QStringLiteral("Three four")}));
        const QString japanese(3000, QChar(0x3042));
        const QStringList parts = utils::splitText(japanese, 1400);
        QCOMPARE(parts.size(), 3);
        QCOMPARE(parts.join(QString()), japanese);
        QCOMPARE(utils::splitText(QStringLiteral("aaa\U0001F600b"), 4).first(), QStringLiteral("aaa"));
    }

    // Every language of the list has a plain code, and every voice is for one of them.
    void languagesHaveCodes()
    {
        QStringList codes;
        QFile file(QStringLiteral(":/resources/lang.glate"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        while (!file.atEnd()) {
            const QString code =
                QString::fromUtf8(file.readLine()).section(QStringLiteral("<=>"), 1).trimmed();
            QVERIFY2(!code.isEmpty() && !code.contains(u' '), qPrintable(code));
            codes << code;
        }
        for (const QString& code : glate::voices::languages()) {
            QVERIFY2(codes.contains(code), qPrintable(code));
        }
    }

    void theTextsKeepTheirSizeAndCanBeTakenBack()
    {
        m_window = std::make_unique<MainWindow>();
        m_window->resize(1024, 640);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        const auto* view = m_window->findChild<MainView*>();

        const qreal size = view->src1->document()->defaultFont().pointSizeF();
        QVERIFY(size > tk::ui::font(tk::ui::Role::Body).pointSizeF());
        QSettings().setValue(QStringLiteral("theme/mode"), QStringLiteral("dark"));
        glate::applyTheme(*qApp);
        QTest::qWait(50);
        QCOMPARE(view->src1->document()->defaultFont().pointSizeF(), size);
        QCOMPARE(view->src1->font().pointSizeF(), size);
        QSettings().remove(QStringLiteral("theme/mode"));
        glate::applyTheme(*qApp);

        view->src1->setFocus();
        QTest::keyClicks(view->src1, QStringLiteral("typed by hand"));
        view->clear->click();
        QVERIFY(view->src1->toPlainText().isEmpty());
        view->src1->undo();
        QCOMPARE(view->src1->toPlainText(), QStringLiteral("typed by hand"));
        QApplication::clipboard()->setText(QString(6000, u'x'));
        view->paste->click();
        QCOMPARE(view->src1->toPlainText().size(), 5000);
        view->src1->undo();
        QCOMPARE(view->src1->toPlainText(), QStringLiteral("typed by hand"));

        view->src1->selectAll();
        QVERIFY(view->play1->toolTip().contains(QStringLiteral("selection")));

        // The shadow of a message lies over the tools, and lets a press through.
        const QPoint middle = view->translate->mapTo(m_window.get(), view->translate->rect().center());
        const QSignalSpy pressed(view->translate, &QPushButton::clicked);
        tk::ui::showToast(m_window.get(), QStringLiteral("Ready to translate offline"));
        QTest::qWait(50);
        QVERIFY(m_window->childAt(middle) != view->translate);
        QTest::mouseClick(m_window->windowHandle(), Qt::LeftButton, {}, middle);
        QCOMPARE(pressed.count(), 1);
        m_window.reset();
    }

    // Typing in the long list of languages goes to one, and Enter takes it.
    void theVoiceListIsTypedInto()
    {
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        closeSheets();
        auto* settings = m_window->findChild<Settings*>();
        settings->open(m_window.get());
        const auto buttons = settings->sheet()->findChildren<QPushButton*>();
        const auto add = std::ranges::find_if(buttons, [](const QPushButton* button) {
            return button->text() == QStringLiteral("Add a language...");
        });
        QVERIFY(add != buttons.end());
        QTest::qWait(400);
        (*add)->click();
        const QWidget* list = QApplication::activePopupWidget();
        QVERIFY(list != nullptr);
        QTest::qWait(300);
        QVERIFY2(list->height() < 600, qPrintable(QString::number(list->height()))); // not the whole screen
        const auto* rows = list->findChild<QAbstractItemView*>();
        for (const Qt::Key key : {Qt::Key_G, Qt::Key_E, Qt::Key_R, Qt::Key_M}) {
            QTest::keyClick(list->windowHandle(), key);
        }
        QCOMPARE(rows->currentIndex().data().toString(), QStringLiteral("German"));
        QTest::keyClick(list->windowHandle(), Qt::Key_Return);
        QTRY_VERIFY(glate::voices::chosen().contains(QStringLiteral("de")));
        glate::voices::clearVoice(QStringLiteral("de"));
        closeSheets();
        m_window.reset();
    }

    // "Auto Detected" in the history is no language: the box goes back to Auto Detect.
    void anOldEntryOpensAsItWas()
    {
        QObject keep;
        History* store = fill(&keep, 1);
        HistoryRecord record = store->records().first();
        record.from = QStringLiteral("Auto Detected");
        record.to = QStringLiteral("Afrikaans");
        store->restore(record);
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        closeSheets();
        const auto* view = m_window->findChild<MainView*>();
        view->lang1->setCurrentIndex(5);
        m_window->findChild<History*>()->openRecord(record.id);
        QCOMPARE(view->lang1->currentIndex(), 0);
        QCOMPARE(view->lang2->currentText(), QStringLiteral("Afrikaans"));
        QCOMPARE(view->src1->toPlainText(), record.src1);
        store->clear();
        m_window.reset();
    }

    // After a restart Auto Detect is still chosen, and the two can be swapped at once.
    void aRestartKeepsAutoDetect()
    {
        QObject keep;
        History* store = fill(&keep, 1);
        const HistoryRecord record = store->records().first();
        for (const int chosen : {0, 1}) {
            QSettings settings;
            settings.setValue(QStringLiteral("lastTranslation"), record.id);
            settings.setValue(QStringLiteral("lang1"), chosen);
            m_window = std::make_unique<MainWindow>();
            const auto* view = m_window->findChild<MainView*>();
            QCOMPARE(view->src1->toPlainText(), record.src1);
            QCOMPARE(view->lang1->currentIndex() == 0, chosen == 0);
            QVERIFY(view->lang1->currentText().startsWith(record.from));
            QVERIFY(view->switch_lang->isEnabled());
            m_window.reset();
        }
        QSettings().remove(QStringLiteral("lastTranslation"));
        QSettings().setValue(QStringLiteral("lang1"), 0);
        store->clear();
    }

    void theWindowButtonsAnswerThePointer()
    {
        for (const auto theme : {tk::ui::Theme::Light, tk::ui::Theme::Dark}) {
            tk::ui::setTheme(theme);
            QMainWindow window;
            WindowChrome::install(&window, {});
            window.resize(400, 200);
            window.show();
            const auto* strip = window.findChild<QWidget*>(QStringLiteral("AppChromeTitleBar"));
            QVERIFY(strip != nullptr);
            const auto buttons = strip->findChildren<QAbstractButton*>();
            QCOMPARE(buttons.size(), 3);
            for (QAbstractButton* button : buttons) {
                const auto shade = [&] { return button->grab().toImage().pixelColor(8, 15).lightness(); };
                const int before = shade();
                const QPointF middle = button->rect().center();
                QEnterEvent enter(middle, middle, middle);
                QCoreApplication::sendEvent(button, &enter);
                QVERIFY2(std::abs(shade() - before) >= 10, qPrintable(button->toolTip()));
                QEvent leave(QEvent::Leave);
                QCoreApplication::sendEvent(button, &leave);
                QCOMPARE(shade(), before);
            }
        }
        tk::ui::setTheme(tk::ui::Theme::Light);
    }

    // The mark and the language boxes draw their own ring; the style's would be a second one.
    void theTopBarHasOneFocusRing()
    {
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        m_window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
        const auto* view = m_window->findChild<MainView*>();
        for (const QWidget* part :
             std::initializer_list<const QWidget*>{view->mark, view->lang1, view->lang2}) {
            view->history->setFocus(Qt::OtherFocusReason);
            QTest::qWait(50);
            const QRect around(part->mapTo(m_window.get(), QPoint(0, 0)) - QPoint(5, 5),
                               part->size() + QSize(10, 10));
            const QImage before = m_window->grab(around).toImage();
            for (int i = 0; i < 30 && !part->hasFocus(); i++) {
                QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            }
            QVERIFY(part->hasFocus());
            QTest::qWait(50);
            const QImage after = m_window->grab(around).toImage();
            const int middle = before.width() / 2;
            QVERIFY2(before.pixel(middle, 6) != after.pixel(middle, 6), qPrintable(part->objectName()));
            for (int y = 0; y < 5; y++) {
                QCOMPARE(after.pixel(middle, y), before.pixel(middle, y));
            }
        }
        m_window.reset();
    }

    void theTextToShareCanBeMadeTaller()
    {
        MainWindow window;
        window.resize(900, 900);
        window.show();
        // Taller lines than the interface's own font has.
        auto* share = new Share(QString::fromUtf8("\u0928\u092e\u0938\u094d\u0924\u0947 ").repeated(70),
                                QStringLiteral("hi"));
        share->open(&window);
        auto* area = share->findChild<QPlainTextEdit*>();
        auto* handle = area->findChild<QWidget*>(QStringLiteral("heightHandle"));
        QVERIFY(handle != nullptr);
        QTest::qWait(300);
        const QTextBlock last = area->document()->lastBlock();
        const qreal text = area->document()->documentLayout()->blockBoundingRect(last).height();
        // Without a font for the script the text takes more than the six lines it opens with.
        qreal line = 0;
        for (int i = 0; i < last.layout()->lineCount(); i++) {
            line = std::max(line, last.layout()->lineAt(i).height());
        }
        QVERIFY2(area->viewport()->height() >= std::min(text, 6 * line),
                 qPrintable(QStringLiteral("%1 in %2").arg(text).arg(area->viewport()->height())));

        const int before = area->height();
        const QPoint at = handle->rect().center();
        const auto drag = [&](int by) {
            QTest::mousePress(handle, Qt::LeftButton, {}, at);
            QMouseEvent move(QEvent::MouseMove, at, handle->mapToGlobal(at) + QPoint(0, by), Qt::NoButton,
                             Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(handle, &move);
            QTest::mouseRelease(handle, Qt::LeftButton, {}, at);
        };
        drag(120);
        const int dragged = area->height();
        QVERIFY(std::abs(dragged - before - 120) <= area->fontMetrics().lineSpacing());
        area->appendPlainText(QStringLiteral("more"));
        QCOMPARE(area->height(), dragged);
        drag(-1000);
        QVERIFY(area->height() < before);
        QCOMPARE(area->verticalScrollBarPolicy(), Qt::ScrollBarAsNeeded);
    }

    void aCutLanguageKeepsItsLook()
    {
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        QComboBox* box = m_window->findChild<MainView*>()->lang1;
        const auto edge = [box] { return box->grab().toImage().pixelColor(2, box->height() / 2); };
        const QColor whole = edge();
        QVERIFY(box->toolTip().isEmpty());
        box->setFixedWidth(70);
        QVERIFY(!box->toolTip().isEmpty());
        QCOMPARE(edge(), whole);
        m_window.reset();
    }

    void ffmpegGetsOneChain()
    {
        AudioOptions options;
        options.speed = 1.5;
        options.fadeOut = 2;
        const QStringList args = ffmpegArguments({QStringLiteral("a.mp3"), QStringLiteral("b.mp3")}, options,
                                                 QStringLiteral("out.mp3"));
        QCOMPARE(args.at(args.indexOf(QStringLiteral("-filter_complex")) + 1),
                 QStringLiteral("[0:a][1:a]concat=n=2:v=0:a=1,atempo=1.50,areverse,afade=t=in:st=0:d=2.00,"
                                "areverse[out]"));
        QVERIFY(args.contains(QStringLiteral("192k")));
        options.bitrate = 0;
        QVERIFY(!ffmpegArguments({QStringLiteral("a.mp3")}, options, QStringLiteral("o.wav"))
                     .contains(QStringLiteral("-b:a")));
    }
};

QTEST_MAIN(TestGuards)
#include "tst_guards.moc"
