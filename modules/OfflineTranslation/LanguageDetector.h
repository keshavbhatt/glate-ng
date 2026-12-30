#pragma once

#include <QString>
#include <QStringList>

namespace glate::offline {

// The language of a text, found on this computer (CLD2, ADR-014). Codes are glate's.
struct Detection
{
    QString language;       // empty when the detector is not sure
    QStringList candidates; // most likely first, for asking when it is not sure

    [[nodiscard]] bool isSure() const { return !language.isEmpty(); }
};

[[nodiscard]] Detection detectLanguage(const QString& text);

} // namespace glate::offline
