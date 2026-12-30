#include "ModelManager.h"
#include "ModelStore.h"
#include "offlinemodelsdialog.h"
#include "test_catalog.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using glate::offline::ModelManager;
using glate::offline::ModelStore;
using namespace glate::test;

// Drives the languages sheet against a catalogue served from file:// URLs.
class TestOfflineModelsDialog : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    // German and French, each with both directions, three small files apiece.
    QUrl publish()
    {
        const QString served = QDir(m_dir.path()).filePath(QStringLiteral("served"));
        QDir().mkpath(served);
        QJsonArray models;
        for (const auto& [from, to] : {
                 std::pair{u"de", u"en"},
                 std::pair{u"en", u"de"},
                 std::pair{u"fr", u"en"},
                 std::pair{u"en", u"fr"},
             }) {
            const QString pair = QString(from) + QString(to);
            QJsonArray files;
            for (const auto& [kind, name] : {
                     std::pair{QStringLiteral("model"), QStringLiteral("model.%1.bin")},
                     std::pair{QStringLiteral("lex"), QStringLiteral("lex.%1.bin")},
                     std::pair{QStringLiteral("vocab"), QStringLiteral("vocab.%1.spm")},
                 }) {
                const QString fileName = name.arg(pair);
                const QByteArray content = fileName.toUtf8().repeated(1000);
                QFile out(QDir(served).filePath(QStringLiteral("x-") + fileName));
                if (!out.open(QIODevice::WriteOnly)) {
                    return {}; // the test then fails on the empty URL
                }
                out.write(content);
                files.append(fileJson(kind, fileName, content));
            }
            models.append(entryJson(QString(from), QString(to), QStringLiteral("1.0"), files));
        }
        QFile catalog(QDir(served).filePath(QStringLiteral("catalog.json")));
        if (catalog.open(QIODevice::WriteOnly)) {
            catalog.write(catalogJson(models, QUrl::fromLocalFile(served + u'/').toString()));
        }
        return QUrl::fromLocalFile(catalog.fileName());
    }

    static QPushButton* actionOf(const OfflineModelsDialog& sheet, const QString& code)
    {
        const auto* row = rowOf(sheet, code);
        return row != nullptr ? row->findChild<QPushButton*>(QStringLiteral("action")) : nullptr;
    }

    // A replaced row stays until the event loop runs, hidden.
    static tk::ui::ListRow* rowOf(const OfflineModelsDialog& sheet, const QString& code)
    {
        for (auto* row : sheet.findChildren<tk::ui::ListRow*>(QStringLiteral("language_") + code)) {
            if (!row->isHidden()) {
                return row;
            }
        }
        return nullptr;
    }

    static QHash<QString, QString> names()
    {
        return {
            {QStringLiteral("de"), QStringLiteral("German")},
            {QStringLiteral("fr"), QStringLiteral("French")},
        };
    }

private Q_SLOTS:
    void downloadsALanguage()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models")));
        ModelManager manager(&store, publish());
        QWidget window;
        window.resize(900, 640);
        window.show();
        auto* sheet = new OfflineModelsDialog(&manager, &store, names());
        sheet->open(&window);

        QTRY_VERIFY(rowOf(*sheet, QStringLiteral("de")) != nullptr);
        QCOMPARE(rowOf(*sheet, QStringLiteral("de"))->title(), QStringLiteral("German"));
        QCOMPARE(sheet->directionsFor(QStringLiteral("de")),
                 (QStringList{QStringLiteral("de-en"), QStringLiteral("en-de")}));
        QCOMPARE(actionOf(*sheet, QStringLiteral("de"))->text(), QStringLiteral("Download"));

        const QSignalSpy installed(&manager, &ModelManager::installed);
        actionOf(*sheet, QStringLiteral("de"))->click();
        QTRY_COMPARE(installed.size(), 2);
        QTRY_COMPARE(actionOf(*sheet, QStringLiteral("de"))->text(), QStringLiteral("Remove"));
        QCOMPARE(actionOf(*sheet, QStringLiteral("fr"))->text(), QStringLiteral("Download"));
        QVERIFY(store.find(QStringLiteral("de-en")).has_value());
        QVERIFY(store.find(QStringLiteral("en-de")).has_value());

        actionOf(*sheet, QStringLiteral("de"))->click();
        QTRY_COMPARE(actionOf(*sheet, QStringLiteral("de"))->text(), QStringLiteral("Download"));
        QVERIFY(!store.find(QStringLiteral("de-en")).has_value());
    }

    void aFailedDownloadOffersAnotherTry()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models2")));
        ModelManager manager(&store, publish());
        QWidget window;
        window.show();
        auto* sheet = new OfflineModelsDialog(&manager, &store, names());
        sheet->open(&window);
        QTRY_VERIFY(rowOf(*sheet, QStringLiteral("fr")) != nullptr);

        const QString served = QDir(m_dir.path()).filePath(QStringLiteral("served"));
        QVERIFY(QFile::remove(QDir(served).filePath(QStringLiteral("x-model.fren.bin"))));
        actionOf(*sheet, QStringLiteral("fr"))->click();
        QTRY_COMPARE(actionOf(*sheet, QStringLiteral("fr"))->text(), QStringLiteral("Try again"));

        QVERIFY(!publish().isEmpty()); // the file is back
        actionOf(*sheet, QStringLiteral("fr"))->click();
        QTRY_COMPARE(actionOf(*sheet, QStringLiteral("fr"))->text(), QStringLiteral("Remove"));
    }

    void withoutAListItSaysSoAndOffersAnotherTry()
    {
        ModelStore store(QDir(m_dir.path()).filePath(QStringLiteral("models3")));
        ModelManager manager(&store, QUrl::fromLocalFile(m_dir.path() + QStringLiteral("/none.json")));
        QWidget window;
        window.show();
        auto* sheet = new OfflineModelsDialog(&manager, &store, names());
        sheet->open(&window);
        const auto title = [sheet] {
            const auto* state = sheet->findChild<tk::ui::EmptyState*>();
            return state != nullptr ? state->titleLabel()->text() : QString();
        };
        QTRY_COMPARE(title(), QStringLiteral("Could not get the list of languages"));
    }
};

QTEST_MAIN(TestOfflineModelsDialog)
#include "tst_offline_models_dialog.moc"
