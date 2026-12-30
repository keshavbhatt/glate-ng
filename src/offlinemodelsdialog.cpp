#include "offlinemodelsdialog.h"

#include "Diagnostics.h"
#include "Languages.h"
#include "ModelManager.h"
#include "ModelStore.h"

#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QToolButton>

#include <algorithm>
#include <utility>

using glate::offline::ModelManager;
using namespace tk::ui;

namespace {

QString megabytes(qint64 bytes)
{
    return QLocale().toString(std::max(1, qRound(double(bytes) / 1e6)));
}

} // namespace

OfflineModelsDialog::OfflineModelsDialog(ModelManager* manager, const glate::offline::ModelStore* store,
                                         QHash<QString, QString> languageNames, QWidget* parent)
    : ListSheet(tr("Offline languages"), 600, 540, parent)
    , m_manager(manager)
    , m_store(store)
    , m_names(std::move(languageNames))
    , m_search(tk::ui::searchField(tr("Search languages"), {}, this))
    , m_rows(nullptr)
    , m_check(nullptr)
{
    setObjectName(QStringLiteral("offlineLanguagesSheet"));
    m_search->setAccessibleName(tr("Search languages"));
    m_search->setFixedWidth(scaled(190));
    titleRow()->insertWidget(titleRow()->indexOf(closeButton()), m_search);
    connect(m_search, &QLineEdit::textChanged, this, &OfflineModelsDialog::applyFilter);

    auto* intro = new Paragraph(tr("Each language is translated to and from English on this computer. Two "
                                   "others go through English, so download both."));
    setTone(intro, Tone::Muted);
    top()->addWidget(intro);

    auto* column = new QVBoxLayout(list());
    column->setContentsMargins(listMargins());
    m_rows = listColumn();
    column->addLayout(m_rows);
    column->addStretch(1);

    setCloseFoot();
    m_check = button(tr("Check for updates"));
    m_check->setObjectName(QStringLiteral("checkUpdates"));
    m_check->setToolTip(tr("Read the list again and look for newer versions"));
    setBusyWords(m_check, tr("Checking..."));
    connect(m_check, &QPushButton::clicked, this, &OfflineModelsDialog::fetchList);
    addFootLead(m_check);

    connect(m_manager, &ModelManager::catalogChanged, this, [this] {
        m_fetching = false;
        m_listFailure.clear();
        rebuild();
    });
    connect(m_manager, &ModelManager::catalogFailed, this, [this](const QString& reason) {
        m_fetching = false;
        m_listFailure = glate::shell::urlsToHosts(reason);
        if (m_languages.isEmpty()) {
            rebuild();
        }
        updateSummary();
    });
    connect(m_manager, &ModelManager::downloadProgress, this, &OfflineModelsDialog::showProgress);
    connect(m_manager, &ModelManager::installed, this, &OfflineModelsDialog::refreshAll);
    connect(m_manager, &ModelManager::removed, this, &OfflineModelsDialog::refreshAll);
    connect(m_manager, &ModelManager::queueChanged, this, &OfflineModelsDialog::refreshAll);
    connect(m_manager, &ModelManager::installFailed, this, [this](const QString& id, const QString& why) {
        if (Language* language = languageOf(id)) {
            language->failure = glate::shell::urlsToHosts(why);
        }
        refreshAll();
    });

    if (m_manager->catalog()) {
        rebuild();
    } else {
        fetchList();
    }
}

// ---- What there is ----

QStringList OfflineModelsDialog::directionsFor(const QString& glateCode) const
{
    QStringList ids;
    const auto& catalog = m_manager->catalog();
    if (!catalog) {
        return ids;
    }
    const QString code = glate::offline::toModelCode(glateCode);
    const QString pivot = glate::offline::kPivotLanguage.toString();
    for (const auto& [from, to] : {std::pair{code, pivot}, std::pair{pivot, code}}) {
        if (catalog->find(from, to) != nullptr) {
            ids.append(from + u'-' + to);
        }
    }
    return ids;
}

bool OfflineModelsDialog::isInstalled(const QString& glateCode) const
{
    const QStringList ids = directionsFor(glateCode);
    return !ids.isEmpty() && std::all_of(ids.cbegin(), ids.cend(),
                                         [this](const QString& id) { return m_store->find(id).has_value(); });
}

OfflineModelsDialog::Language* OfflineModelsDialog::find(const QString& code)
{
    const auto at = std::find_if(m_languages.begin(), m_languages.end(),
                                 [&code](const Language& language) { return language.code == code; });
    return at == m_languages.end() ? nullptr : &*at;
}

OfflineModelsDialog::Language* OfflineModelsDialog::languageOf(const QString& directionId)
{
    const auto at =
        std::find_if(m_languages.begin(), m_languages.end(), [this, &directionId](const Language& language) {
            return directionsFor(language.code).contains(directionId);
        });
    return at == m_languages.end() ? nullptr : &*at;
}

OfflineModelsDialog::Status OfflineModelsDialog::statusOf(const Language& language) const
{
    const QStringList ids = directionsFor(language.code);
    const QString active = m_manager->activeDownload();
    if (ids.contains(active)) {
        return Status::Downloading;
    }
    if (std::any_of(ids.cbegin(), ids.cend(),
                    [this](const QString& id) { return m_manager->isQueued(id); })) {
        return Status::Waiting;
    }
    if (!language.failure.isEmpty()) {
        return Status::Failed;
    }
    if (!isInstalled(language.code)) {
        return Status::Available;
    }
    const QStringList updates = m_manager->updatesAvailable();
    const bool outdated =
        std::any_of(ids.cbegin(), ids.cend(), [&updates](const QString& id) { return updates.contains(id); });
    return outdated ? Status::Outdated : Status::Installed;
}

// ---- What is done ----

void OfflineModelsDialog::fetchList()
{
    m_fetching = true;
    m_listFailure.clear();
    if (m_languages.isEmpty()) {
        rebuild();
    }
    updateSummary();
    m_manager->refreshCatalog();
}

void OfflineModelsDialog::downloadLanguages(const QStringList& glateCodes)
{
    const QStringList updates = m_manager->updatesAvailable();
    for (const QString& code : glateCodes) {
        QStringList wanted;
        for (const QString& id : directionsFor(code)) {
            if (!m_store->find(id) || updates.contains(id)) {
                wanted.append(id);
            }
        }
        if (Language* language = find(code)) {
            language->failure.clear();
            language->fetching = wanted;
        }
        for (const QString& id : std::as_const(wanted)) {
            m_manager->install(id);
        }
    }
    refreshAll();
    if (Language* first = find(glateCodes.value(0)); first != nullptr && first->row != nullptr) {
        scroll()->ensureWidgetVisible(first->row);
    }
}

void OfflineModelsDialog::cancelLanguage(const QString& code)
{
    const QStringList ids = directionsFor(code);
    // The one waiting first, so that it does not start when the other stops.
    for (auto id = ids.crbegin(); id != ids.crend(); ++id) {
        m_manager->cancel(*id);
    }
    refreshAll();
}

void OfflineModelsDialog::removeLanguage(const QString& code)
{
    for (const QString& id : directionsFor(code)) {
        m_manager->remove(id);
    }
    refreshAll();
}

// ---- The rows ----

void OfflineModelsDialog::rebuild()
{
    // Failures and running downloads outlive a new list.
    const QList<Language> before = std::exchange(m_languages, {});
    for (const Language& language : before) {
        if (language.row != nullptr) {
            language.row->hide();
            m_rows->removeWidget(language.row);
            language.row->deleteLater();
        }
    }

    const auto& catalog = m_manager->catalog();
    if (catalog) {
        QStringList codes;
        for (const auto& entry : catalog->models) {
            for (const QString& side : {entry.from, entry.to}) {
                const QString code = glate::offline::toGlateCode(side);
                if (side != glate::offline::kPivotLanguage && !codes.contains(code)) {
                    codes.append(code);
                }
            }
        }
        for (const QString& code : std::as_const(codes)) {
            Language language;
            language.code = code;
            language.name = m_names.value(code, code);
            for (const QString& id : directionsFor(code)) {
                language.size += catalog->find(id)->totalSize();
            }
            for (const Language& old : before) {
                if (old.code == code) {
                    language.fetching = old.fetching;
                    language.failure = old.failure;
                }
            }
            m_languages.append(language);
        }
        // Downloaded languages first, then by name. The order holds while the sheet is open, so
        // no row moves away from under the pointer.
        const auto order = [this](const Language& a, const Language& b) {
            const bool installed = isInstalled(a.code);
            return installed != isInstalled(b.code) ? installed : a.name.localeAwareCompare(b.name) < 0;
        };
        std::sort(m_languages.begin(), m_languages.end(), order);
        for (Language& language : m_languages) {
            language.status = statusOf(language);
            fillRow(language);
        }
    }
    m_search->setVisible(!m_languages.isEmpty());
    applyFilter();
    updateSummary();
}

void OfflineModelsDialog::fillRow(Language& language)
{
    auto* row = new ListRow(language.name, list());
    const int at = language.row != nullptr ? m_rows->indexOf(language.row) : m_rows->count();
    const bool keyboard = language.row != nullptr && hasKeyboard(language.row);
    if (language.row != nullptr) {
        row->setVisible(!language.row->isHidden());
        language.row->hide();
        m_rows->removeWidget(language.row);
        language.row->deleteLater(); // its button may be the one pressed
    }
    m_rows->insertWidget(at, row);
    language.row = row;
    row->setObjectName(QStringLiteral("language_") + language.code);

    const auto act = [this, row, code = language.code](const QString& words, const QString& icon,
                                                       const QString& tip, Kind kind, auto run) {
        QPushButton* made = button(words, kind, Size::Small, icon, row);
        made->setObjectName(QStringLiteral("action"));
        made->setToolTip(tip);
        connect(made, &QPushButton::clicked, this, [this, code, run] { (this->*run)(code); });
        row->addAction(made);
    };
    const auto download = &OfflineModelsDialog::downloadLanguages;
    const auto fetch = [this, row, download, code = language.code](const QString& words, const QString& icon,
                                                                   const QString& tip) {
        QPushButton* made = button(words, Kind::Default, Size::Small, icon, row);
        made->setObjectName(QStringLiteral("action"));
        made->setToolTip(tip);
        connect(made, &QPushButton::clicked, this, [this, download, code] { (this->*download)({code}); });
        row->addAction(made);
    };
    const QString size = tr("%1 MB").arg(megabytes(language.size));
    switch (language.status) {
    case Status::Available:
        row->setMeta(size);
        fetch(tr("Download"), QStringLiteral("download"), tr("Download %1").arg(language.name));
        break;
    case Status::Installed:
        row->setMeta(size);
        row->setBadge(tr("Downloaded"), BadgeKind::Success);
        act(tr("Remove"), {}, tr("Remove %1 from this computer").arg(language.name), Kind::Flat,
            &OfflineModelsDialog::removeLanguage);
        break;
    case Status::Outdated:
        row->setMeta(size);
        row->setBadge(tr("Update available"), BadgeKind::Accent);
        fetch(tr("Update"), QStringLiteral("download"),
              tr("Download the new version of %1").arg(language.name));
        break;
    case Status::Downloading:
        row->setBusy(tr("Downloading..."));
        act(tr("Cancel"), {}, tr("Stop downloading %1").arg(language.name), Kind::Default,
            &OfflineModelsDialog::cancelLanguage);
        break;
    case Status::Waiting: {
        const Language* first = languageOf(m_manager->activeDownload());
        row->setNote(first != nullptr ? tr("Waiting for %1 to finish.").arg(first->name)
                                      : tr("Waiting."));
        act(tr("Cancel"), {}, tr("Do not download %1").arg(language.name), Kind::Default,
            &OfflineModelsDialog::cancelLanguage);
        break;
    }
    case Status::Failed:
        row->setMeta(size);
        row->setNote(tr("The download stopped: %1").arg(language.failure), State::Error, true);
        fetch(tr("Try again"), {}, tr("Download %1").arg(language.name));
        break;
    }
    keepRowOrder(m_rows, m_search);
    if (keyboard) {
        giveKeyboard(row);
    }
}

void OfflineModelsDialog::refresh(Language& language)
{
    const Status now = statusOf(language);
    // A waiting row names the language before it, which changes.
    if (now != language.status || now == Status::Waiting || now == Status::Failed) {
        language.status = now;
        fillRow(language);
    }
}

void OfflineModelsDialog::refreshAll()
{
    for (Language& language : m_languages) {
        refresh(language);
    }
    updateSummary();
}

void OfflineModelsDialog::showProgress(const QString& directionId, qint64 received)
{
    Language* language = languageOf(directionId);
    if (language == nullptr || language->row == nullptr || !m_manager->catalog()) {
        return;
    }
    refresh(*language);
    if (language->status != Status::Downloading) {
        return;
    }
    // Two directions a language: what is done of both.
    const QStringList ids =
        language->fetching.contains(directionId) ? language->fetching : directionsFor(language->code);
    qint64 done = received;
    qint64 all = 0;
    for (const QString& id : ids) {
        const auto* entry = m_manager->catalog()->find(id);
        const qint64 size = entry != nullptr ? entry->totalSize() : 0;
        all += size;
        if (id != directionId && !m_manager->isQueued(id)) {
            done += size;
        }
    }
    language->row->setBusy(
        tr("Downloading, %1 of %2 MB").arg(done < 500000 ? QStringLiteral("0") : megabytes(done), megabytes(all)));
}

void OfflineModelsDialog::updateSummary()
{
    setBusy(m_check, m_fetching && !m_languages.isEmpty() ? tr("Checking...") : QString());
    m_check->setVisible(!m_languages.isEmpty());
    if (m_languages.isEmpty()) {
        setFootLine(State::Note, {});
        return;
    }
    if (!m_listFailure.isEmpty()) {
        setFootLine(State::Error, tr("Could not check: %1").arg(m_listFailure));
        return;
    }
    qint64 bytes = 0;
    for (const auto& model : m_store->installed()) {
        bytes += model.size;
    }
    const auto count = std::count_if(m_languages.cbegin(), m_languages.cend(),
                                     [this](const Language& language) { return isInstalled(language.code); });
    setFootLine(State::Note, count == 0   ? tr("No languages downloaded")
                             : count == 1 ? tr("1 language uses %1 MB").arg(megabytes(bytes))
                                          : tr("%1 languages use %2 MB").arg(count).arg(megabytes(bytes)));
    footLine()->setMarkShown(false);
}

void OfflineModelsDialog::applyFilter()
{
    const QString needle = m_search->text().trimmed();
    int shown = 0;
    for (const Language& language : std::as_const(m_languages)) {
        const bool holds = language.name.contains(needle, Qt::CaseInsensitive);
        language.row->setVisible(holds);
        shown += holds ? 1 : 0;
    }
    if (shown > 0) {
        showState(nullptr);
        return;
    }
    if (!m_languages.isEmpty()) {
        auto* none = new EmptyState(QStringLiteral("search"), tr("Nothing matches \"%1\"").arg(needle),
                                    tr("This language cannot be translated offline yet, or it has "
                                       "another name here."));
        QPushButton* reset = button(tr("Clear the search"));
        connect(reset, &QPushButton::clicked, m_search, &QLineEdit::clear);
        none->addAction(reset);
        showState(none);
    } else if (m_fetching) {
        auto* loading = new EmptyState(QStringLiteral("languages"), {}, {});
        loading->setLoading(tr("Getting the list of languages..."));
        showState(loading);
    } else {
        auto* failed = new EmptyState(
            QStringLiteral("circle-alert"), tr("Could not get the list of languages"),
            tr("%1. Languages you have downloaded keep working.").arg(m_listFailure), EmptyKind::Failed);
        QPushButton* again =
            button(tr("Try again"), Kind::Primary, Size::Default, QStringLiteral("refresh-cw"));
        connect(again, &QPushButton::clicked, this, &OfflineModelsDialog::fetchList);
        failed->addAction(again);
        showState(failed);
    }
}

void OfflineModelsDialog::showState(EmptyState* state)
{
    if (m_state != nullptr) {
        m_state->hide();
        m_state->deleteLater();
    }
    m_state = state;
    if (state != nullptr) {
        static_cast<QVBoxLayout*>(list()->layout())->insertWidget(0, state, 1);
    }
}
