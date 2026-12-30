#ifndef LINEBYLINE_H
#define LINEBYLINE_H

#include <tk/ui/overlays.h>

#include <QList>
#include <QStringList>

class LineRow;

// Line by line (DOCS/mocks/linebyline.html): each line of the text beside its translation. The
// chosen line and the one under the pointer show Copy and Read.
class LineByLine : public tk::ui::Sheet {
  Q_OBJECT

public:
  // `data`: a translation and its source for each line, as translationreply::sentences() gives.
  LineByLine(const QList<QStringList> &data, const QString &from, const QString &to,
             QWidget *parent = nullptr);

  // The line asked for is being read, or not any more.
  void setReading(bool reading);
  [[nodiscard]] int lineCount() const { return int(m_rows.size()); }

signals:
  void readRequested(const QString &translation);
  void stopRequested();

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  void select(int index);
  void copyLine(int index);
  void readLine(int index);
  void copyAll();

  QList<LineRow *> m_rows;
  int m_current = 0;
  int m_asked = -1;   // the line last asked for
  int m_reading = -1; // the one being read
};

#endif // LINEBYLINE_H
