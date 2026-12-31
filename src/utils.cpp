#include "utils.h"

#include <QDateTime>
#include <QDir>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStandardPaths>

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

QString utils::returnPath(const QString &pathname) {
  const QString basePath =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  const QString fullPath = QDir(basePath).filePath(pathname);
  if (!QDir(fullPath).exists())
    QDir().mkpath(fullPath);
  return fullPath;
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
