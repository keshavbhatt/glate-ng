#include "history.h"

#include "Logging.h"
#include "utils.h"

#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>

History::History(QObject *parent) : QObject(parent) {
  loadHistory();
  dropStrayLines(); // earlier versions left them behind
}

QString History::pathOf(const QString &id) {
  return QDir(utils::returnPath("history")).filePath(id + ".json");
}

QString History::linesPathOf(const QString &id) {
  return QDir(utils::returnPath("cache")).filePath(id + ".glate");
}

void History::dropStrayLines() const {
  QDir cache(utils::returnPath("cache"));
  const QStringList files = cache.entryList(QStringList() << "*.glate", QDir::Files);
  for (const QString &file : files) {
    if (!QFile::exists(pathOf(QFileInfo(file).completeBaseName())))
      cache.remove(file);
  }
}

void History::insertItem(const QStringList &meta, bool fromHistory, const QString &translationId) {
  if (fromHistory || meta.count() < 5 || translationId.isEmpty())
    return;
  HistoryRecord record;
  record.id = translationId;
  record.from = meta.at(0);
  record.to = meta.at(1);
  record.src1 = meta.at(2);
  record.src2 = meta.at(3);
  record.when = QDateTime::currentDateTime();
  record.offline = meta.value(5) == QLatin1String("offline");
  restore(record);
}

void History::restore(const HistoryRecord &record) {
  save(record);
  if (!record.lines.isEmpty()) {
    QSaveFile file(linesPathOf(record.id));
    if (!file.open(QIODevice::WriteOnly) || file.write(record.lines) < 0 || !file.commit())
      qCWarning(glate::shell::lcApp) << "cannot keep the lines of a translation:" << file.error();
  }
  m_records.removeIf([&record](const HistoryRecord &other) { return other.id == record.id; });
  const auto at = std::find_if(m_records.cbegin(), m_records.cend(), [&record](const auto &other) {
    return other.when <= record.when;
  });
  m_records.insert(at, record);
  emit changed();
}

void History::save(const HistoryRecord &record) {
  QJsonObject object{{"date", record.when.toString()},
                     {"time", record.when.toUTC().toString(Qt::ISODate)},
                     {"from", record.from},
                     {"to", record.to},
                     {"src1", record.src1},
                     {"src2", record.src2}};
  if (record.offline)
    object.insert("offline", true);
  QSaveFile file(pathOf(record.id));
  if (!file.open(QIODevice::WriteOnly) ||
      file.write(QJsonDocument(object).toJson(QJsonDocument::Compact)) < 0 || !file.commit())
    qCWarning(glate::shell::lcApp) << "cannot keep a translation:" << file.error();
}

void History::openRecord(const QString &id) {
  emit setTranslationId(id);
  loadHistoryItem(pathOf(id));
}

void History::loadHistoryItem(const QString &itemPath) {
  const QJsonObject object = loadJson(itemPath).object();
  if (object.isEmpty())
    return;
  QStringList meta{object.value("from").toString(), object.value("to").toString(),
                   object.value("src1").toString(), object.value("src2").toString()};
  if (object.value("offline").toBool())
    meta << QStringLiteral("offline");
  emit historyItemMeta(meta);
}

QJsonDocument History::loadJson(const QString &fileName) {
  QFile file(fileName);
  if (!file.open(QIODevice::ReadOnly))
    return {};
  return QJsonDocument::fromJson(file.readAll());
}

void History::loadHistory() {
  m_records.clear();
  const QFileInfoList files = QDir(utils::returnPath("history"))
                                  .entryInfoList(QStringList() << "*.json", QDir::Files);
  for (const QFileInfo &info : files) {
    const QJsonDocument document = loadJson(info.filePath());
    if (!document.isObject())
      continue;
    const QJsonObject object = document.object();
    HistoryRecord record;
    record.id = info.completeBaseName();
    record.from = object.value("from").toString();
    record.to = object.value("to").toString();
    record.src1 = object.value("src1").toString();
    record.src2 = object.value("src2").toString();
    record.offline = object.value("offline").toBool();
    // "time" since 4.7; before it the file's own time, which orders them as it always did.
    record.when =
        QDateTime::fromString(object.value("time").toString(), Qt::ISODate).toLocalTime();
    if (!record.when.isValid())
      record.when = info.lastModified();
    m_records.append(record);
  }
  std::stable_sort(m_records.begin(), m_records.end(),
                   [](const HistoryRecord &a, const HistoryRecord &b) { return a.when > b.when; });
  emit changed();
}

bool History::remove(const QString &id) {
  if (!QFile::remove(pathOf(id)))
    return false;
  QFile::remove(linesPathOf(id));
  m_records.removeIf([&id](const HistoryRecord &record) { return record.id == id; });
  emit changed();
  return true;
}

std::optional<HistoryRecord> History::take(const QString &id) {
  const auto at = std::find_if(m_records.cbegin(), m_records.cend(),
                               [&id](const HistoryRecord &record) { return record.id == id; });
  if (at == m_records.cend())
    return std::nullopt;
  HistoryRecord record = *at;
  QFile lines(linesPathOf(id));
  if (lines.open(QIODevice::ReadOnly))
    record.lines = lines.readAll();
  lines.close();
  if (!remove(id))
    return std::nullopt;
  return record;
}

bool History::clear() {
  // Only the translations, whatever else may lie in the folder.
  bool all = true;
  for (const HistoryRecord &record : std::as_const(m_records))
    all = QFile::remove(pathOf(record.id)) && all;
  dropStrayLines();
  loadHistory();
  return all;
}
