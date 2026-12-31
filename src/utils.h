#ifndef UTILS_H
#define UTILS_H

#include <QStringList>

class utils {
public:
  // `text` in parts of at most `longest` characters, cut after sentences or between words.
  static QStringList splitText(const QString &text, int longest);
  static QString generateRandomId(int length);
  // The folder `pathname` in the app's data, made if it is missing.
  static QString returnPath(const QString &pathname);
};

#endif // UTILS_H
