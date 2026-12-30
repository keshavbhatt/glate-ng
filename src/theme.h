#pragma once

class QApplication;

namespace glate {

// Glate's look (ADR-015): ktechpit-style in its calm desktop mood with Glate's blue, the stored
// theme ("system" follows the desktop) and the stored size of text and controls. Call once, before
// any window. The Appearance page of Settings stores the user's choices through it.
void applyTheme(QApplication &app);

} // namespace glate
