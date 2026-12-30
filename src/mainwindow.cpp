#include "mainwindow.h"

#include <QFile>
#include <QHBoxLayout>
#include <QShortcut>
#include <QUrlQuery>

#include "glateshell.h"
#include "GlateLicenseConfig.h"
#include "accountdialog.h"
#include "licenseservice.h"
#include "offlinemodelsdialog.h"
#include "translationreply.h"
#include "mainview.h"
#include "utils.h"

#include "LanguageDetector.h"
#include "Languages.h"
#include "ModelManager.h"
#include "ModelStore.h"
#include "OfflineTranslator.h"
#include "TranslationEngine.h"

#include "Diagnostics.h"
#include "Logging.h"

#include <QLabel>
#include <QActionGroup>
#include <QMenu>
#include <QPainter>
#include <QMimeData>
#include <QTabWidget>
#include <QTimer>
#include <QClipboard>
#include <QComboBox>
#include <QScrollBar>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

#include <memory>

#include <utility>

#include <WindowChrome.h>

#include <tk/ui/ui.h>

namespace {
// Google takes no more at a time.
constexpr int kLongestText = 5000;
// First-run card: shown while both panes are empty, until this many translations.
constexpr int kWelcomeTranslations = 3;
// The source language chosen last, for offline mode with Auto Detect.
constexpr auto kLastSourceKey = "translation/lastSource";
constexpr auto kTranslationCountKey = "shell/translationCount";
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new MainView(this)) {
  setCentralWidget(ui);

  m_trayManager = new SystemTrayManager(this);

  connect(m_trayManager, &SystemTrayManager::showWindow, this, [=, this]() {
    this->showNormal();
    m_trayManager->updateMenu(this->isVisible());
  });
  connect(m_trayManager, &SystemTrayManager::hideWindow, this, [=, this]() {
    this->hide();
    m_trayManager->updateMenu(this->isVisible());
  });
  connect(m_trayManager, &SystemTrayManager::quitRequested, this, [=, this]() {
    m_forceQuit = true;
    this->close();
  });

  m_trayManager->updateMenu(true);

  this->setWindowTitle(QApplication::applicationName() + " v" +
                       QApplication::applicationVersion());
  this->setWindowIcon(QIcon(":/icons/app/icon-64.png"));

  // The app's own title bar and window edge, when chosen. Before show(), so the
  // frameless flag is in place before the native window is created.
  if (m_settings.value("appearance/csd", WindowChrome::defaultEnabled()).toBool()) {
    WindowChrome::Config cfg;
    cfg.title = QApplication::applicationName();
    cfg.icon = QApplication::windowIcon();
    WindowChrome::install(this, cfg);
  }

  const auto shortcut = new QShortcut(QKeySequence(tr("Shift+Return", "Translate")), this);
  shortcut->setContext(Qt::WindowShortcut);
  shortcut->setAutoRepeat(false); // holding the keys translates once
  connect(shortcut, &QShortcut::activated, ui->translate, &QAbstractButton::click);
  connect(ui->translate, &QAbstractButton::clicked, this, &MainWindow::translate_clicked);
  setMinimumSize(720, 460);

  ui->src1->installEventFilter(this);

  // read language codes and initialize vars
  readLangCode();

  // populate lang combos
  ui->lang1->blockSignals(true);
  ui->lang2->blockSignals(true);

  ui->lang1->addItem("Auto Detect");
  ui->lang1->addItems(m_langName);
  ui->lang2->addItems(m_langName);
  for (int i = 0; i < ui->lang1->count(); i++)
    ui->lang1->setItemIcon(i, tk::ui::icons::themed(i == 0 ? QStringLiteral("wand")
                                                           : QStringLiteral("languages")));
  for (int i = 0; i < ui->lang2->count(); i++)
    ui->lang2->setItemIcon(i, tk::ui::icons::themed(QStringLiteral("languages")));

  // load settings
  ui->lang1->setCurrentIndex(m_settings.value("lang1", 0).toInt());
  ui->lang2->setCurrentIndex(m_settings.value("lang2", 20).toInt());

  ui->switch_lang->setEnabled(ui->lang1->currentIndex() != 0);
  if (ui->lang1->currentIndex() > 0)
    m_settings.setValue(kLastSourceKey, getSourceLang());

  ui->lang1->blockSignals(false);
  ui->lang2->blockSignals(false);

  if (m_settings.value("geometry").isValid()) {
    restoreGeometry(m_settings.value("geometry").toByteArray());
    if (m_settings.value("windowState").isValid()) {
      restoreState(m_settings.value("windowState").toByteArray());
    } else {
      const QScreen *pScreen = QGuiApplication::screenAt(
          this->mapToGlobal(QPoint(this->width() / 2, 0)));
      if (pScreen) {
        this->move(pScreen->availableGeometry().center() - this->rect().center());
      }
    }
  }

  // init media player
  m_player = new QMediaPlayer(this);
  m_ttsDownloader = new TtsDownloader(this);
  const auto audioOutput = new QAudioOutput(this);
  audioOutput->setVolume(1.0);
  m_player->setAudioOutput(audioOutput);

  connect(m_ttsDownloader, &TtsDownloader::progress, this,
          [=, this](const QString &status) {
            const QString activeButton = activePlayButtonName();
            if (!activeButton.isEmpty()) {
              setPlayButtonState(activeButton, Reading::Preparing, status);
            }
          });
  connect(m_ttsDownloader, &TtsDownloader::finished, this,
          [=, this](const QStringList &audioFiles) {
            if (!m_ttsSessionActive) {
              return;
            }
            m_ttsLocalFiles = audioFiles;
            m_ttsCurrentIndex = 0;
            if (m_ttsLocalFiles.isEmpty()) {
              showSpeechError(QString());
              stopTtsSession(false);
              return;
            }
            playCurrentTtsChunk();
          });
  connect(m_ttsDownloader, &TtsDownloader::failed, this,
          [=, this](const QString &error) {
            stopTtsSession(false);
            qCWarning(glate::shell::lcSpeech).noquote()
                << "speech download failed:" << glate::shell::redactUrlQueries(error);
            showSpeechError(glate::shell::redactUrlQueries(error));
          });
  connect(m_player, &QMediaPlayer::playbackStateChanged, this,
          [=, this](QMediaPlayer::PlaybackState state) {
            const QString activeButton = activePlayButtonName();
            if (!activeButton.isEmpty() &&
                state == QMediaPlayer::StoppedState) {
              setPlayButtonState(activeButton, Reading::Idle);
              m_playSelected = false;
              m_selectedText.clear();
            }
            if (!activeButton.isEmpty() &&
                state == QMediaPlayer::PlayingState) {
              setPlayButtonState(activeButton, Reading::Playing);
            }
          });

  connect(m_player, &QMediaPlayer::errorOccurred, this,
          [=, this](QMediaPlayer::Error error, const QString &errorString) {
            Q_UNUSED(error);
            stopTtsSession(false);
            const QString message =
                errorString.isEmpty() ? m_player->errorString() : errorString;
            qCWarning(glate::shell::lcSpeech).noquote() << "playback failed:" << message;
            showSpeechError(message);
          });

  connect(m_player, &QMediaPlayer::mediaStatusChanged, this,
          [=, this](QMediaPlayer::MediaStatus mediastate) {
            if (mediastate == QMediaPlayer::EndOfMedia) {
              if (m_ttsSessionActive) {
                ++m_ttsCurrentIndex;
                if (m_ttsCurrentIndex < m_ttsLocalFiles.size()) {
                  playCurrentTtsChunk();
                } else {
                  stopTtsSession(false);
                }
                return;
              }
            }

            const QString activeButton = activePlayButtonName();
            if (!activeButton.isEmpty() &&
                (mediastate == QMediaPlayer::LoadingMedia ||
                 mediastate == QMediaPlayer::BufferingMedia)) {
              setPlayButtonState(activeButton, Reading::Preparing);
            }
            if (!activeButton.isEmpty() &&
                (mediastate == QMediaPlayer::BufferedMedia)) {
              setPlayButtonState(activeButton, Reading::Playing);
            }
          });

  resetPlayIcons();

  m_clipboard = QApplication::clipboard();

  // init share
  m_share = new Share(this);
  m_share->setWindowTitle(QApplication::applicationName() +
                          QStringLiteral(" | Share translation"));
  m_share->setWindowFlag(Qt::Dialog);
  m_share->setWindowModality(Qt::NonModal);

  // LicenseService is the single point that any class calls for Pro gating.
  // MainWindow connects its upgradeRequested() to the Account dialog here.
  connect(LicenseService::instance(), &LicenseService::upgradeRequested,
          this, [this]() {
              openAccount();
              m_accountDialog->highlightPurchaseButton();
          });

  m_lineByLine = new LineByLine(this, m_clipboard);
  m_lineByLine->setWindowTitle(QApplication::applicationName() +
                               " | LineByLine translation");
  m_lineByLine->setWindowFlag(Qt::Dialog);
  m_lineByLine->setWindowModality(Qt::NonModal);
  connect(m_lineByLine, &LineByLine::readSourceRequested, this,
          [this](const QString &text) {
            toggleOrStartTts("line_read_src", getSourceLang(),
                             getLangName(getSourceLang()), text);
          });
  connect(m_lineByLine, &LineByLine::readTranslationRequested, this,
          [this](const QString &text) {
            toggleOrStartTts("line_read_tr", getTransLang(),
                             getLangName(getTransLang()), text);
          });

  // init settings
  init_settings();
  initOffline();

  // init history
  init_history();

  if (m_settings.value("lastTranslation").isValid()) {
    const QFileInfo check(QDir(utils::returnPath("history"))
                              .filePath(m_settings.value("lastTranslation").toString()
                                        + ".json"));
    if (check.exists()) {
      m_translationId = m_settings.value("lastTranslation").toString();
      m_historyWidget->loadHistoryItem(
          QDir(utils::returnPath("history"))
              .filePath(m_translationId + ".json"));
    }
  }

  // ── Account & licence ──────────────────────────────────────────────────────
  m_licenseManager = new AccountLicenseManager(glateAccountLicenseConfig(), this);
  LicenseService::instance()->setAccountManager(m_licenseManager);
  connect(m_licenseManager, &AccountLicenseManager::licenseStatusUpdated,
          this, &MainWindow::onLicenseStatusUpdated);

  // Account dialog, created once, shown on demand via the toolbar button
  m_accountDialog = new AccountDialog(this);
  m_accountDialog->setWindowFlag(Qt::Dialog);
  m_accountDialog->setWindowModality(Qt::NonModal);
  m_accountDialog->setAccountManager(m_licenseManager);

  // Restore / generate the serial and kick off a background licence check.
  m_licenseManager->ensureSerial();
  m_accountDialog->setSerial(m_licenseManager->serial());
  m_licenseManager->checkPurchase(m_licenseManager->serial());

  QMetaObject::connectSlotsByName(this);
  on_src1_textChanged();
  on_src2_textChanged();
  initShell();
  // What's new reads "firstRun" to tell an update from a new install.
  m_shell->showWhatsNewIfUpdated();
  m_settings.setValue("firstRun", false);
}

// TODO skip duplicate history item by checking translationId

void MainWindow::init_history() {
  utils::returnPath("history");
  m_historyWidget = new History(this);
  m_historyWidget->setWindowTitle(QApplication::applicationName() +
                                  " | History");
  m_historyWidget->setWindowFlag(Qt::Dialog);
  m_historyWidget->setWindowModality(Qt::NonModal);
  connect(m_historyWidget, &History::setTranslationId, this,
          [=, this](QString transId) { this->m_translationId = transId; });
  connect(m_historyWidget, &History::historyItemMeta, this,
          [=, this](QStringList historyItemMeta) {
            if (historyItemMeta.count() >= 4) {
              m_currentTranslationData.clear();
              m_settings.setValue(
                  "lastTranslation",
                  m_translationId); // translation id is set before this functor
                                    // is called via signal
              QString from, to, src1, src2;
              from = historyItemMeta.at(0);
              to = historyItemMeta.at(1);
              src1 = historyItemMeta.at(2);
              src2 = historyItemMeta.at(3);
              ui->src1->setPlainText(src1);
              ui->src2->setPlainText(src2);
              m_resultOffline = historyItemMeta.value(4) == QLatin1String("offline");
              m_resultFallback = false;
              m_resultPair = tr("%1 to %2").arg(from, to);
              updateOfflineCaption();
              ui->lang1->setCurrentText(from);
              ui->lang2->setCurrentText(to);
            }
          });
}


void MainWindow::init_settings() {
  m_globalShortcut = new glate::shortcut::GlobalShortcut(
      QStringLiteral("com.ktechpit.glate"), QStringLiteral("quick-translate"),
      tr("Quick Translate: translate the selected text"), this);
  connect(m_globalShortcut, &glate::shortcut::GlobalShortcut::activated, this,
          &MainWindow::quickTranslate);
  m_settingsWidget = new Settings(this, m_globalShortcut);
  m_settingsWidget->setWindowTitle(QApplication::applicationName() +
                                   " | Settings");
  m_settingsWidget->setWindowFlag(Qt::Dialog);
  m_settingsWidget->setWindowModality(Qt::NonModal);
}

void MainWindow::quickTranslate(const QByteArray &activationToken) {
  qCInfo(glate::shell::lcApp) << "quick translate";
  if (!activationToken.isEmpty()) {
    // Qt reads it once when the window asks to be activated (Wayland xdg-activation).
    qputenv("XDG_ACTIVATION_TOKEN", activationToken);
  }
  const bool wayland = QGuiApplication::platformName().startsWith("wayland");
  // Without a token the compositor refuses to activate a window that is
  // already shown (KDE only marks it as asking for attention), but it gives
  // focus to a window that appears: show it anew.
  if (wayland && activationToken.isEmpty() && isVisible() && !isActiveWindow())
    hide();
  setWindowState((windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
  show();
  raise();
  activateWindow();
  // On Wayland the selection is only offered to the active window: wait for
  // that, but not forever. X11 and Windows have it at once.
  if (!wayland || isActiveWindow()) {
    translateSelection();
    return;
  }
  auto *wait = new QTimer(this);
  wait->setSingleShot(true);
  auto done = std::make_shared<bool>(false);
  const auto run = [this, wait, done] {
    if (*done)
      return;
    *done = true;
    wait->deleteLater();
    translateSelection();
  };
  connect(wait, &QTimer::timeout, this, run);
  connect(qApp, &QGuiApplication::applicationStateChanged, wait,
          [run](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive)
              QTimer::singleShot(50, run);
          });
  wait->start(600);
}

void MainWindow::translateSelection() {
  // The selected text (X11, Wayland); else the clipboard (Windows, or nothing
  // selected: copy, then the shortcut).
  const QClipboard *clipboard = QGuiApplication::clipboard();
  QString text;
  if (clipboard->supportsSelection())
    text = clipboard->text(QClipboard::Selection);
  if (text.trimmed().isEmpty())
    text = clipboard->text(QClipboard::Clipboard);
  if (text.trimmed().isEmpty()) {
    qCInfo(glate::shell::lcApp)
        << "quick translate: no selected text"
        << (isActiveWindow() ? "(window active)" : "(window not active)");
    return;
  }
  ui->src1->setPlainText(text);
  ui->lang1->setCurrentIndex(0);
  ui->translate->click();
}

void MainWindow::textSelectionChanged(QTextEdit *editor) {
  const QString selection = editor->textCursor().selectedText().trimmed();
  if (!selection.isEmpty()) {
    m_textOptionWidget->setObjectName("selection_" + editor->objectName());
    m_textOptionWidget->move(QCursor::pos().x(), QCursor::pos().y() + 10);
    m_textOptionWidget->resize(m_textOptionWidget->minimumSizeHint());
    m_textOptionWidget->adjustSize();
    m_textOptionWidget->show();

    textOptionForm.readPushButton->disconnect();
    textOptionForm.copyPushButton->disconnect();

    connect(textOptionForm.readPushButton, &QPushButton::clicked, this, [=, this]() {
      if (this->findChild<QTextEdit *>(m_textOptionWidget->objectName()
                                           .split("selection_")
                                           .last()
                                           .trimmed()) != nullptr) {
        m_playSelected = true;
        m_selectedText = selection;
        if (m_textOptionWidget->objectName()
                .split("selection_")
                .last()
                .trimmed() == "src1") {
          on_play1_clicked();
        } else {
          on_play2_clicked();
        }
        m_textOptionWidget->hide();
      }
    });

    connect(textOptionForm.copyPushButton, &QPushButton::clicked, this, [=, this]() {
      m_clipboard->setText(selection);
      m_textOptionWidget->hide();
    });
  } else {
    m_playSelected = false;
    m_selectedText.clear();
  }
}

bool MainWindow::eventFilter(QObject *o, QEvent *e) {
  // In the text boxes Shift+Return would insert a line break: translate
  // instead. One key press brings ShortcutOverride, KeyPress and KeyRelease
  // here, so claim all three but translate only on the first press, not on
  // its key repeats.
  if (e->type() == QEvent::KeyRelease || e->type() == QEvent::KeyPress ||
      e->type() == QEvent::ShortcutOverride) {
    if (o == ui->src1 || o == ui->src2) {
      const auto keyEvent = static_cast<QKeyEvent *>(e);
      if (keyEvent->key() != Qt::Key_Return ||
          !(keyEvent->modifiers() & Qt::ShiftModifier))
        return false;
      if (e->type() == QEvent::ShortcutOverride) {
        // Accepted: the window shortcut stays quiet, the KeyPress comes here.
        e->accept();
      } else if (e->type() == QEvent::KeyPress && !keyEvent->isAutoRepeat()) {
        ui->translate->click();
      }
      return true;
    }
  }
  return QMainWindow::eventFilter(o, e);
}



void MainWindow::closeEvent(QCloseEvent *event) {

  m_settings.setValue("geometry", saveGeometry());
  m_settings.setValue("windowState", saveState());

  // Use live UI state for this close action, then persist it.
  const bool closeToTray =
      m_settingsWidget != nullptr
          ? m_settingsWidget->closeToTrayEnabled()
          : m_settings.value("closeToTray", true).toBool();
  m_settings.setValue("closeToTray", closeToTray);

  if (!m_forceQuit && m_trayManager->isTrayAvailable() && closeToTray) {
    m_trayManager->updateMenu(false);
    this->hide();
    event->ignore();
    return;
  }
  qApp->quit();

  QMainWindow::closeEvent(event);
}



void MainWindow::readLangCode() {
  QFile lang(":/resources/lang.glate");
  if (!lang.open(QIODevice::ReadOnly)) {
    qWarning("Unable to open file");
    return;
  }
  while (!lang.atEnd()) {
    auto langLine = QString(lang.readLine());
    QStringList langItem = langLine.split("<=>");
    m_langName.append(langItem.at(0).trimmed());
    m_langCode.append(langItem.at(1).trimmed());
  }
  lang.close();

  // TTS
  QFile tts(":/resources/tts.glate");
  if (!tts.open(QIODevice::ReadOnly)) {
    qWarning("Unable to open file");
    return;
  }
  while (!tts.atEnd()) {
    auto ttsCode = QString(tts.readLine());
    m_supportedTts.append(ttsCode.trimmed());
  }
  tts.close();
}

MainWindow::~MainWindow() {
  stopTtsSession(true);
}

void MainWindow::translate_clicked() {
  // clear processor vars
  m_currentTranslationData.clear();
  m_fallbackDetail.clear(); // a fallback still running belongs to the last text
  m_offlineRequest = 0;
  if (ui->src1->toPlainText().trimmed().isEmpty())
    return;
  ui->clearState();
  // The last translation stays, paler, until the new one is here.
  ui->setResultOld(true);

  if (m_request != nullptr) {
    m_request->blockSignals(true);
    m_request->deleteLater();
    m_request->blockSignals(false);
    m_request = nullptr;
    setWorking(false);
  }

  if (m_request == nullptr) {
    m_request = new Request(this);
    connect(m_request, &Request::requestStarted, this,
            [=, this]() { setWorking(true); });
    connect(m_request, &Request::requestFinished, this, [=, this](QString reply) {
      // save cache for line by line use
      saveByTransId(m_translationId, reply);
      m_nextResultOffline = false;
      m_noInternet = false;
      refreshMark();
      // load to view
      processTranslation(reply);
      setWorking(false);
      m_settings.setValue("lastTranslation", m_translationId);
    });
    connect(m_request, &Request::downloadError, this,
            [=, this](QString errorString, int httpStatus) {
      setWorking(false);
      const QString detail = glate::shell::redactUrlQueries(errorString);
      qCWarning(glate::shell::lcNetwork).noquote() << "translation failed:" << detail;
      if (httpStatus == 429 && fallBackOffline(detail))
        return;
      if (httpStatus == 429) {
        showRateLimitError(detail);
        return;
      }
      m_noInternet = httpStatus == 0;
      refreshMark();
      if (m_noInternet) {
        showFailure(tr("No internet connection"),
                    tr("Glate could not reach the translation service. Your text is still here."),
                    detail, true);
        return;
      }
      showFailure(tr("Could not translate"),
                  tr("The translation service did not answer. Try again in a moment."), detail,
                  false);
    });

    const QString src1 = ui->src1->toPlainText();

    if (offlineModeEnabled() && !std::exchange(m_onlineOnce, false)) {
      m_request->deleteLater();
      m_request = nullptr;
      translateOffline(src1);
      return;
    }

    qCInfo(glate::shell::lcNetwork) << "online translation" << getSourceLang()
                                    << "->" << getTransLang() << src1.size()
                                    << "characters";
    m_onlineText = src1;
    m_translationId = utils::generateRandomId(20);
    m_request->translate(getSourceLang(), getTransLang(), src1);
  }
}

void MainWindow::saveByTransId(const QString &translationId,
                               const QString &reply) {
  QFile jsonFile(QDir(utils::returnPath("cache")).filePath(translationId + ".glate"));
  if (!jsonFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    qWarning() << "Unable to open cache file for writing:" << jsonFile.fileName()
               << jsonFile.errorString();
    return;
  }

  const qint64 written = jsonFile.write(reply.toUtf8());
  if (written < 0) {
    qWarning() << "Unable to write cache file:" << jsonFile.fileName()
               << jsonFile.errorString();
  }

  jsonFile.close();
}

void MainWindow::processTranslation(const QString &reply) {
  m_currentTranslationData = translationreply::sentences(reply);
  if (m_currentTranslationData.isEmpty()) {
    qCWarning(glate::shell::lcNetwork) << "translation reply without sentences";
    showFailure(tr("Could not translate"),
                tr("The translation service returned nothing. Try again in a moment."), QString(),
                false);
    return;
  }
  ui->clearState();
  ui->setResultOld(false);
  ui->src2->setPlainText(translationreply::text(m_currentTranslationData));
  // scroll to top
  ui->src2->verticalScrollBar()->triggerAction(QScrollBar::SliderToMinimum);
  m_resultOffline = m_nextResultOffline;
  m_resultFallback = m_resultOffline && m_nextResultFallback;
  m_nextResultOffline = false;
  m_nextResultFallback = false;
  m_resultPair = tr("%1 to %2").arg(getLangName(getSourceLang()),
                                     getLangName(getTransLang()));
  updateOfflineCaption();
  // history save
  QStringList meta = QStringList()
                     << getLangName(getSourceLang())
                     << getLangName(getTransLang()) << ui->src1->toPlainText()
                     << ui->src2->toPlainText()
                     << QDateTime::currentDateTime().toLocalTime().toString();
  if (m_resultOffline)
    meta << QStringLiteral("offline");
  m_historyWidget->insertItem(meta, false, m_translationId);
  m_settings.setValue(kTranslationCountKey,
                      m_settings.value(kTranslationCountKey, 0).toInt() + 1);
}

QString MainWindow::getSourceLang() const {
  const int indexLang1 = ui->lang1->currentIndex();
  if (indexLang1 == 0) {
    return m_detected.isEmpty() || !offlineModeEnabled() ? QStringLiteral("auto") : m_detected;
  } else {
    return m_langCode.at(indexLang1 - 1).trimmed();
  }
}

QString MainWindow::getTransLang() const {
  const int indexLang2 = ui->lang2->currentIndex();
  return m_langCode.at(indexLang2).trimmed();
}


// A failed translation says so where the translation would be, with the ways on.
void MainWindow::showFailure(const QString &heading, const QString &explanation,
                             const QString &detail, bool offerOffline) {
  const QString shown = glate::shell::urlsToHosts(detail);
  qCWarning(glate::shell::lcApp).noquote() << "error shown:" << heading << shown;
  ui->setResultOld(false);
  ui->src2->clear();
  auto *state = new tk::ui::EmptyState(QStringLiteral("circle-alert"), heading, explanation,
                                       tk::ui::EmptyKind::Failed);
  const auto add = [state](const QString &words, const QString &icon) {
    QPushButton *made =
        tk::ui::button(words, tk::ui::Kind::Default, tk::ui::Size::Default, icon, state);
    state->addAction(made);
    return made;
  };
  connect(add(tr("Try again"), QStringLiteral("refresh-cw")), &QPushButton::clicked, this,
          &MainWindow::translate_clicked);
  if (offerOffline && glate::offline::TranslationEngine::isAvailable()) {
    connect(add(tr("Translate offline"), QStringLiteral("laptop")), &QPushButton::clicked, this,
            [this] { translateOffline(ui->src1->toPlainText()); });
  } else if (!offerOffline) {
    connect(add(tr("Report a problem"), QStringLiteral("bug")), &QPushButton::clicked, this,
            [this, heading, shown] {
              m_shell->showBugReport(heading + QStringLiteral("\n\n") +
                                     glate::shell::redactUrlQueries(shown));
            });
  }
  if (!shown.isEmpty() && !offerOffline) {
    QPushButton *details = tk::ui::button(tr("Details"), tk::ui::Kind::Flat);
    state->addAction(details);
    connect(details, &QPushButton::clicked, this, [this, shown] { showDetails(shown); });
  }
  ui->showState(state);
}

// The technical message, ready to copy.
void MainWindow::showDetails(const QString &detail) {
  auto *sheet = new tk::ui::Sheet(tr("Details"), nullptr, tk::ui::SheetWidth::Small);
  QLabel *text = tk::ui::label(detail, tk::ui::Role::Mono);
  text->setWordWrap(true);
  text->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
  sheet->body()->addWidget(text);
  sheet->setCloseFoot();
  QPushButton *copy = tk::ui::button(tr("Copy"), tk::ui::Kind::Flat, tk::ui::Size::Default,
                                     QStringLiteral("copy"));
  connect(copy, &QPushButton::clicked, sheet, [this, detail] {
    m_clipboard->setText(detail);
    tk::ui::showToast(this, tr("Details copied"));
  });
  sheet->addFootLead(copy);
  sheet->open(this);
}

// The translation stays, so this is a line over it.
void MainWindow::showSpeechError(const QString &detail) {
  if (!detail.isEmpty())
    qCWarning(glate::shell::lcSpeech).noquote() << "error shown:" << detail;
  ui->showNote(tk::ui::State::Error,
               tr("Could not read this aloud: the speech service did not answer."),
               tr("Try again"), [this, again = m_lastReading] {
                 if (again)
                   again();
               });
}

// The arrow turns into a ring, and cannot be pressed again, while a translation is on its way.
void MainWindow::setWorking(bool working) {
  m_working = working;
  ui->translate->setWorking(working);
  if (!working)
    ui->setResultOld(false);
  updateTranslateToolTip();
}

void MainWindow::on_clear_clicked() {
  stopTtsSession(true);
  m_pendingOfflineText = QString();

  ui->clearState();
  ui->clearNote();
  ui->src1->clear();
  ui->src2->clear();

  if (m_request != nullptr) {
    m_request->blockSignals(true);
    m_request->deleteLater();
    m_request->blockSignals(false);
    m_request = nullptr;
    setWorking(false);
  }
  m_currentTranslationData.clear();
  m_translationId.clear();
  m_lineByLine->clearData();
  m_offlineRequest = 0; // drop a result still on its way
  m_fallbackDetail.clear();
}

void MainWindow::on_paste_clicked() const {
  const QMimeData *mimeData = m_clipboard->mimeData();
  if (mimeData->hasText()) {
    ui->src1->setPlainText(mimeData->text());
  }
}

void MainWindow::on_switch_lang_clicked() const {
  const int index1 = ui->lang1->currentIndex();
  const int index2 = ui->lang2->currentIndex();

  ui->lang1->setCurrentIndex(index2 + 1);
  ui->lang2->setCurrentIndex(index1 - 1);

  if (ui->src2->toPlainText().trimmed().isEmpty() == false) {
    const QString src1 = ui->src1->toPlainText();
    const QString src2 = ui->src2->toPlainText();

    ui->src2->setPlainText(src1);
    ui->src1->setPlainText(src2);
  }
}

void MainWindow::on_lang1_currentIndexChanged(int index) {
  m_settings.setValue("lang1", index);
  if (index != 0)
    m_settings.setValue(kLastSourceKey, getSourceLang());
  setDetected(QString());
  updateSwap();
  updateTranslateToolTip();
}

void MainWindow::updateSwap() {
  const bool known = ui->lang1->currentIndex() != 0;
  ui->switch_lang->setEnabled(known);
  ui->switch_lang->setToolTip(
      known ? tk::ui::tipWithKey(tr("Swap the languages"), ui->switch_lang->shortcut())
            : tr("Choose the language of the text to swap the two"));
}

// Auto Detect offline found `code`: the language box names it. Empty: plain Auto Detect again.
void MainWindow::setDetected(const QString &code) {
  if (code == m_detected)
    return;
  m_detected = code;
  ui->lang1->setItemText(0, code.isEmpty() ? tr("Auto Detect")
                                           : tr("%1 (detected)").arg(languageName(code)));
}

QString MainWindow::languageName(const QString &code) const {
  return m_langName.value(m_langCode.indexOf(code));
}

void MainWindow::on_lang2_currentIndexChanged(int index) {
  m_settings.setValue("lang2", index);
  updateTranslateToolTip();
}

// Names the pair and the shortcut; called whenever a language or the mode
// changes, so the shortcut never drops out of the tooltip.
void MainWindow::updateTranslateToolTip() {
  const QString name = m_working                                      ? tr("Translating")
                       : ui->mark->mode() == ModeMark::Mode::Offline ? tr("Translate offline")
                                                                      : tr("Translate");
  ui->translate->setToolTip(
      tk::ui::tipWithKey(name, QKeySequence(Qt::SHIFT | Qt::Key_Return)));
}

QString MainWindow::activePlayButtonName() const {
  const QStringList parts = m_player->objectName().split("_");
  return parts.isEmpty() ? QString() : parts.last();
}

void MainWindow::setPlayButtonState(const QString &buttonName, Reading state,
                                    const QString &status) const {
  const bool source = buttonName == "play1";
  if (!source && buttonName != "play2")
    return;
  QToolButton *button = source ? ui->play1 : ui->play2;
  QString tip = source ? tr("Read the text aloud") : tr("Read the translation aloud");
  if (state != Reading::Idle)
    tip = tr("Stop reading");
  if (state == Reading::Preparing && !status.isEmpty())
    tip = tr("%1 Click to stop.").arg(status);
  tk::ui::setButtonIcon(button, state == Reading::Idle ? QStringLiteral("volume-2")
                                                       : QStringLiteral("square"));
  button->setToolTip(tip);
  button->setAccessibleName(tip);
}

void MainWindow::resetPlayIcons() {
  setPlayButtonState("play1", Reading::Idle);
  setPlayButtonState("play2", Reading::Idle);
}

void MainWindow::stopTtsSession(bool stopPlayer) {
  if (m_ttsDownloader != nullptr) {
    m_ttsDownloader->cancel();
  }

  if (stopPlayer && m_player->playbackState() != QMediaPlayer::StoppedState) {
    m_player->stop();
  }

  m_ttsSessionActive = false;
  m_ttsLocalFiles.clear();
  m_ttsCurrentIndex = -1;
  m_playSelected = false;
  m_selectedText.clear();
  resetPlayIcons();
}

void MainWindow::playCurrentTtsChunk() {
  if (!m_ttsSessionActive || m_ttsCurrentIndex < 0 ||
      m_ttsCurrentIndex >= m_ttsLocalFiles.size()) {
    return;
  }

  const QString filePath = m_ttsLocalFiles.at(m_ttsCurrentIndex);
  if (filePath.isEmpty() || !QFile::exists(filePath)) {
    showSpeechError(QString());
    stopTtsSession(false);
    return;
  }

  m_player->setSource(QUrl::fromLocalFile(filePath));
  m_player->play();
}

void MainWindow::startTtsSession(const QString &playerName, const QString &text,
                                 const QString &ttsLang,
                                 const QString &voiceGender) {
  stopTtsSession(true);

  m_ttsLocalFiles.clear();
  m_ttsCurrentIndex = 0;
  m_ttsSessionActive = true;
  m_player->setObjectName("player_" + playerName);

  resetPlayIcons();
  setPlayButtonState(playerName, Reading::Preparing);

  m_ttsDownloader->start(text, ttsLang, voiceGender);
}

bool MainWindow::resolveTtsVoiceConfig(const QString &baseLang, QString &ttsLang,
                                       QString &ttsCheckLang,
                                       QString &voiceGender) const {
  const int voiceIdx = m_settings.value("voiceGender", 0).toInt();
  const auto voices = utils::availableVoices();
  const VoiceOption &voiceConf =
      voiceIdx < voices.size() ? voices.at(voiceIdx) : voices.first();

  voiceGender = voiceConf.gender;
  ttsLang = voiceConf.langOverride.isEmpty() ? baseLang : voiceConf.langOverride;
  ttsCheckLang =
      voiceConf.langOverride.isEmpty() ? baseLang
                                       : voiceConf.langOverride.split('-').first();
  return true;
}

void MainWindow::toggleOrStartTts(const QString &buttonName,
                                  const QString &baseLang,
                                  const QString &displayLang,
                                  const QString &text) {
  const QString activeButton = activePlayButtonName();
  const bool isPlaying =
      m_player->playbackState() == QMediaPlayer::PlayingState;

  // Toggle off, also while the audio is on its way; never consumes a play credit.
  if ((isPlaying || m_ttsSessionActive) && activeButton == buttonName) {
    stopTtsSession(true);
    return;
  }

  if (isPlaying && activeButton != buttonName) {
    stopTtsSession(true);
  }

  // Check free-tier daily TTS limit before doing any work.
  if (!LicenseService::instance()->checkTtsAccess())
    return;

  QString ttsLang;
  QString ttsCheckLang;
  QString voiceGender;
  resolveTtsVoiceConfig(baseLang, ttsLang, ttsCheckLang, voiceGender);

  if (!m_supportedTts.contains(ttsCheckLang, Qt::CaseInsensitive)) {
    ui->showNote(tk::ui::State::Warning,
                 tr("Glate cannot read %1 aloud: the speech service has no voice for it.")
                     .arg(displayLang));
    return;
  }

  m_lastReading = [this, buttonName, baseLang, displayLang, text] {
    toggleOrStartTts(buttonName, baseLang, displayLang, text);
  };
  startTtsSession(buttonName, text, ttsLang, voiceGender);
}

void MainWindow::on_play2_clicked() {
  QString text = ui->src2->toPlainText();
  if (m_playSelected)
    text = m_selectedText;

  toggleOrStartTts("play2", getTransLang(), languageName(getTransLang()), text);
}

void MainWindow::on_play1_clicked() {
  QString text = ui->src1->toPlainText();
  if (m_playSelected)
    text = m_selectedText;

  toggleOrStartTts("play1", getSourceLang(), getLangName(getSourceLang()), text);
}

void MainWindow::on_src1_textChanged() {
  setDetected(QString());
  QString text = ui->src1->toPlainText();
  if (text.size() > kLongestText) {
    const QString rest = text.mid(kLongestText);
    text.truncate(kLongestText);
    {
      const QSignalBlocker quiet(ui->src1);
      ui->src1->setPlainText(text);
    }
    ui->src1->moveCursor(QTextCursor::End);
    ui->showNote(tk::ui::State::Warning,
                 tr("Glate translates 5,000 characters at a time. The last %L1 were left out.")
                     .arg(rest.size()),
                 tr("Put the rest in next"),
                 [this, rest] { ui->src1->setPlainText(rest); });
  }
  const bool any = !text.trimmed().isEmpty();
  ui->counter->setText(tr("%L1 / %L2").arg(text.size()).arg(kLongestText));
  ui->play1->setEnabled(any);
  ui->clear->setEnabled(!text.isEmpty() || !ui->src2->document()->isEmpty());
  if (!m_working)
    ui->translate->setEnabled(any);
}

void MainWindow::on_src2_textChanged() {
  const bool any = !ui->src2->document()->isEmpty();
  for (QToolButton *tool : {ui->play2, ui->copy, ui->share})
    tool->setEnabled(any);
  ui->lineByline->setEnabled(any);
  ui->clear->setEnabled(any || !ui->src1->document()->isEmpty());
}

void MainWindow::on_copy_clicked() {
  const QString text = ui->src2->toPlainText();
  if (!text.isEmpty()) {
    m_clipboard->setText(text);
    tk::ui::showToast(this, tr("Translation copied"));
  }
}

void MainWindow::on_share_clicked() {
  m_share->setTranslation(ui->src2->toPlainText(), m_translationId,
                          getTransLang());
  if (m_share->isVisible() == false) {
    m_share->showNormal();
  }
}

void MainWindow::openSettings() const {
  if (m_settingsWidget->isVisible() == false) {
    m_settingsWidget->showNormal();
  }
}

void MainWindow::on_history_clicked() const {
  if (m_historyWidget->isVisible() == false) {
    m_historyWidget->loadHistory();
    m_historyWidget->showNormal();
  }
}

void MainWindow::on_lineByline_clicked() {
  if (m_translationId.isEmpty()) {
    ui->showNote(tk::ui::State::Note, tr("Translate something first."));
    return;
  }
  if (m_lineByLine->isVisible() == false) {
    if (m_translationId != m_lineByLine->getTId()) {
      m_lineByLine->clearData();
      if (m_currentTranslationData.isEmpty() == false) {
        m_lineByLine->setData(m_currentTranslationData,
                              getLangName(getSourceLang()),
                              getLangName(getTransLang()), m_translationId);
      } else {
        // load translation from cache;
        QFile jsonFile(QDir(utils::returnPath("cache")).filePath(m_translationId + ".glate"));
        if (!jsonFile.open(QFile::ReadOnly)) {
          ui->showNote(tk::ui::State::Error, tr("This translation is no longer stored. Translate it again."));
          return;
        }

        m_currentTranslationData =
            translationreply::sentences(QString::fromUtf8(jsonFile.readAll()));
        jsonFile.close();

        m_lineByLine->setData(m_currentTranslationData, getLangName(getSourceLang()),
                              getLangName(getTransLang()), m_translationId);
      }
    }
    m_lineByLine->showNormal();
  }
}

// convert lang code to lang name.
QString MainWindow::getLangName(const QString &langCode) const {
  if (langCode == "auto") {
    return "Auto Detected";
  } else {
    QStringList langNameList = m_langName;
    langNameList.removeAt(0); // remove auto detect
    QString langName = langNameList.at(m_langCode.lastIndexOf(langCode) - 1);
    return langName;
  }
}

// not tested not being used yet
QString MainWindow::getLangCode(const QString &langName) const {
  if (langName.contains("auto", Qt::CaseInsensitive)) {
    return "auto";
  } else {
    const QStringList langCodeList = m_langCode;
    QString langCode = langCodeList.at(m_langName.lastIndexOf(langName) - 1);
    return langCode;
  }
}

void MainWindow::on_menu_clicked() { tk::ui::popUnder(m_menu, ui->menu); }

void MainWindow::showTour() {
  if (m_slider == nullptr) {
    m_slider = new Slider(this);
    m_slider->setWindowTitle(QApplication::applicationName() +
                             "  Introduction");
    m_slider->setWindowFlag(Qt::Dialog);
    m_slider->setMinimumSize(680, 420);
  }
  if (m_slider->isVisible() == false) {
    m_slider->showNormal();
    m_slider->start();
  }
}


// ── Account / licence ─────────────────────────────────────────────────────────

void MainWindow::openAccount() const {
    if (m_accountDialog->isVisible()) {
        m_accountDialog->raise();
        m_accountDialog->activateWindow();
        return;
    }
    m_accountDialog->showNormal();
}

void MainWindow::onLicenseStatusUpdated(
    const AccountLicenseManager::LicenseStatus &status)
{
    m_hasPremiumAccess = status.hasPaidAccess;

    // Keep the centralized gate in sync, all Pro-gated features read from here.
    LicenseService::instance()->setHasPaidAccess(status.hasPaidAccess);

    // Let the upgrade dialog know whether the user has had a trial so it can
    // show contextually appropriate copy ("eval ended" vs "try for free").
    using ES = LicenseService::EvaluationState;
    const ES evalState = status.evaluationActive
        ? ES::Active
        : (!status.active && status.evaluationEndTimestamp > 0)
              ? ES::Expired
              : ES::Unknown;
    LicenseService::instance()->setEvaluationState(evalState);
    LicenseService::instance()->setEvaluationDurationDays(m_licenseManager->config().evaluationDurationSecs / 86400);

    qCInfo(glate::shell::lcLicense)
        << "licence status:"
        << (status.active           ? "Pro"
            : status.evaluationActive ? "Evaluation"
                                      : "Free");
    m_licenseKnown = true;
    refreshMark();
    if (!m_pendingOfflineText.isNull()) {
        const QString pending = std::exchange(m_pendingOfflineText, QString());
        setWorking(false);
        translateOffline(pending);
    }
}

// ── Offline translation ─────────────────────────────────────────────────────

void MainWindow::initOffline() {
  using namespace glate::offline;
  m_modelStore = new ModelStore(utils::returnPath("models"));
  m_modelManager =
      new ModelManager(m_modelStore, ModelManager::defaultCatalogUrl(), this);
  m_offline = new OfflineTranslator(m_modelStore, this);

  const bool available = TranslationEngine::isAvailable();
  m_settingsWidget->setOfflineAvailable(available);
  if (!available)
    m_settingsWidget->setOfflineModeChecked(false);

  connect(m_settingsWidget, &Settings::offlineLanguagesRequested, this,
          [this]() { showOfflineLanguages(); });
  connect(m_settingsWidget, &Settings::offlineModeChanged, this,
          [this](bool enabled) {
            qCInfo(glate::shell::lcOffline) << "offline mode" << (enabled ? "on" : "off");
            refreshMark();
            // Turning it on with nothing downloaded: show what can be downloaded.
            if (enabled && m_modelStore->installed().isEmpty())
              showOfflineLanguages();
          });
  auto modelsChanged = [this](const QString &id) {
    qCInfo(glate::shell::lcOffline) << "models changed:" << id;
    m_offline->reloadModels();
    updateOfflineSummary();
  };
  connect(m_modelManager, &ModelManager::installed, this, modelsChanged);
  connect(m_modelManager, &ModelManager::removed, this, modelsChanged);

  connect(m_offline, &OfflineTranslator::finished, this,
          [this](quint64 requestId, const QList<QStringList> &pairs) {
            if (requestId != m_offlineRequest)
              return;
            m_offlineRequest = 0;
            setWorking(false);
            // Same shape as Google's reply, so display, history and the
            // line-by-line view work unchanged.
            const QString reply = translationreply::fromLines(pairs);
            m_translationId = utils::generateRandomId(20);
            saveByTransId(m_translationId, reply);
            m_nextResultOffline = true;
            m_nextResultFallback = !std::exchange(m_fallbackDetail, QString()).isNull();
            processTranslation(reply);
            m_settings.setValue("lastTranslation", m_translationId);
          });
  connect(m_offline, &OfflineTranslator::failed, this,
          [this](quint64 requestId, const QString &message) {
            if (requestId != m_offlineRequest && requestId != 0)
              return;
            m_offlineRequest = 0;
            setWorking(false);
            qCWarning(glate::shell::lcOffline).noquote() << "translation failed:" << message;
            const QString fallbackDetail = std::exchange(m_fallbackDetail, QString());
            if (!fallbackDetail.isNull()) {
              showRateLimitError(fallbackDetail);
              return;
            }
            showFailure(tr("Could not translate offline"), message, message, false);
          });

  updateOfflineSummary();
}

bool MainWindow::offlineModeEnabled() const {
  return glate::offline::TranslationEngine::isAvailable() &&
         m_settings.value(Settings::kKeyOfflineMode, false).toBool();
}

// 429: Google throttles this address for a while; the connection is fine.
void MainWindow::showRateLimitError(const QString &detail) {
  showFailure(tr("Google is limiting requests"),
              tr("Google refuses new translations from this computer for now. Try again in a "
                 "few minutes, or translate offline."),
              detail, true);
}

// When Google limits requests, translate the same text on this device if that
// needs no question: Pro, a chosen source language and the pair installed.
// Offline mode stays off, so the next translation tries Google again.
bool MainWindow::fallBackOffline(const QString &detail) {
  using glate::offline::TranslationPlan;
  if (!glate::offline::TranslationEngine::isAvailable() || !m_licenseKnown ||
      !m_hasPremiumAccess || m_onlineText.trimmed().isEmpty())
    return false;
  QString from = getSourceLang();
  if (from == QLatin1String("auto"))
    from = glate::offline::detectLanguage(m_onlineText).language;
  const QString to = getTransLang();
  if (m_offline->plan(from, to).status != TranslationPlan::Status::Ready)
    return false;
  qCInfo(glate::shell::lcOffline) << "rate limited online; translating" << from
                                  << "->" << to << "on this device";
  // Set first: if the engine refuses, its failed() follows and shows the
  // rate-limit error from this detail.
  m_fallbackDetail = detail;
  setWorking(true);
  m_offlineRequest = m_offline->translate(from, to, m_onlineText);
  if (m_offlineRequest == 0)
    setWorking(false);
  return true;
}

void MainWindow::translateOffline(const QString &text) {
  using glate::offline::TranslationPlan;
  // Right after start the licence status is not known yet; wait for it (up to
  // 5 s) instead of asking a Pro or evaluation user to upgrade.
  if (!m_licenseKnown) {
    const bool waiting = !m_pendingOfflineText.isNull();
    m_pendingOfflineText = text;
    setWorking(true);
    if (!waiting)
      QTimer::singleShot(5000, this, [this]() {
        if (m_pendingOfflineText.isNull())
          return;
        m_licenseKnown = true; // no answer: let checkAccess() decide from what it has
        const QString pending = std::exchange(m_pendingOfflineText, QString());
        setWorking(false);
        translateOffline(pending);
      });
    return;
  }
  // The licence may have lapsed since offline mode was turned on. Never fall
  // back to the online service silently: the user expects text to stay local.
  if (!LicenseService::instance()->checkAccess(tr("Offline translation")))
    return;

  const QString to = getTransLang();
  QString from = getSourceLang();
  if (from == QLatin1String("auto")) {
    const glate::offline::Detection found = glate::offline::detectLanguage(text);
    if (!found.isSure() || !m_langCode.contains(found.language) || found.language == to) {
      askForLanguage(found.candidates);
      return;
    }
    from = found.language;
    setDetected(from); // the language box names it, so a wrong guess is seen
  }
  const TranslationPlan plan = m_offline->plan(from, to);

  if (plan.status == TranslationPlan::Status::MissingModels) {
    QStringList codes;
    for (const auto &direction : plan.missing) {
      const QString side = direction.from == glate::offline::kPivotLanguage
                               ? direction.to
                               : direction.from;
      const QString code = glate::offline::toGlateCode(side);
      if (!codes.contains(code))
        codes.append(code);
    }
    QStringList names;
    for (const QString &code : codes)
      names.append(getLangName(code));
    askToDownload(codes, names);
    return;
  }
  qCInfo(glate::shell::lcOffline) << "offline translation" << from << "->" << to
                                  << text.size() << "characters";
  setWorking(true);
  m_offlineRequest = m_offline->translate(from, to, text);
  if (m_offlineRequest == 0)
    setWorking(false); // failed() follows with the reason
}

// The text is too short to tell its language: one press chooses it and translates.
void MainWindow::askForLanguage(const QStringList &candidates) {
  QStringList offered;
  const auto offer = [&](const QString &code) {
    if (offered.size() < 3 && m_langCode.contains(code) && code != getTransLang() &&
        !offered.contains(code))
      offered.append(code);
  };
  for (const QString &code : candidates)
    offer(code);
  offer(m_settings.value(kLastSourceKey).toString());
  offer(QStringLiteral("en"));
  for (const auto &model : m_modelStore->installed())
    offer(glate::offline::toGlateCode(
        model.from == glate::offline::kPivotLanguage ? model.to : model.from));

  setWorking(false);
  ui->src2->clear();
  auto *state = new tk::ui::EmptyState(
      QStringLiteral("languages"), tr("Which language is this?"),
      tr("The text is too short to tell. Choose one, or write a little more."));
  for (const QString &code : std::as_const(offered)) {
    QPushButton *choice = tk::ui::button(languageName(code));
    connect(choice, &QPushButton::clicked, this, [this, code] {
      setDetected(code);
      translate_clicked();
    });
    state->addAction(choice);
  }
  QPushButton *other = tk::ui::button(tr("Another..."), tk::ui::Kind::Flat);
  other->setToolTip(tr("Opens the list of languages under your text"));
  connect(other, &QPushButton::clicked, ui->lang1, &QComboBox::showPopup);
  state->addAction(other);
  ui->showState(state);
}

void MainWindow::askToDownload(const QStringList &codes, const QStringList &names) {
  setWorking(false);
  auto *sheet = new tk::ui::Sheet(
      tr("Download %1 to translate offline?").arg(QLocale().createSeparatedList(names)));
  const QString pair = tr("%1 to %2").arg(getLangName(getSourceLang()), getLangName(getTransLang()));
  sheet->body()->addWidget(new tk::ui::Paragraph(
      tr("%1 needs one download. After that the two work without internet.").arg(pair)));
  const tk::ui::FootButtons foot = sheet->setFoot(tr("Download"));
  tk::ui::setButtonIcon(foot.primary, QStringLiteral("download"));
  connect(foot.primary, &QPushButton::clicked, sheet, [this, sheet, codes] {
    sheet->finish(true);
    showOfflineLanguages(codes);
  });
  QPushButton *online = tk::ui::button(tr("Translate online"), tk::ui::Kind::Default);
  online->setToolTip(tr("This text only; offline mode stays on"));
  connect(online, &QPushButton::clicked, sheet, [this, sheet] {
    sheet->finish(true);
    m_onlineOnce = true;
    translate_clicked();
  });
  sheet->addFootLead(online);
  sheet->open(this);
}

void MainWindow::showOfflineLanguages(const QStringList &downloadCodes) {
  if (m_offlineDialog == nullptr) {
    QHash<QString, QString> names;
    for (int i = 0; i < m_langCode.size(); ++i)
      names.insert(m_langCode.at(i).trimmed(), m_langName.value(i).trimmed());
    m_offlineDialog =
        new OfflineModelsDialog(m_modelManager, m_modelStore, names, this);
  }
  if (downloadCodes.isEmpty()) {
    m_offlineDialog->show();
    m_offlineDialog->raise();
    m_offlineDialog->activateWindow();
  } else {
    m_offlineDialog->downloadLanguages(downloadCodes);
  }
}

void MainWindow::updateOfflineSummary() {
  qint64 bytes = 0;
  QStringList languages;
  for (const auto &model : m_modelStore->installed()) {
    bytes += model.size;
    for (const QString &side : {model.from, model.to}) {
      if (side != glate::offline::kPivotLanguage && !languages.contains(side))
        languages.append(side);
    }
  }
  const QString size = QLocale().formattedDataSize(bytes, 1);
  QString summary;
  if (languages.isEmpty())
    summary = tr("No languages downloaded");
  else if (languages.size() == 1)
    summary = tr("1 language, %1").arg(size);
  else
    summary = tr("%1 languages, %2").arg(languages.size()).arg(size);
  m_settingsWidget->setOfflineSummary(summary);
}

// ── App shell ───────────────────────────────────────────────────────────────

void MainWindow::initShell() {
  m_shell = new GlateShell(this, [this]() { return diagnosticsLines(); });
  buildMenus();
  auto *keys = new QShortcut(QKeySequence(Qt::Key_F1), this);
  keys->setContext(Qt::ApplicationShortcut);
  connect(keys, &QShortcut::activated, m_shell, &GlateShell::showShortcuts);

  connect(ui->src1, &QTextEdit::textChanged, this, [this]() { updateWelcomeCard(); });
  connect(ui->src2, &QTextEdit::textChanged, this, [this]() {
    if (ui->src2->document()->isEmpty()) {
      m_resultOffline = false;
      m_resultFallback = false;
    }
    updateOfflineCaption();
  });

  refreshMark();
  updateOfflineCaption();
  updateWelcomeCard();
}

QStringList MainWindow::diagnosticsLines() const {
  QStringList languages;
  if (m_modelStore != nullptr) {
    for (const auto &model : m_modelStore->installed()) {
      for (const QString &side : {model.from, model.to}) {
        if (side != glate::offline::kPivotLanguage && !languages.contains(side))
          languages.append(side);
      }
    }
  }
  languages.sort();
  const bool engine = glate::offline::TranslationEngine::isAvailable();
  return {
      QStringLiteral("Offline engine: %1, mode %2, %3 language(s)%4")
          .arg(engine ? QStringLiteral("available")
               : glate::offline::TranslationEngine::processorCanRunEngine()
                   ? QStringLiteral("not built")
                   : QStringLiteral("not supported by this processor"),
               offlineModeEnabled() ? QStringLiteral("on") : QStringLiteral("off"))
          .arg(languages.size())
          .arg(languages.isEmpty() ? QString()
                                   : QStringLiteral(" (%1)").arg(languages.join(", "))),
      QStringLiteral("UI language: %1, theme: %2")
          .arg(m_settings.value("ui_language", "system").toString(),
               m_settings.value("theme/mode", "system").toString()),
  };
}

void MainWindow::refreshMark() {
  // Not Offline once the licence is known to have lapsed: translating then asks to upgrade.
  const bool offline = offlineModeEnabled() && (!m_licenseKnown || m_hasPremiumAccess);
  ui->mark->setMode(offline        ? ModeMark::Mode::Offline
                    : m_noInternet ? ModeMark::Mode::NoInternet
                                   : ModeMark::Mode::Online);
  updateTranslateToolTip();
}

void MainWindow::buildMenus() {
  m_menu = new QMenu(this);
  const auto item = [this](QMenu *menu, const char *icon, const QString &name, auto &&run,
                           const QKeySequence &key = {}) {
    QAction *action = tk::ui::addMenuItem(menu, QLatin1String(icon), name, key);
    connect(action, &QAction::triggered, this, run);
    addAction(action); // so its key works while the menu is closed
    return action;
  };
  item(m_menu, "settings", tr("Settings"), [this] { openSettings(); },
       QKeySequence(Qt::CTRL | Qt::Key_Comma));
  item(m_menu, "laptop", tr("Offline languages..."), [this] { showOfflineLanguages(); });
  item(m_menu, "user", tr("Account"), [this] { openAccount(); });
  m_menu->addSeparator();
  item(m_menu, "sparkles", tr("Welcome tour"), [this] { showTour(); });
  item(m_menu, "keyboard", tr("Keyboard shortcuts"), [this] { m_shell->showShortcuts(); },
       QKeySequence(Qt::Key_F1));
  item(m_menu, "newspaper", tr("What's new"), [this] { m_shell->showWhatsNew(); });
  item(m_menu, "bug", tr("Report a problem"), [this] { m_shell->showBugReport(); });
  item(m_menu, "folder", tr("Open log folder"), [] { GlateShell::openLogFolder(); });
  item(m_menu, "heart", tr("Donate"), [] { GlateShell::openDonate(); });
  item(m_menu, "info", tr("About Glate"), [this] { m_shell->showAbout(); });
  item(m_menu, "layout-grid", tr("More apps from Ktechpit"), [this] { m_shell->showMoreApps(); });
  m_menu->addSeparator();
  item(m_menu, "power", tr("Quit"), [this] {
         m_forceQuit = true;
         close();
       }, QKeySequence(Qt::CTRL | Qt::Key_Q));

  // The mark at the top: where translations are made.
  auto *modes = new QMenu(this);
  auto *group = new QActionGroup(modes);
  QAction *online = item(modes, "globe", tr("Translate online"), [this] { setOfflineMode(false); });
  QAction *offline =
      item(modes, "laptop", tr("Translate offline"), [this] { setOfflineMode(true); });
  for (QAction *mode : {online, offline}) {
    mode->setCheckable(true);
    group->addAction(mode);
  }
  tk::ui::setProMark(offline, true);
  offline->setVisible(glate::offline::TranslationEngine::isAvailable());
  modes->addSeparator();
  item(modes, "languages", tr("Offline languages..."), [this] { showOfflineLanguages(); });
  connect(ui->mark, &QAbstractButton::clicked, this, [this, modes, online, offline] {
    (ui->mark->mode() == ModeMark::Mode::Offline ? offline : online)->setChecked(true);
    modes->popup(ui->mark->mapToGlobal(QPoint(0, ui->mark->height() + tk::ui::gap::tight())));
  });
}

void MainWindow::setOfflineMode(bool on) {
  if (on && m_licenseKnown &&
      !LicenseService::instance()->checkAccess(tr("Offline translation")))
    return;
  m_noInternet = false;
  m_settingsWidget->setOfflineModeChecked(on);
  Q_EMIT m_settingsWidget->offlineModeChanged(on);
}

void MainWindow::updateOfflineCaption() {
  const bool shown = m_resultOffline && !ui->src2->document()->isEmpty();
  ui->setCaption(!shown ? QString()
                 : m_resultFallback
                     ? tr("Google is limiting requests, so this was translated on this computer")
                     : tr("Translated on this computer"));
}

void MainWindow::updateWelcomeCard() {
  const bool wanted = ui->src1->document()->isEmpty() && ui->src2->document()->isEmpty() &&
                      m_settings.value(kTranslationCountKey, 0).toInt() < kWelcomeTranslations;
  if (wanted && m_welcome == nullptr) {
    m_welcome = welcomeState([this] { showTour(); });
    ui->showState(m_welcome);
  } else if (!wanted && m_welcome != nullptr && ui->state() == m_welcome) {
    ui->clearState();
  }
}


// ── Developer aid ───────────────────────────────────────────────────────────
//
//   GLATE_DEBUG_WINDOW_SIZE=WxH        size of the main window
//   GLATE_DEBUG_LANGS=from:to          glate codes, "auto" allowed for from
//   GLATE_DEBUG_TEXT=<text>            source text, translated once the window is up
//   GLATE_DEBUG_OFFLINE=0|1            offline mode on or off for this run
//   GLATE_DEBUG_OPEN=settings|history|linebyline|offline|share|about|account|
//                    whatsnew|bugreport|shortcuts|helpmenu|error|plans
//   GLATE_DEBUG_ABOUT_TAB=<n>            with OPEN=about, the tab to show
//   GLATE_DEBUG_GRAB=<png>[,<seconds>] saves the opened screen (or the main
//                                      window) after the delay, then quits

void MainWindow::debugRun() {
  const QString size = qEnvironmentVariable("GLATE_DEBUG_WINDOW_SIZE");
  if (size.contains('x'))
    resize(size.section('x', 0, 0).toInt(), size.section('x', 1, 1).toInt());

  if (qEnvironmentVariableIsSet("GLATE_DEBUG_OFFLINE")) {
    m_settingsWidget->setOfflineModeChecked(
        qEnvironmentVariable("GLATE_DEBUG_OFFLINE") == QStringLiteral("1"));
    refreshMark(); // setOfflineModeChecked() emits nothing
  }

  const QStringList langs = qEnvironmentVariable("GLATE_DEBUG_LANGS").split(':');
  if (langs.size() == 2) {
    const int from = langs.at(0) == QStringLiteral("auto")
                         ? 0
                         : int(m_langCode.indexOf(langs.at(0))) + 1;
    const int to = int(m_langCode.indexOf(langs.at(1)));
    if (from >= 0)
      ui->lang1->setCurrentIndex(from);
    if (to >= 0)
      ui->lang2->setCurrentIndex(to);
  }

  const QString text = qEnvironmentVariable("GLATE_DEBUG_TEXT");
  if (!text.isEmpty()) {
    ui->src1->setPlainText(text);
    QTimer::singleShot(500, this, [this]() { translate_clicked(); });
  }

  QWidget *target = this;
  const QString open = qEnvironmentVariable("GLATE_DEBUG_OPEN");
  if (open == QStringLiteral("settings"))
    target = m_settingsWidget;
  else if (open == QStringLiteral("history"))
    target = m_historyWidget;
  else if (open == QStringLiteral("linebyline"))
    target = m_lineByLine;
  else if (open == QStringLiteral("share"))
    target = m_share;
  else if (open == QStringLiteral("account"))
    target = m_accountDialog;
  if (!open.isEmpty()) {
    // After the translation has had time to land.
    QTimer::singleShot(3000, this, [this, open]() {
      if (open == QStringLiteral("settings"))
        openSettings();
      else if (open == QStringLiteral("history"))
        on_history_clicked();
      else if (open == QStringLiteral("linebyline"))
        on_lineByline_clicked();
      else if (open == QStringLiteral("share"))
        on_share_clicked();
      else if (open == QStringLiteral("about")) {
        m_shell->showAbout();
        if (auto *tabs = m_shell->aboutDialog()->findChild<QTabWidget *>(
                QStringLiteral("aboutTabs")))
          tabs->setCurrentIndex(
              qEnvironmentVariableIntValue("GLATE_DEBUG_ABOUT_TAB"));
      }
      else if (open == QStringLiteral("account"))
        openAccount();
      else if (open == QStringLiteral("plans")) {
        // The Plans window opens from Account and runs modally.
        openAccount();
        QTimer::singleShot(500, this, [this]() {
          QMetaObject::invokeMethod(m_accountDialog,
                                    "on_planCompareButton_clicked");
        });
      }
      else if (open == QStringLiteral("offline"))
        showOfflineLanguages();
      else if (open == QStringLiteral("whatsnew"))
        m_shell->showWhatsNew();
      else if (open == QStringLiteral("bugreport"))
        m_shell->showBugReport();
      else if (open == QStringLiteral("shortcuts"))
        m_shell->showShortcuts();
      else if (open == QStringLiteral("helpmenu"))
        on_menu_clicked();
      else if (open == QStringLiteral("error"))
        showRateLimitError(QStringLiteral("Error transferring translate.googleapis.com - "
                                          "server replied with status code 429"));
    });
  }

  if (qEnvironmentVariableIsSet("GLATE_DEBUG_GRAB")) {
    const QStringList spec = qEnvironmentVariable("GLATE_DEBUG_GRAB").split(',');
    const int delayMs = spec.size() > 1 ? spec.at(1).toInt() * 1000 : 6000;
    QTimer::singleShot(delayMs, this, [this, spec, open, target]() {
      QWidget *shot = target;
      if (open == QStringLiteral("offline"))
        shot = m_offlineDialog;
      else if (open == QStringLiteral("plans"))
        shot = QApplication::activeModalWidget();
      else if (open == QStringLiteral("about"))
        shot = m_shell->aboutDialog();
      else if (open == QStringLiteral("whatsnew"))
        shot = m_shell->whatsNewDialog();
      else if (open == QStringLiteral("bugreport"))
        shot = m_shell->bugReportDialog();
      else if (open == QStringLiteral("shortcuts"))
        shot = m_shell->shortcutsDialog();
      if (shot == nullptr)
        shot = this;
      if (open == QStringLiteral("helpmenu")) {
        // A popup is its own window: paint the main window with the menu on it.
        QPixmap canvas = grab();
        QPainter painter(&canvas);
        painter.drawPixmap(mapFromGlobal(m_menu->pos()), m_menu->grab());
        painter.end();
        canvas.save(spec.first());
        QApplication::quit();
        return;
      }
      // The top-level window, so a custom title bar comes along.
      shot->window()->grab().save(spec.first());
      QApplication::quit();
    });
  }
}
