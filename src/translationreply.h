#ifndef TRANSLATIONREPLY_H
#define TRANSLATIONREPLY_H

#include <QList>
#include <QString>
#include <QStringList>

// The translation service's answer: a list of sentences, each with its translation
// first and its source second. A sentence keeps the space or line breaks after it.
namespace translationreply {

// The sentences of `reply`, or nothing when it is not such an answer.
QList<QStringList> sentences(const QString &reply);

// The whole translation, with the line breaks of the source text.
QString text(const QList<QStringList> &sentences);

// The language the service found the text to be in, by glate's code. Empty when it names none.
QString detected(const QString &reply);

// Offline results, one pair for each line of the source, in the same format.
QString fromLines(const QList<QStringList> &lines);

} // namespace translationreply

#endif // TRANSLATIONREPLY_H
