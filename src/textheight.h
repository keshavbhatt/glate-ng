#ifndef TEXTHEIGHT_H
#define TEXTHEIGHT_H

class QPlainTextEdit;

namespace glate {

// Fits a text area to its text, up to six lines of whatever script it is in, and gives it a handle
// at the lower edge to drag it taller or lower. A double click there fits it to the text again.
void makeHeightAdjustable(QPlainTextEdit *area);

} // namespace glate

#endif // TEXTHEIGHT_H
