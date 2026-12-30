#ifndef HISTORY_H
#define HISTORY_H

#include <QDateTime>
#include <QJsonDocument>
#include <QObject>
#include <QStringList>

struct HistoryRecord {
  QString id;
  QString from;
  QString to;
  QString src1;
  QString src2;
  QDateTime when;
  bool offline = false;
};

// The translations kept on this computer, one file each. HistorySheet shows them.
class History : public QObject {
  Q_OBJECT

public:
  explicit History(QObject *parent = nullptr);

  // Newest first.
  [[nodiscard]] const QList<HistoryRecord> &records() const { return m_records; }

signals:
  void historyItemMeta(QStringList historyItemMeta);
  void setTranslationId(QString transId);
  void changed();

public slots:
  void loadHistory();
  void insertItem(const QStringList &meta, bool fromHistory, const QString &translationId);
  void loadHistoryItem(const QString &itemPath);
  // Shows a kept translation in the main window.
  void openRecord(const QString &id);
  bool remove(const QString &id);
  // Puts back a record that remove() took away.
  void restore(const HistoryRecord &record);
  bool clear();

private:
  static void save(const HistoryRecord &record);
  static QString pathOf(const QString &id);
  static QJsonDocument loadJson(const QString &fileName);

  QList<HistoryRecord> m_records;
};

#endif // HISTORY_H
