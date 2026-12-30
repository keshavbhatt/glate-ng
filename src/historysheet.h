#pragma once

#include "history.h"
#include "listsheet.h"

class QLabel;
class QLineEdit;
class QPushButton;

// History (DOCS/mocks/history.html): search, order, and one row for each kept translation.
class HistorySheet : public ListSheet {
  Q_OBJECT

public:
  explicit HistorySheet(History *history, QWidget *parent = nullptr);

  [[nodiscard]] QLineEdit *searchField() const { return m_search; }
  [[nodiscard]] int shownRows() const { return int(m_shown.size()); }

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  void refresh();
  QWidget *makeRow(int index);
  void select(int index);
  void openRow(int index);
  void removeRow(int index);
  void askToClear();
  static QString whenText(const QDateTime &when);

  History *m_history;
  QLineEdit *m_search;
  QWidget *m_head;
  QLabel *m_count;
  tk::ui::SegmentBox *m_order;
  tk::ui::LongList *m_rows;
  tk::ui::EmptyState *m_none = nullptr;
  QPushButton *m_clear;
  QList<HistoryRecord> m_shown;
  int m_current = 0;
};
