#ifndef SETTINGS_H
#define SETTINGS_H

#include <GlobalShortcut.h>

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSettings>
#include <QVariant>

class QComboBox;
class QLabel;

namespace tk::ui {
class NoteBox;
class SettingsPage;
class SettingsSheet;
class Sheet;
class Switch;
} // namespace tk::ui

// The user's choices and the sheet that shows them (DOCS/mocks/settings.html): Translation,
// Quick Translate, Appearance and General. It lives as long as the window; the sheet is made
// anew each time it opens.
class Settings : public QObject {
  Q_OBJECT

public:
  enum Page { Translation, QuickTranslate, Appearance, General };

  explicit Settings(glate::shortcut::GlobalShortcut *shortcut, QObject *parent = nullptr);
  ~Settings() override;

  // Settings key for offline mode; read by MainWindow.
  static constexpr const char *kKeyOfflineMode = "offlineMode";

  // Over `over` when given, which comes back afterwards.
  void open(QWidget *window, Page page = Translation, tk::ui::Sheet *over = nullptr);
  [[nodiscard]] tk::ui::SettingsSheet *sheet() const;

  // Glate codes and names, for the voices.
  void setLanguageNames(const QHash<QString, QString> &names) { m_names = names; }
  // "French and German, 65 MB", under "Offline languages".
  void setOfflineSummary(const QString &summary);
  // Without offlineModeChanged(): for whoever changes it from outside.
  void setOfflineModeChecked(bool checked);
  [[nodiscard]] bool closeToTrayEnabled() const;
  void setTrayAvailable(bool available) { m_trayAvailable = available; }

signals:
  // Offline translation (Pro): the switch changed, or "Manage..." was pressed.
  void offlineModeChanged(bool enabled);
  void offlineLanguagesRequested();
  // "Restart now", after a choice that only a new start applies.
  void restartRequested();

private:
  void buildTranslation(tk::ui::SettingsPage *page);
  void fillVoices();
  void buildQuickTranslate(tk::ui::SettingsPage *page);
  // The row of the keys follows the global shortcut's state (settings.html, Quick Translate).
  void fillKeys();
  void recordKeys();
  void buildAppearance(tk::ui::SettingsPage *page);
  void buildGeneral(tk::ui::SettingsPage *page);
  void showRestartNotes();
  void setKeys(const QKeySequence &keys);
  [[nodiscard]] bool ownTitleBar() const;
  [[nodiscard]] QString uiLanguage() const;

  QSettings m_settings;
  glate::shortcut::GlobalShortcut *m_shortcut;
  QHash<QString, QString> m_names;
  QString m_offlineSummaryText;
  bool m_trayAvailable = true;
  // What this run started with, to tell whether a new start is needed.
  bool m_startedTitleBar;
  QString m_startedLanguage;

  // Parts of the open sheet.
  QPointer<tk::ui::SettingsSheet> m_sheet;
  QPointer<tk::ui::Switch> m_offline;
  QPointer<QLabel> m_offlineSummary;
  QPointer<QWidget> m_voices;
  QPointer<QWidget> m_keys;
  QPointer<tk::ui::NoteBox> m_titleBarNote;
  QPointer<tk::ui::NoteBox> m_languageNote;
};

#endif // SETTINGS_H
