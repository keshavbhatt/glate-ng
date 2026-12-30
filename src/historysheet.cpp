#include "historysheet.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QScrollBar>
#include <QToolButton>

#include <algorithm>
#include <utility>

using namespace tk::ui;

namespace {

// "Portuguese" for "Portuguese (Portugal, Brazil)": the row is for the texts. The two kinds of
// Chinese keep theirs.
QString shortName(const QString &language) {
  return language.startsWith(QLatin1String("Chinese")) ? language
                                                       : language.section(QStringLiteral(" ("), 0, 0);
}

} // namespace

HistorySheet::HistorySheet(History *history, QWidget *parent)
    : ListSheet(tr("History"), 780, 540, parent), m_history(history) {
  setObjectName(QStringLiteral("historySheet"));
  m_search = tk::ui::searchField(tr("Search history"), {}, this);
  m_search->setAccessibleName(tr("Search history"));
  m_search->setFixedWidth(scaled(220));
  titleRow()->insertWidget(titleRow()->indexOf(closeButton()), m_search);

  m_head = new QWidget(this);
  auto *head = new QHBoxLayout(m_head);
  head->setContentsMargins(0, 0, 0, 0);
  m_count = label(QString(), Role::Small, Tone::Muted, m_head);
  m_order = new SegmentBox({tr("Newest first"), tr("Oldest first")}, 0, nullptr, m_head);
  m_order->setSmall(true);
  head->addWidget(m_count, 1);
  head->addWidget(m_order);
  top()->addWidget(m_head);

  auto *column = new QVBoxLayout(list());
  column->setContentsMargins(listMargins());
  column->setSpacing(0);
  m_rows = new LongList([this](int index) { return makeRow(index); }, list());
  column->addWidget(m_rows);
  column->addStretch(1);

  setCloseFoot();
  m_clear = button(tr("Clear history"), Kind::Default, Size::Default, QStringLiteral("trash"));
  m_clear->setToolTip(tr("Asks first"));
  connect(m_clear, &QPushButton::clicked, this, &HistorySheet::askToClear);
  addFootLead(m_clear);

  connect(m_search, &QLineEdit::textChanged, this, [this] {
    m_current = 0;
    refresh();
    scroll()->verticalScrollBar()->setValue(0);
  });
  connect(m_order, &SegmentBox::currentChanged, this, [this] {
    m_current = 0;
    refresh();
  });
  connect(m_history, &History::changed, this, &HistorySheet::refresh);
  // The arrows, Enter and Delete work from the search field and from the list alike.
  m_search->installEventFilter(this);
  installEventFilter(this);
  refresh();
}

void HistorySheet::refresh() {
  const QString needle = m_search->text().trimmed();
  m_shown.clear();
  for (const HistoryRecord &record : m_history->records()) {
    const auto holds = [&needle](const QString &text) {
      return text.contains(needle, Qt::CaseInsensitive);
    };
    if (needle.isEmpty() || holds(record.src1) || holds(record.src2) || holds(record.from) ||
        holds(record.to))
      m_shown.append(record);
  }
  if (m_order->current() == 1)
    std::reverse(m_shown.begin(), m_shown.end());
  m_current = std::clamp(m_current, 0, std::max(0, int(m_shown.size()) - 1));

  const qsizetype all = m_history->records().size();
  const QLocale locale;
  const QString total = all == 1 ? tr("1 translation") : tr("%1 translations").arg(locale.toString(all));
  m_count->setText(m_shown.size() == all
                       ? total
                       : tr("%1 of %2").arg(locale.toString(m_shown.size()), total));
  m_head->setVisible(all > 0);
  m_search->setVisible(all > 0);
  m_clear->setVisible(all > 0);

  if (m_none != nullptr)
    std::exchange(m_none, nullptr)->deleteLater();
  if (m_shown.isEmpty()) {
    if (all == 0) {
      m_none = new EmptyState(QStringLiteral("history"), tr("No translations yet"),
                              tr("What you translate is kept here, on this computer, so you can "
                                 "open it again."),
                              EmptyKind::Neutral, list());
    } else {
      m_none = new EmptyState(QStringLiteral("search"), tr("Nothing matches \"%1\"").arg(needle),
                              tr("Search looks in both texts and in the names of the languages."),
                              EmptyKind::Neutral, list());
      QPushButton *reset = button(tr("Clear the search"));
      connect(reset, &QPushButton::clicked, m_search, &QLineEdit::clear);
      m_none->addAction(reset);
    }
    static_cast<QVBoxLayout *>(list()->layout())->insertWidget(0, m_none, 1);
  }
  m_rows->setVisible(!m_shown.isEmpty());
  m_rows->setCount(int(m_shown.size()));
  m_rows->refresh();
}

QWidget *HistorySheet::makeRow(int index) {
  const HistoryRecord &record = m_shown.at(index);
  auto *row = new ListRow(record.src1.simplified());
  row->setNote(record.src2.simplified());
  row->setMeta(tr("%1 to %2").arg(shortName(record.from), shortName(record.to)) + QStringLiteral("  ") +
               whenText(record.when));
  if (record.offline)
    row->setBadge(tr("Offline"), BadgeKind::Neutral);
  row->setSelected(index == m_current);
  row->setClickable(true);
  connect(row, &ListRow::clicked, this, [this, index] { select(index); });
  QPushButton *show = button(tr("Open"), Kind::Default, Size::Small);
  show->setToolTip(tipWithKey(tr("Show it in the main window"), QKeySequence(Qt::Key_Return)));
  connect(show, &QPushButton::clicked, this, [this, index] { openRow(index); }, Qt::QueuedConnection);
  row->addAction(show);
  QToolButton *drop = iconButton(QStringLiteral("x"), tr("Remove from history"), {}, Kind::Flat,
                                 Size::Small);
  drop->setToolTip(tipWithKey(tr("Remove from history"), QKeySequence(Qt::Key_Delete)));
  // The row goes with the press on it, so it is let go first.
  connect(drop, &QToolButton::clicked, this, [this, index] { removeRow(index); },
          Qt::QueuedConnection);
  row->addAction(drop);
  return row;
}

void HistorySheet::select(int index) {
  if (index < 0 || index >= m_shown.size())
    return;
  if (auto *old = qobject_cast<ListRow *>(m_rows->row(m_current)))
    old->setSelected(false);
  m_current = index;
  m_rows->reveal(index);
  if (auto *row = qobject_cast<ListRow *>(m_rows->row(index)))
    row->setSelected(true);
}

void HistorySheet::openRow(int index) {
  if (index < 0 || index >= m_shown.size())
    return;
  const QString id = m_shown.at(index).id;
  History *history = m_history;
  finish(true);
  history->openRecord(id);
}

void HistorySheet::removeRow(int index) {
  if (index < 0 || index >= m_shown.size())
    return;
  const std::optional<HistoryRecord> record = m_history->take(m_shown.at(index).id);
  if (!record) {
    showToast(window(), tr("Could not remove it from the history"), {}, {}, State::Error);
    return;
  }
  showToast(window(), tr("Removed from history"), tr("Undo"),
            [history = m_history, record = *record] { history->restore(record); });
}

void HistorySheet::askToClear() {
  const qsizetype all = m_history->records().size();
  auto *ask = new Sheet(tr("Clear the whole history?"));
  ask->setWidthPx(440);
  ask->body()->addWidget(new Paragraph(
      all == 1 ? tr("1 translation is removed for good. Your settings and downloaded languages stay.")
               : tr("%1 translations are removed for good. Your settings and downloaded languages "
                    "stay.")
                     .arg(QLocale().toString(all))));
  const FootButtons foot = ask->setFoot(tr("Clear history"), Kind::Destructive);
  connect(foot.primary, &QPushButton::clicked, ask, [this, ask] {
    m_history->clear();
    ask->finish(true);
  });
  ask->openOver(this);
}

QString HistorySheet::whenText(const QDateTime &when) {
  const QLocale locale;
  const QDate day = when.date();
  const QDate today = QDate::currentDate();
  const QString time = locale.toString(when.time(), QLocale::ShortFormat);
  if (day == today)
    return time;
  if (day == today.addDays(-1))
    return tr("Yesterday, %1").arg(time);
  return day.year() == today.year() ? locale.toString(day, QStringLiteral("d MMMM"))
                                    : locale.toString(day, QStringLiteral("d MMMM yyyy"));
}

bool HistorySheet::eventFilter(QObject *watched, QEvent *event) {
  if (event->type() == QEvent::KeyPress && (watched == m_search || watched == this) &&
      !m_shown.isEmpty()) {
    switch (static_cast<QKeyEvent *>(event)->key()) {
    case Qt::Key_Down:
      select(m_current + 1);
      return true;
    case Qt::Key_Up:
      select(m_current - 1);
      return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
      openRow(m_current);
      return true;
    case Qt::Key_Delete:
      if (watched == m_search && !m_search->text().isEmpty())
        break; // it edits the search
      removeRow(m_current);
      return true;
    default:
      break;
    }
  }
  return ListSheet::eventFilter(watched, event);
}
