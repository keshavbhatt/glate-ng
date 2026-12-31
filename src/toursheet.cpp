#include "toursheet.h"
#include "quicksource.h"

#include "licenseservice.h"

#include <QPushButton>
#include <QVBoxLayout>

using namespace tk::ui;
using glate::shortcut::GlobalShortcut;

TourSheet::TourSheet(const GlobalShortcut *shortcut, bool typed, bool offline, QWidget *parent)
    : Sheet(tr("What Glate can do"), parent), m_shortcut(shortcut) {
  setObjectName(QStringLiteral("tourSheet"));
  setWidthPx(560);
  auto *list = new QWidget(this);
  QVBoxLayout *rows = listColumn(list);
  body()->addWidget(list);

  QPushButton *example =
      addStep(rows, QStringLiteral("languages"), tr("Translate a text"),
              tr("Type or paste it, then press Translate or Shift+Enter. Glate finds the language "
                 "by itself."),
              typed ? QString() : tr("Try an example"));
  if (example != nullptr) {
    connect(example, &QPushButton::clicked, this, [this] {
      finish(true);
      emit exampleRequested();
    });
  }

  m_choose = addStep(rows, QStringLiteral("keyboard"), tr("Translate from any app"), QString(),
                     tr("Change keys..."));
  m_keys = m_last;
  connect(m_choose, &QPushButton::clicked, this, &TourSheet::keysRequested);
  connect(m_shortcut, &GlobalShortcut::stateChanged, this, &TourSheet::showKeys);
  showKeys();

  if (offline) {
    const QPushButton *languages =
        addStep(rows, QStringLiteral("laptop"), tr("Translate without internet"),
                tr("Download a language once. The mark at the top switches between online and "
                   "offline."),
                tr("Languages..."));
    if (LicenseService::instance()->showsProLabel())
      m_last->setTitleMark(proMark());
    connect(languages, &QPushButton::clicked, this, &TourSheet::languagesRequested);
  }

  const QPushButton *voices =
      addStep(rows, QStringLiteral("volume-2"), tr("Listen to it"),
              tr("The speaker under a text reads it aloud, in the voice you choose."),
              tr("Voices..."));
  connect(voices, &QPushButton::clicked, this, &TourSheet::voicesRequested);

  addStep(rows, QStringLiteral("history"), tr("Find it again"),
          tr("History keeps your translations. Line by line shows them side by side."));

  const FootButtons foot = setFoot(tr("Start translating"));
  foot.cancel->hide(); // it would do the same
  connect(foot.primary, &QPushButton::clicked, this, [this] { finish(true); });
}

QPushButton *TourSheet::addStep(QVBoxLayout *rows, const QString &icon, const QString &title,
                                const QString &note, const QString &action) {
  m_last = new ListRow(title);
  m_last->setFlush(true); // in line with the title
  m_last->setLeadingIcon(icon);
  m_last->setNote(note, State::Note, /*wraps=*/true);
  QPushButton *made = nullptr;
  if (!action.isEmpty()) {
    made = button(action, Kind::Default, Size::Small);
    m_last->addAction(made);
  }
  rows->addWidget(m_last);
  return made;
}

void TourSheet::showKeys() {
  const bool works = m_shortcut->state() == GlobalShortcut::State::Active;
  const QString now = glate::kTranslatesCopied ? tr("Copy text anywhere, then press %1.")
                                               : tr("Select text anywhere, then press %1.");
  const QString later = glate::kTranslatesCopied
                            ? tr("Copy text anywhere, then press the keys you choose for it.")
                            : tr("Select text anywhere, then press the keys you choose for it.");
  m_keys->setNote(works ? now.arg(m_shortcut->trigger()) : later,
                  State::Note, /*wraps=*/true);
  m_choose->setText(works ? tr("Change keys...") : tr("Choose keys..."));
}
