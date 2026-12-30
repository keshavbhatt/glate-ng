#ifndef UTILS_H
#define UTILS_H

#include <QDir>
#include <QFileInfo>
#include <QObject>
#include <QStandardPaths>
#include <QTextDocument>
#include <QVector>

class utils : public QObject {
  Q_OBJECT

public:
  utils(QObject *parent = 0);
  virtual ~utils();
public slots:
  // `text` in parts of at most `longest` characters, cut after sentences or between words.
  static QStringList splitText(const QString &text, int longest);
  static QString refreshCacheSize(const QString cache_dir);
  static bool delete_cache(const QString cache_dir);
  static QString toCamelCase(const QString &s);
  static QString generateRandomId(int length);
  static QString convertSectoDay(qint64 secs);
  static QString returnPath(QString pathname);

  static QString htmlToPlainText(QString str);

private slots:
  // use refreshCacheSize
  static quint64 dir_size(const QString &directory);
};

#endif // UTILS_H
