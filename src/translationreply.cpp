#include "translationreply.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>

namespace translationreply {

QList<QStringList> sentences(const QString &reply) {
  QList<QStringList> result;
  const QJsonArray list =
      QJsonDocument::fromJson(reply.toUtf8()).array().at(0).toArray();
  for (const QJsonValue &item : list) {
    const QJsonArray sentence = item.toArray();
    if (sentence.size() >= 2)
      result.append({sentence.at(0).toString(), sentence.at(1).toString()});
  }
  return result;
}

QString text(const QList<QStringList> &sentences) {
  QString joined;
  for (const QStringList &sentence : sentences)
    joined += sentence.value(0);
  return joined;
}

QString detected(const QString &reply) {
  const QString code =
      QJsonDocument::fromJson(reply.toUtf8()).array().at(2).toString();
  // Codes the service still answers with, beside the ones the list has.
  if (code == QLatin1String("jw"))
    return QStringLiteral("jv");
  if (code == QLatin1String("he"))
    return QStringLiteral("iw");
  return code;
}

QString fromLines(const QList<QStringList> &lines) {
  QJsonArray list;
  for (qsizetype i = 0; i < lines.size(); ++i) {
    const QString end = i + 1 < lines.size() ? QStringLiteral("\n") : QString();
    list.append(QJsonArray{lines.at(i).value(0) + end, lines.at(i).value(1) + end});
  }
  // Not QJsonArray{list}: MSVC takes that for a copy of the list, not a list with it inside.
  QJsonArray reply;
  reply.append(list);
  return QString::fromUtf8(QJsonDocument(reply).toJson(QJsonDocument::Compact));
}

} // namespace translationreply
