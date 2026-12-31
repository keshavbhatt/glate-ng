#pragma once

#include <qglobal.h>

namespace glate {

// Whether Quick Translate takes the copied text: Windows shows no app what is selected in
// another one.
#ifdef Q_OS_WIN
inline constexpr bool kTranslatesCopied = true;
#else
inline constexpr bool kTranslatesCopied = false;
#endif

} // namespace glate
