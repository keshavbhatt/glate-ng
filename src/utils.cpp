#include "utils.h"
#include <QDateTime>
#include <QFile>
#include <QHash>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>

utils::utils(QObject *parent) : QObject(parent) {}

utils::~utils() {}

// calculate dir size
quint64 utils::dir_size(const QString &directory) {
  quint64 sizex = 0;
  QFileInfo str_info(directory);
  if (str_info.isDir()) {
    QDir dir(directory);
    QFileInfoList list =
        dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::Hidden |
                          QDir::NoSymLinks | QDir::NoDotAndDotDot);
    for (int i = 0; i < list.size(); ++i) {
      QFileInfo fileInfo = list.at(i);
      if (fileInfo.isDir()) {
        sizex += dir_size(fileInfo.absoluteFilePath());
      } else {
        sizex += fileInfo.size();
      }
    }
  }
  return sizex;
}

// get the size of cache folder in human readble format
QString utils::refreshCacheSize(const QString cache_dir) {
  qint64 cache_size = dir_size(cache_dir);
  QString cache_unit;
  if (cache_size > 1024 * 1024 * 1024) {
    cache_size = cache_size / (1024 * 1024 * 1024);
    cache_unit = " GB";
  }
  if (cache_size > 1024 * 1024) {
    cache_size = cache_size / (1024 * 1024);
    cache_unit = " MB";
  } else if (cache_size > 1024) {
    cache_size = cache_size / (1024);
    cache_unit = " kB";
  } else {
    cache_unit = " B";
  }
  return QString::number(cache_size) + cache_unit;
}

bool utils::delete_cache(const QString cache_dir) {
  bool deleted = QDir(cache_dir).removeRecursively();
  QDir(cache_dir).mkpath(cache_dir);
  return deleted;
}

// returns string with first letter capitalized
QString utils::toCamelCase(const QString &s) {
  QStringList parts = s.split(' ', Qt::SkipEmptyParts);
  for (int i = 0; i < parts.size(); ++i)
    parts[i].replace(0, 1, parts[i][0].toUpper());
  return parts.join(" ");
}

QString utils::generateRandomId(int length) {

  QDateTime cd = QDateTime::currentDateTime();
  const QString possibleCharacters(
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789" +
      QString::number(cd.currentMSecsSinceEpoch())
          .remove(QRegularExpression("[^a-zA-Z\\d\\s]")));
  const int randomStringLength = length;
  QString randomString;
  for (int i = 0; i < randomStringLength; ++i) {
    int index = QRandomGenerator::global()->bounded(possibleCharacters.length());
    QChar nextChar = possibleCharacters.at(index);
    randomString.append(nextChar);
  }
  return randomString.trimmed().simplified().remove(" ");
}

QString utils::convertSectoDay(qint64 secs) {
  int day = secs / (24 * 3600);

  secs = secs % (24 * 3600);
  int hour = secs / 3600;

  secs %= 3600;
  int minutes = secs / 60;

  secs %= 60;
  int seconds = secs;

  QString days = QString::number(day) + " " + "days " + QString::number(hour) +
                 " " + "hours " + QString::number(minutes) + " " + "minutes " +
                 QString::number(seconds) + " " + "seconds ";
  return days;
}

// static on demand path maker
QString utils::returnPath(QString pathname) {
  const QString basePath =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  const QString fullPath = QDir(basePath).filePath(pathname);
  if (!QDir(fullPath).exists())
    QDir().mkpath(fullPath);
  return fullPath;
}

QString utils::htmlToPlainText(QString str) {
  QString out;
  QTextDocument text;
  text.setHtml(str);
  out = text.toPlainText();
  text.deleteLater();
  return out.replace("\\\"", "'")
      .replace("&amp;", "&")
      .replace("&gt;", ">")
      .replace("&lt;", "<")
      .replace("&#39;", "'");
}

QStringList utils::splitText(const QString &text, int longest) {
  static const QString kSentenceEnds = QStringLiteral(".!?\n\u3002\uFF01\uFF1F\u0964");
  QStringList parts;
  QString rest = text.trimmed();
  while (longest > 1 && rest.size() > longest) {
    // The last sentence that fits, else the last word, else what fits.
    qsizetype cut = -1;
    for (qsizetype at = longest - 1; at >= longest / 2 && cut < 0; --at)
      if (kSentenceEnds.contains(rest.at(at)))
        cut = at + 1;
    for (qsizetype at = longest - 1; at > 0 && cut < 0; --at)
      if (rest.at(at).isSpace())
        cut = at;
    if (cut < 0)
      cut = rest.at(longest - 1).isHighSurrogate() ? longest - 1 : longest;
    parts.append(rest.left(cut).trimmed());
    rest = rest.mid(cut).trimmed();
  }
  if (!rest.isEmpty())
    parts.append(rest);
  return parts;
}
