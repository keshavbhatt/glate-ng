#include "linebyline.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

using namespace tk::ui;

// One line in both languages. Its buttons keep their place while hidden, so nothing moves.
class LineRow : public QWidget {
public:
  LineRow(const QString &source, const QString &translation, QWidget *parent)
      : QWidget(parent), m_source(source), m_translation(translation) {
    setAttribute(Qt::WA_Hover);
    auto *grid = new QGridLayout(this);
    grid->setContentsMargins(pad::row(), gap::related(), pad::row(), gap::related());
    grid->setHorizontalSpacing(gap::groups());
    const auto text = [this](const QString &words) {
      QLabel *part = label(QString(), Role::Body, Tone::Text, this);
      part->setTextFormat(Qt::PlainText); // it may look like HTML
      part->setWordWrap(true);
      part->setText(words);
      return part;
    };
    grid->addWidget(text(source), 0, 0, Qt::AlignTop);
    grid->addWidget(text(translation), 0, 1, Qt::AlignTop);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    m_actions = new QWidget(this);
    auto *actions = new QHBoxLayout(m_actions);
    actions->setContentsMargins(0, 0, 0, 0);
    actions->setSpacing(gap::small());
    copy = iconButton(QStringLiteral("copy"), LineByLine::tr("Copy this line"), {}, Kind::Flat,
                      Size::Small, m_actions);
    copy->setToolTip(tipWithKey(LineByLine::tr("Copy this line"), QKeySequence::Copy));
    read = iconButton(QStringLiteral("volume-2"), QStringLiteral("-"), {}, Kind::Flat, Size::Small,
                      m_actions);
    actions->addWidget(copy);
    actions->addWidget(read);
    QSizePolicy policy = m_actions->sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    m_actions->setSizePolicy(policy);
    grid->addWidget(m_actions, 0, 2, Qt::AlignTop);
    setReading(false);
    refresh();
  }

  [[nodiscard]] const QString &source() const { return m_source; }
  [[nodiscard]] const QString &translation() const { return m_translation; }
  void setSelected(bool selected) {
    m_selected = selected;
    refresh();
  }
  void setReading(bool reading) {
    m_reading = reading;
    const QString tip = reading ? LineByLine::tr("Stop reading")
                                : LineByLine::tr("Read the translation of this line");
    setButtonIcon(read, reading ? QStringLiteral("square") : QStringLiteral("volume-2"));
    read->setToolTip(tipWithKey(tip, QKeySequence(Qt::Key_Space)));
    read->setAccessibleName(tip);
    refresh();
  }

  QToolButton *copy;
  QToolButton *read;

protected:
  void enterEvent(QEnterEvent *) override { refresh(); }
  void leaveEvent(QEvent *) override { refresh(); }
  void paintEvent(QPaintEvent *) override {
    if (!m_selected && !underMouse())
      return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_selected ? tokens().accentSoft : tokens().hover);
    painter.drawRoundedRect(rect(), radius::control, radius::control);
  }

private:
  void refresh() {
    m_actions->setVisible(m_selected || m_reading || underMouse());
    update();
  }
  QString m_source;
  QString m_translation;
  QWidget *m_actions;
  bool m_selected = false;
  bool m_reading = false;
};

LineByLine::LineByLine(const QList<QStringList> &data, const QString &from, const QString &to,
                       QWidget *parent)
    : Sheet(tr("Line by line"), parent, SheetWidth::Large) {
  setObjectName(QStringLiteral("lineByLineSheet"));
  setWidthPx(780);
  auto *lines = new QWidget(this);
  auto *column = new QVBoxLayout(lines);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(gap::tight());

  auto *head = new QHBoxLayout;
  head->setContentsMargins(pad::row(), 0, pad::row(), 0);
  head->setSpacing(gap::groups());
  head->addWidget(sectionLabel(from, lines), 1);
  head->addWidget(sectionLabel(to, lines), 1);
  auto *room = new QWidget(lines); // as wide as the buttons of a row
  head->addWidget(room);
  column->addLayout(head);

  for (const QStringList &fragment : data) {
    // Blank lines in the text come back as fragments of only line breaks, and fragments keep
    // their trailing break: show neither.
    const QString translation = fragment.value(0).trimmed();
    const QString source = fragment.value(1).trimmed();
    if (translation.isEmpty() && source.isEmpty())
      continue;
    const int index = int(m_rows.size());
    auto *row = new LineRow(source, translation, lines);
    row->installEventFilter(this);
    connect(row->copy, &QToolButton::clicked, this, [this, index] { copyLine(index); });
    connect(row->read, &QToolButton::clicked, this, [this, index] { readLine(index); });
    m_rows.append(row);
    column->addWidget(row);
  }
  if (!m_rows.isEmpty())
    room->setFixedWidth(m_rows.first()->copy->parentWidget()->sizeHint().width());
  body()->addWidget(lines);

  setCloseFoot();
  QPushButton *all = button(tr("Copy both languages"), Kind::Default, Size::Default,
                            QStringLiteral("copy"));
  all->setToolTip(tr("Copy every line with its translation"));
  connect(all, &QPushButton::clicked, this, &LineByLine::copyAll);
  addFootLead(all);
  installEventFilter(this);
  select(0);
}

void LineByLine::select(int index) {
  if (index < 0 || index >= m_rows.size())
    return;
  m_rows.at(m_current)->setSelected(false);
  m_current = index;
  m_rows.at(index)->setSelected(true);
  reveal(m_rows.at(index));
}

void LineByLine::copyLine(int index) {
  if (index < 0 || index >= m_rows.size())
    return;
  QApplication::clipboard()->setText(m_rows.at(index)->translation());
  showToast(window(), tr("Line copied"));
}

void LineByLine::copyAll() {
  QStringList lines;
  for (const LineRow *row : std::as_const(m_rows))
    lines << row->source() + QLatin1Char('\n') + row->translation();
  QApplication::clipboard()->setText(lines.join(QStringLiteral("\n\n")));
  showToast(window(), tr("Both languages copied"));
}

void LineByLine::readLine(int index) {
  if (index < 0 || index >= m_rows.size())
    return;
  select(index);
  if (m_reading == index) {
    emit stopRequested();
    return;
  }
  m_asked = index;
  emit readRequested(m_rows.at(index)->translation());
}

void LineByLine::setReading(bool reading) {
  const int index = reading ? m_asked : -1;
  if (index == m_reading)
    return;
  if (m_reading >= 0)
    m_rows.at(m_reading)->setReading(false);
  m_reading = index;
  if (index >= 0)
    m_rows.at(index)->setReading(true);
}

bool LineByLine::eventFilter(QObject *watched, QEvent *event) {
  if (event->type() == QEvent::MouseButtonPress) {
    const int index = int(m_rows.indexOf(watched));
    if (index >= 0)
      select(index);
  } else if (event->type() == QEvent::KeyPress && watched == this) {
    auto *key = static_cast<QKeyEvent *>(event);
    if (key->matches(QKeySequence::Copy)) {
      copyLine(m_current);
      return true;
    }
    switch (key->key()) {
    case Qt::Key_Down:
      select(m_current + 1);
      return true;
    case Qt::Key_Up:
      select(m_current - 1);
      return true;
    case Qt::Key_Space:
      readLine(m_current);
      return true;
    default:
      break;
    }
  }
  return Sheet::eventFilter(watched, event);
}
