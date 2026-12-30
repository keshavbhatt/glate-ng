#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// The voices that read aloud: one for every language, and another for each language that has
// its own (issue #342). Stored in the settings.
namespace glate::voices {

struct Voice {
  QString id;     // what is stored: "female", or "pt-BR/female" for an accent
  QString name;   // "Female", "Brazilian, female"
  QString gender; // for the speech service: "female" or "male"
  QString accent; // "pt-BR", or empty for the language as it is
};

// Glate codes of the languages the speech service can read, from the bundled list.
[[nodiscard]] const QStringList &languages();
[[nodiscard]] bool canRead(const QString &language);

// What can be chosen for one language; an empty code gives the choice for every language.
[[nodiscard]] QList<Voice> offered(const QString &language = {});

// The voice that reads `language`: its own, or the one for every language.
[[nodiscard]] Voice voiceFor(const QString &language);

[[nodiscard]] QString everyLanguage();
void setEveryLanguage(const QString &id);
// Languages with a voice of their own.
[[nodiscard]] QStringList chosen();
void setVoice(const QString &language, const QString &id);
void clearVoice(const QString &language);

// Before 4.7 there was one list, stored by place, and a choice such as "Polish Male" read every
// text as Polish. It becomes the voice of that language.
void migrate();

} // namespace glate::voices
