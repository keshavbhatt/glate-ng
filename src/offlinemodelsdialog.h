#pragma once

#include "listsheet.h"

#include <QHash>
#include <QStringList>

class QLabel;
class QLineEdit;

namespace glate::offline {
class ModelManager;
class ModelStore;
} // namespace glate::offline

// Offline languages (DOCS/mocks/offline.html): the languages that can be translated on this
// computer, to download or remove. A language means both of its directions (to and from
// English), which is how people think of it; English itself needs no download.
class OfflineModelsDialog : public ListSheet
{
    Q_OBJECT

public:
    // `languageNames` maps glate language codes to display names.
    OfflineModelsDialog(glate::offline::ModelManager* manager, const glate::offline::ModelStore* store,
                        QHash<QString, QString> languageNames, QWidget* parent = nullptr);

    // Queues the downloads for these glate language codes.
    void downloadLanguages(const QStringList& glateCodes);

    // Direction ids ("de-en", "en-de") a glate language needs, as listed in the catalogue.
    [[nodiscard]] QStringList directionsFor(const QString& glateCode) const;

private:
    enum class Status
    {
        Available,
        Installed,
        Outdated,
        Waiting,
        Downloading,
        Failed,
    };
    struct Language
    {
        QString code;
        QString name;
        qint64 size = 0;
        Status status = Status::Available;
        QStringList fetching; // the directions this download is for
        QString failure;
        tk::ui::ListRow* row = nullptr;
    };

    void rebuild();
    void fillRow(Language& language);
    void refresh(Language& language);
    void refreshAll();
    void showProgress(const QString& directionId, qint64 received);
    void updateSummary();
    void applyFilter();
    void showState(tk::ui::EmptyState* state);
    void fetchList();
    void removeLanguage(const QString& code);
    void cancelLanguage(const QString& code);
    [[nodiscard]] Status statusOf(const Language& language) const;
    [[nodiscard]] Language* find(const QString& code);
    [[nodiscard]] Language* languageOf(const QString& directionId);
    [[nodiscard]] bool isInstalled(const QString& glateCode) const;

    glate::offline::ModelManager* m_manager;
    const glate::offline::ModelStore* m_store;
    QHash<QString, QString> m_names;
    QLineEdit* m_search;
    QVBoxLayout* m_rows;
    tk::ui::EmptyState* m_state = nullptr;
    QPushButton* m_check;
    QList<Language> m_languages;
    bool m_fetching = false;
    QString m_listFailure;
};
