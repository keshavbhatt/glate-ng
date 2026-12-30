#pragma once

#include <GlobalShortcut.h>

#include <tk/ui/ui.h>

// "What Glate can do" (DOCS/mocks/tour.html): five things, most with a button that goes there.
class TourSheet : public tk::ui::Sheet {
  Q_OBJECT

public:
  // `typed`: there is a text already, so no example is offered. `offline`: this build and this
  // computer can translate without internet.
  TourSheet(const glate::shortcut::GlobalShortcut *shortcut, bool typed, bool offline,
            QWidget *parent = nullptr);

signals:
  void exampleRequested();
  void keysRequested();
  void languagesRequested();
  void voicesRequested();

private:
  QPushButton *addStep(QVBoxLayout *rows, const QString &icon, const QString &title,
                       const QString &note, const QString &action = {});
  void showKeys(); // follows the shortcut while Settings is open over the tour

  const glate::shortcut::GlobalShortcut *m_shortcut;
  tk::ui::ListRow *m_last = nullptr; // the row addStep() made
  tk::ui::ListRow *m_keys = nullptr;
  QPushButton *m_choose = nullptr;
};
