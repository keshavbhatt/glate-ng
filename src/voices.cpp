#include "voices.h"

#include "utils.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>

#include <algorithm>

namespace glate::voices {

namespace {

constexpr auto kEveryKey = "voices/every";
constexpr auto kGroup = "voices/language";

QString tr(const char *text) { return QCoreApplication::translate("glate::voices", text); }

struct Accent {
  const char *language;
  const char *code;
  const char *name;
};
// The accents the speech service has a voice of its own for (checked 2026-12-30).
constexpr Accent kAccents[] = {
    {"en", "en-US", QT_TRANSLATE_NOOP("glate::voices", "American")},
    {"en", "en-GB", QT_TRANSLATE_NOOP("glate::voices", "British")},
    {"en", "en-AU", QT_TRANSLATE_NOOP("glate::voices", "Australian")},
    {"es", "es-ES", QT_TRANSLATE_NOOP("glate::voices", "European")},
    {"es", "es-US", QT_TRANSLATE_NOOP("glate::voices", "Latin American")},
    {"fr", "fr-FR", QT_TRANSLATE_NOOP("glate::voices", "European")},
    {"fr", "fr-CA", QT_TRANSLATE_NOOP("glate::voices", "Canadian")},
    {"pt", "pt-BR", QT_TRANSLATE_NOOP("glate::voices", "Brazilian")},
    {"pt", "pt-PT", QT_TRANSLATE_NOOP("glate::voices", "European")},
};

QString keyOf(const QString &language) {
  return QLatin1String(kGroup) + QLatin1Char('/') + language;
}

} // namespace

const QStringList &languages() {
  static const QStringList codes = [] {
    QStringList read;
    QFile file(QStringLiteral(":/resources/tts.glate"));
    if (file.open(QIODevice::ReadOnly)) {
      while (!file.atEnd()) {
        const QString code = QString::fromUtf8(file.readLine()).trimmed();
        if (!code.isEmpty() && !read.contains(code))
          read.append(code);
      }
    }
    return read;
  }();
  return codes;
}

bool canRead(const QString &language) {
  return languages().contains(language, Qt::CaseInsensitive);
}

QList<Voice> offered(const QString &language) {
  const QString female = QStringLiteral("female");
  const QString male = QStringLiteral("male");
  QList<Voice> voices{{female, tr("Female"), female, {}}, {male, tr("Male"), male, {}}};
  for (const Accent &accent : kAccents) {
    if (language != QLatin1String(accent.language))
      continue;
    const QString code = QLatin1String(accent.code);
    voices.append({code + QLatin1Char('/') + female, tr("%1, female").arg(tr(accent.name)), female,
                   code});
    voices.append({code + QLatin1Char('/') + male, tr("%1, male").arg(tr(accent.name)), male, code});
  }
  return voices;
}

QString everyLanguage() {
  return QSettings().value(kEveryKey).toString() == QLatin1String("male") ? QStringLiteral("male")
                                                                          : QStringLiteral("female");
}

void setEveryLanguage(const QString &id) { QSettings().setValue(kEveryKey, id); }

Voice voiceFor(const QString &language) {
  const QString own = QSettings().value(keyOf(language)).toString();
  const QString every = everyLanguage();
  const QList<Voice> voices = offered(language);
  for (const QString &id : {own, every})
    for (const Voice &voice : voices)
      if (voice.id == id)
        return voice;
  return voices.first();
}

QStringList chosen() {
  QSettings settings;
  settings.beginGroup(QLatin1String(kGroup));
  QStringList codes = settings.childKeys();
  codes.removeIf([](const QString &code) { return !canRead(code); });
  return codes;
}

void setVoice(const QString &language, const QString &id) {
  QSettings().setValue(keyOf(language), id);
}

void clearVoice(const QString &language) { QSettings().remove(keyOf(language)); }

void migrate() {
  constexpr auto kOldKey = "voiceGender";
  QSettings settings;
  if (!settings.contains(kOldKey))
    return;
  // Female, Male, then two for each language in the order of the list.
  const int place = settings.value(kOldKey).toInt();
  const QString gender = place % 2 == 1 ? QStringLiteral("male") : QStringLiteral("female");
  if (place < 2)
    setEveryLanguage(gender);
  else if (const QString language = languages().value(place / 2 - 1); !language.isEmpty())
    setVoice(language, gender);
  settings.remove(kOldKey);
}

} // namespace glate::voices
