#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QAudioOutput>
#include <QDateTime>
#include <QMainWindow>
#include <QMediaPlayer>
#include <QTextEdit>
#include <QPointer>

#include <functional>

#include "history.h"
#include "linebyline.h"
#include "request.h"
#include "settings.h"
#include "sharewidget.h"
#include "systemtraymanager.h"
#include "ttsdownloader.h"
#include "AccountLicenseManager.h"
#include "accountdialog.h"
#include "licenseservice.h"

class MainView;
class GlateShell;
class OfflineModelsDialog;

namespace glate::offline {
class ModelManager;
class ModelStore;
class OfflineTranslator;
} // namespace glate::offline

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget *parent = nullptr);
  ~MainWindow();

  // Developer aid for headless verification and store screenshots, driven by
  // GLATE_DEBUG_* environment variables (see scripts/store-grabs.sh). Does
  // nothing when none is set.
  void debugRun();

  // Quick Translate: brings the window to the front and translates the
  // selected text (or the clipboard). From the global shortcut, or from
  // "glate --quick-translate" through the running instance.
  void quickTranslate(const QByteArray &activationToken);

private:
  enum class Reading { Idle, Preparing, Playing };

protected slots:
  void closeEvent(QCloseEvent *event) override;
  void showEvent(QShowEvent *event) override;
  bool eventFilter(QObject *o, QEvent *e) override;
private slots:

  void on_clear_clicked();
  void on_paste_clicked();
  void on_switch_lang_clicked();
  void on_lang1_currentIndexChanged(int index);
  void on_lang2_currentIndexChanged(int index);
  void on_play2_clicked();
  void on_play1_clicked();
  void on_src1_textChanged();
  void on_copy_clicked();
  void on_src2_textChanged();
  void on_share_clicked();
  void openSettings();
  void on_history_clicked();
  void on_lineByline_clicked();
  void on_menu_clicked();
  void openAccount();
  // Says once that the trial or a plan has ended, or that a plan ends soon.
  void sayEnding();
  void refreshAccountItem();
  void onCheckoutOpened();
  void lookForPurchase();
  void askForPro(LicenseService::Feature feature);
  void showSheet(tk::ui::Sheet *sheet);
  void bringToFront();
  void quit();
  void fitMinimum();

  // Account / licence
  void onLicenseStatusUpdated(const AccountLicenseManager::LicenseStatus &status);

  void readLangCode();
  void translate_clicked();
  void init_history();
  QString getTransLang() const;
  // What Auto Detect found counts as the language of the text; "auto" while nothing was found.
  QString getSourceLang() const;
  void init_settings();
  void translateSelection();
  void showFailure(const QString &heading, const QString &explanation, const QString &detail,
                   bool offerOffline);
  void showDetails(const QString &detail);
  void showSpeechError(const QString &detail);
  void setWorking(bool working);
  void updateSwap();
  void setDetected(const QString &code);
  QString languageName(const QString &code) const;
  void askForLanguage(const QStringList &candidates, bool tooShort = true);
  void sayAlreadyIn(const QString &code, const QStringList &candidates);
  void sayNotOffline(const QStringList &codes);
  // Replaces the text to translate; Ctrl+Z brings the one before back.
  void setSourceText(const QString &text);
  void loadLines();
  QString detectedBy(const QString &reply) const;
  void readSelectionOr(const QString &button, const QTextEdit *box, const QString &language);
  void askToDownload(const QStringList &codes, const QStringList &names);
  void buildMenus();
  void setOfflineMode(bool on);
  // App shell (modules/AppShell): help menu, offline indicator, first run.
  void initShell();
  void showTour();
  void tryExample();
  QStringList diagnosticsLines() const;
  void refreshMark();
  void updateOfflineCaption();
  void updateTranslateToolTip();
  void showRateLimitError(const QString &detail);
  bool fallBackOffline(const QString &detail);
  void updateWelcomeCard();
  QString getLangName(const QString &langCode) const;
  static void saveByTransId(const QString &translationId, const QString &reply);
  void processTranslation(const QString &reply);
  // Offline translation (modules/OfflineTranslation, Pro).
  void initOffline();
  bool offlineModeEnabled() const;
  void translateOffline(const QString &text);
  void showOfflineLanguages(const QStringList &downloadCodes = {});
  void updateOfflineSummary();
  void startTtsSession(const QString &playerName, const QString &text,
                       const QString &ttsLang, const QString &voiceGender);
  void playCurrentTtsChunk();
  void stopTtsSession(bool stopPlayer);
  void resetPlayIcons();
  void setPlayButtonState(const QString &buttonName, Reading state,
                          const QString &status = {}) const;
  QString activePlayButtonName() const;
  void toggleOrStartTts(const QString &buttonName, const QString &baseLang,
                        const QString &displayLang, const QString &text);

private:
  MainView *ui;

  QPointer<LineByLine> m_lineByLine; // while its sheet is open
  Request *m_request = nullptr;
  QMediaPlayer *m_player = nullptr;
  QClipboard *m_clipboard = nullptr;
  Settings *m_settingsWidget = nullptr;
  History *m_historyWidget = nullptr;
  glate::shortcut::GlobalShortcut *m_globalShortcut = nullptr;
  SystemTrayManager *m_trayManager = nullptr;

  bool m_forceQuit = false;
  QString m_translationId;
  QStringList m_langName, m_langCode;
  QSettings m_settings;
  QList<QStringList> m_currentTranslationData;

  TtsDownloader *m_ttsDownloader = nullptr;
  QStringList m_ttsLocalFiles;
  int m_ttsCurrentIndex = -1;
  bool m_ttsSessionActive = false;

  // Account / licence
  AccountLicenseManager *m_licenseManager  = nullptr;
  AccountLicenseManager::LicenseStatus m_licenseStatus;
  bool                   m_hasPremiumAccess = false;
  bool                   m_licenseKnown     = false;
  bool                   m_licenseChecking  = false;
  QDateTime              m_checkoutOpened; // invalid when no purchase is awaited
  QDateTime              m_lastGlance;     // the last check on coming back from the browser
  bool                   m_hadPlan          = false; // and until when, as the checkout opened
  qint64                 m_hadUntil         = 0;
  bool                   m_endingAsked      = false; // Ktechpit was asked before saying it
  QPointer<tk::ui::NoteBox> m_endingNote;           // on screen, for m_endingShown
  QString                m_endingShown;
  QAction               *m_accountItem      = nullptr;

  // Offline translation
  glate::offline::ModelStore        *m_modelStore    = nullptr;
  glate::offline::ModelManager      *m_modelManager  = nullptr;
  glate::offline::OfflineTranslator *m_offline       = nullptr;
  QPointer<OfflineModelsDialog>      m_offlineDialog; // while its sheet is open
  quint64                            m_offlineRequest = 0;

  // App shell
  GlateShell                *m_shell          = nullptr;
  QPointer<QWidget>          m_welcome;
  QMenu                     *m_menu           = nullptr;
  bool                       m_working        = false;
  bool                       m_noInternet     = false; // the last translation could not reach Google
  bool                       m_listAsked      = false; // the list of offline languages, for this text
  bool                       m_onlineOnce     = false; // this text online although offline mode is on
  QString                    m_detected;               // what Auto Detect found
  QString                    m_seenText;               // the text to translate, as last seen
  // The translation on its way, and the one shown: the boxes may have changed since.
  struct Pair { QString from, to; };
  Pair                       m_asked;
  QString                    m_askedText;
  Pair                       m_shown;
  std::function<void()>      m_lastReading;            // for Try again
  bool                       m_nextResultOffline = false; // set before processTranslation()
  bool                       m_resultOffline  = false;    // what src2 shows now
  bool                       m_nextResultFallback = false; // offline because Google limited requests
  bool                       m_resultFallback = false;
  QString                    m_onlineText;     // text of the last online request
  QString                    m_fallbackDetail; // set while an offline fallback runs
  QString                    m_resultPair;                // "English to Spanish"
  QString                    m_pendingOfflineText;        // waits for the licence status
};

#endif // MAINWINDOW_H
