#ifndef HISTORY_H
#define HISTORY_H

#include <QDateTime>
#include <QJsonDocument>
#include <QObject>
#include <optional>
#include <QStringList>

struct HistoryRecord {
  QString id;
  QString from;
  QString to;
  QString src1;
  QString src2;
  QDateTime when;
  bool offline = false;
  QByteArray lines; // for Line by line; only in a record that take() gave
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
  // Removes a record and gives all that restore() needs to put it back.
  std::optional<HistoryRecord> take(const QString &id);
  // Puts back a record that take() took away.
  void restore(const HistoryRecord &record);
  bool clear();

private:
  static void save(const HistoryRecord &record);
  static QString pathOf(const QString &id);
  static QString linesPathOf(const QString &id);
  // Lines whose translation is no longer kept.
  void dropStrayLines() const;
  static QJsonDocument loadJson(const QString &fileName);

  QList<HistoryRecord> m_records;
};

#endif // HISTORY_H
