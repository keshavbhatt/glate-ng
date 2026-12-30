#include "settings.h"

#include "TranslationEngine.h"
#include "licenseservice.h"
#include "voices.h"

#include <tk/ui/ui.h>

#include <WindowChrome.h>

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using glate::shortcut::GlobalShortcut;
using namespace tk::ui;
namespace voices = glate::voices;

namespace {

constexpr auto kKeyCsd = "appearance/csd";     // bool
constexpr auto kKeyUiLanguage = "ui_language"; // system | locale code
constexpr auto kKeyQuick = "quicktrans";
constexpr auto kKeyQuickKeys = "quicktrans_shortcut";
constexpr auto kKeyTray = "closeToTray";

// A setting's name and what it does at the left, its controls at the right.
QWidget *settingRow(const QString &title, const QString &note, const QList<QWidget *> &controls,
                    QLabel **noteOut = nullptr) {
  auto *row = new QWidget;
  auto *across = new QHBoxLayout(row);
  across->setContentsMargins(0, 0, 0, 0);
  across->setSpacing(gap::related());
  auto *words = new QVBoxLayout;
  words->setSpacing(gap::tight());
  QLabel *name = label(title, Role::Body, Tone::Text, row);
  name->setWordWrap(true);
  words->addWidget(name);
  if (!note.isEmpty() || noteOut != nullptr) {
    QLabel *second = label(note, Role::Small, Tone::Muted, row);
    second->setWordWrap(true);
    second->setVisible(!note.isEmpty());
    words->addWidget(second);
    if (noteOut != nullptr)
      *noteOut = second;
  }
  across->addLayout(words, 1);
  for (QWidget *control : controls) {
    if (qobject_cast<QComboBox *>(control) != nullptr)
      control->setAccessibleName(title);
    across->addWidget(control, 0, Qt::AlignVCenter);
  }
  return row;
}

// In a long menu: typing the first letters of an entry goes to it, as in a drop-down.
class TypeToFind : public QObject {
public:
  explicit TypeToFind(QMenu *menu) : QObject(menu), m_menu(menu) {}

protected:
  bool eventFilter(QObject *watched, QEvent *event) override {
    if (event->type() == QEvent::KeyPress) {
      const QString typed = static_cast<QKeyEvent *>(event)->text();
      if (!typed.isEmpty() && typed.at(0).isPrint()) {
        if (!m_last.isValid() || m_last.elapsed() > QApplication::keyboardInputInterval() * 2)
          m_typed.clear();
        m_last.start();
        m_typed += typed;
        for (QAction *action : m_menu->actions()) {
          if (action->text().startsWith(m_typed, Qt::CaseInsensitive)) {
            m_menu->setActiveAction(action);
            break;
          }
        }
        return true;
      }
    }
    return QObject::eventFilter(watched, event);
  }

private:
  QMenu *m_menu;
  QString m_typed;
  QElapsedTimer m_last;
};

void clearLayout(QLayout *layout) {
  while (QLayoutItem *item = layout->takeAt(0)) {
    if (QWidget *widget = item->widget()) {
      widget->hide();
      widget->deleteLater(); // a button in it may be the one pressed
    }
    delete item;
  }
}

// The kit's drop-down without a label of its own: the row names it.
QComboBox *combo(int width) {
  auto *field = Field::combo(QString());
  QComboBox *box = field->comboBox();
  box->setParent(nullptr);
  field->deleteLater();
  box->setFixedWidth(scaled(width));
  return box;
}
} // namespace

Settings::Settings(GlobalShortcut *shortcut, QObject *parent)
    : QObject(parent), m_shortcut(shortcut), m_startedTitleBar(ownTitleBar()),
      m_startedLanguage(uiLanguage()) {
  voices::migrate();
  // Quick Translate: on by default, Ctrl+Shift+Space.
  QKeySequence keys(m_settings.value(kKeyQuickKeys).toString());
  if (keys.isEmpty())
    keys = QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space);
  m_shortcut->setKeys(keys);
  m_shortcut->setEnabled(m_settings.value(kKeyQuick, true).toBool());
  connect(m_shortcut, &GlobalShortcut::stateChanged, this, &Settings::fillKeys);
}

Settings::~Settings() = default;

SettingsSheet *Settings::sheet() const { return m_sheet; }

void Settings::open(QWidget *window, Page page, Sheet *over) {
  if (m_sheet != nullptr) {
    m_sheet->setCurrentPage(page);
    return;
  }
  m_sheet = new SettingsSheet;
  m_sheet->setObjectName(QStringLiteral("settingsSheet"));
  buildTranslation(m_sheet->addPage(QStringLiteral("languages"), tr("Translation")));
  buildQuickTranslate(m_sheet->addPage(QStringLiteral("keyboard"), tr("Quick Translate")));
  buildAppearance(m_sheet->addAppearancePage());
  buildGeneral(m_sheet->addPage(QStringLiteral("settings"), tr("General")));
  showRestartNotes();
  m_sheet->setCurrentPage(page);
  if (over != nullptr)
    m_sheet->openOver(over);
  else
    m_sheet->open(window);
}

// ── Translation ─────────────────────────────────────────────────────────────

void Settings::buildTranslation(SettingsPage *page) {
  using glate::offline::TranslationEngine;
  const bool available = TranslationEngine::isAvailable();
  const bool oldProcessor = !TranslationEngine::processorCanRunEngine();
  if (available || oldProcessor) {
    SettingsSection *section = page->addSection(tr("Offline"));
    m_offline = section->addSwitch(
        tr("Translate offline"),
        oldProcessor
            ? tr("This computer's processor is too old for offline translation. It needs SSE4.1.")
            : tr("On this computer, with the languages you downloaded."));
    m_offline->setProMark(!oldProcessor && LicenseService::instance()->showsProLabel());
    m_offline->setChecked(available && m_settings.value(kKeyOfflineMode, false).toBool());
    m_offline->setEnabled(available);
    connect(m_offline, &QAbstractButton::toggled, this, [this](bool on) {
      if (on && !LicenseService::instance()->checkAccess(LicenseService::Feature::Offline)) {
        setOfflineModeChecked(false);
        return;
      }
      m_settings.setValue(kKeyOfflineMode, on);
      emit offlineModeChanged(on);
    });
    if (available) {
      QPushButton *manage = button(tr("Manage..."));
      manage->setToolTip(tr("Download and remove languages"));
      connect(manage, &QPushButton::clicked, this, &Settings::offlineLanguagesRequested);
      QLabel *summary = nullptr;
      const QString title = tr("Offline languages");
      section->addRow(settingRow(title, m_offlineSummaryText, {manage}, &summary),
                      title + tr(" download remove models"));
      m_offlineSummary = summary;
    }
  }

  SettingsSection *section = page->addSection(tr("Reading voices"));
  m_voices = new QWidget;
  auto *column = new QVBoxLayout(m_voices);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(gap::items());
  section->addRow(m_voices, tr("every language voice read aloud speech female male accent"));
  fillVoices();
}

void Settings::fillVoices() {
  if (m_voices == nullptr)
    return;
  auto *column = static_cast<QVBoxLayout *>(m_voices->layout());
  clearLayout(column);

  const auto choice = [this](const QString &language, const QString &now, auto store) {
    QComboBox *box = combo(170);
    for (const voices::Voice &voice : voices::offered(language)) {
      box->addItem(voice.name, voice.id);
      if (voice.id == now)
        box->setCurrentIndex(box->count() - 1);
    }
    connect(box, &QComboBox::activated, this, [box, store] { store(box->currentData().toString()); });
    return box;
  };

  const QString every = tr("Every language");
  column->addWidget(settingRow(every, tr("Reads each text in its own language."),
                               {choice({}, voices::everyLanguage(), &voices::setEveryLanguage)}));

  const auto byName = [this](const QString &a, const QString &b) {
    return m_names.value(a, a).localeAwareCompare(m_names.value(b, b)) < 0;
  };
  QStringList own = voices::chosen();
  std::sort(own.begin(), own.end(), byName);
  for (const QString &language : std::as_const(own)) {
    const QString name = m_names.value(language, language);
    QToolButton *drop =
        iconButton(QStringLiteral("x"), tr("%1: read with the voice for every language").arg(name));
    connect(drop, &QToolButton::clicked, this, [this, language] {
      voices::clearVoice(language);
      fillVoices();
    });
    QComboBox *box =
        choice(language, voices::voiceFor(language).id,
               [language](const QString &id) { voices::setVoice(language, id); });
    column->addWidget(settingRow(name, {}, {box, drop}));
  }

  QPushButton *add = button(tr("Add a language..."), Kind::Default, Size::Small,
                            QStringLiteral("plus"));
  add->setToolTip(tr("Choose another voice for one language"));
  connect(add, &QPushButton::clicked, this, [this, add, own, byName] {
    auto *menu = new QMenu(add);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    QStringList left = voices::languages();
    left.removeIf([this, &own](const QString &code) {
      return own.contains(code) || !m_names.contains(code);
    });
    std::sort(left.begin(), left.end(), byName);
    for (const QString &language : std::as_const(left))
      connect(menu->addAction(m_names.value(language)), &QAction::triggered, this,
              [this, language] {
                // Another one than the voice it has now, or there was no need to add it.
                voices::setVoice(language, voices::everyLanguage() == QLatin1String("male")
                                               ? QStringLiteral("female")
                                               : QStringLiteral("male"));
                fillVoices();
              });
    menu->installEventFilter(new TypeToFind(menu));
    menu->popup(add->mapToGlobal(QPoint(0, add->height() + gap::tight())));
  });
  column->addWidget(add, 0, Qt::AlignLeading);
}

// ── Quick Translate ─────────────────────────────────────────────────────────

void Settings::buildQuickTranslate(SettingsPage *page) {
  SettingsSection *section = page->addSection(tr("From any app"));
  Switch *quick = section->addSwitch(tr("Translate the selected text"),
                                     tr("Select text anywhere, then press the keys."));
  quick->setChecked(m_settings.value(kKeyQuick, true).toBool());
  connect(quick, &QAbstractButton::toggled, this, [this](bool on) {
    m_settings.setValue(kKeyQuick, on);
    m_shortcut->setEnabled(on);
    fillKeys();
  });
  m_keys = new QWidget;
  auto *column = new QVBoxLayout(m_keys);
  column->setContentsMargins(0, 0, 0, 0);
  section->addRow(m_keys, tr("keys shortcut hotkey keyboard global"));
  fillKeys();
}

void Settings::fillKeys() {
  if (m_keys == nullptr)
    return;
  auto *column = static_cast<QVBoxLayout *>(m_keys->layout());
  clearLayout(column);
  const bool on = m_settings.value(kKeyQuick, true).toBool();
  m_keys->setVisible(on);
  if (!on)
    return;

  const bool portal = m_shortcut->method() == GlobalShortcut::Method::Portal;
  const QString keys = tr("Keys");
  const auto choose = [this](const QString &words, Kind kind, bool desktop) {
    QPushButton *made = button(words, kind);
    if (desktop)
      made->setToolTip(tr("Opens the desktop's own shortcut settings"));
    else
      made->setToolTip(tr("Then press the new keys"));
    connect(made, &QPushButton::clicked, this, [this, desktop] {
      if (desktop)
        m_shortcut->configure();
      else
        recordKeys();
    });
    return made;
  };
  switch (m_shortcut->state()) {
  case GlobalShortcut::State::Off:
  case GlobalShortcut::State::Checking:
    column->addWidget(settingRow(keys, tr("Asking your desktop for the shortcut..."), {}));
    break;
  case GlobalShortcut::State::Active: {
    QList<QWidget *> controls{keyCaps(m_shortcut->trigger())};
    if (!portal || m_shortcut->canConfigure())
      controls << choose(tr("Change..."), Kind::Default, portal);
    column->addWidget(
        settingRow(keys, portal ? tr("Your desktop manages these keys.") : QString(), controls));
    break;
  }
  case GlobalShortcut::State::Taken:
    column->addWidget(settingRow(
        keys,
        tr("Another app uses %1. Choose other keys.").arg(keyText(m_shortcut->keys())),
        {badge(tr("Taken"), BadgeKind::Warning), choose(tr("Choose keys..."), Kind::Primary, false)}));
    break;
  case GlobalShortcut::State::NoKey: {
    QList<QWidget *> controls{badge(tr("No key"), BadgeKind::Warning)};
    if (m_shortcut->canConfigure())
      controls << choose(tr("Choose keys..."), Kind::Primary, true);
    column->addWidget(settingRow(keys,
                                 m_shortcut->canConfigure()
                                     ? tr("Your desktop asks you to choose the keys.")
                                     : tr("Choose the keys in your desktop's shortcut settings."),
                                 controls));
    break;
  }
  case GlobalShortcut::State::Declined: {
    QPushButton *again = button(tr("Try again"));
    connect(again, &QPushButton::clicked, m_shortcut, &GlobalShortcut::retry);
    column->addWidget(settingRow(keys, tr("The desktop did not allow the shortcut."),
                                 {badge(tr("Not allowed"), BadgeKind::Warning), again}));
    break;
  }
  case GlobalShortcut::State::Unavailable: {
    const QString image = qEnvironmentVariable("APPIMAGE");
    const QString command =
        qEnvironmentVariableIsSet("FLATPAK_ID")
            ? QStringLiteral("flatpak run com.ktechpit.glate --quick-translate")
        : !image.isEmpty() ? QStringLiteral("\"%1\" --quick-translate").arg(image)
                           : QStringLiteral("glate --quick-translate");
    column->addWidget(settingRow(keys,
                                 tr("This desktop does not let apps add shortcuts. Add one in its "
                                    "keyboard settings that runs this command:"),
                                 {}));
    auto *line = new QWidget;
    auto *across = new QHBoxLayout(line);
    across->setContentsMargins(0, 0, 0, 0);
    across->setSpacing(gap::related());
    auto *text = new QLineEdit(command, line);
    text->setReadOnly(true);
    text->setAccessibleName(tr("The command"));
    QPushButton *copy = button(tr("Copy"), Kind::Default, Size::Default, QStringLiteral("copy"));
    copy->setToolTip(tr("Copy the command"));
    connect(copy, &QPushButton::clicked, this, [this, command] {
      QApplication::clipboard()->setText(command);
      if (m_sheet != nullptr)
        showToast(m_sheet->window(), tr("Command copied"));
    });
    across->addWidget(text, 1);
    across->addWidget(copy);
    column->addWidget(line);
    break;
  }
  }
}

// The app holds the keys itself (X11, Windows): the next ones pressed are the new ones.
void Settings::recordKeys() {
  auto *column = static_cast<QVBoxLayout *>(m_keys->layout());
  clearLayout(column);
  auto *edit = new QKeySequenceEdit;
  edit->setMaximumSequenceLength(1);
  edit->setAccessibleName(tr("New keys"));
  edit->setFixedWidth(scaled(170));
  if (auto *field = edit->findChild<QLineEdit *>())
    field->setPlaceholderText(tr("Press the new keys"));
  QPushButton *cancel = button(tr("Cancel"));
  connect(cancel, &QPushButton::clicked, this, &Settings::fillKeys);
  connect(edit, &QKeySequenceEdit::editingFinished, this, [this, edit] {
    if (!edit->keySequence().isEmpty())
      setKeys(edit->keySequence());
    fillKeys();
  });
  column->addWidget(settingRow(tr("Keys"), tr("Hold Ctrl, Alt or Shift with another key."),
                               {edit, cancel}));
  edit->setFocus();
}

void Settings::setKeys(const QKeySequence &keys) {
  m_settings.setValue(kKeyQuickKeys, keys);
  m_shortcut->setKeys(keys);
}

// ── Appearance and General ──────────────────────────────────────────────────

bool Settings::ownTitleBar() const {
  return m_settings.value(kKeyCsd, WindowChrome::defaultEnabled()).toBool();
}

QString Settings::uiLanguage() const {
  return m_settings.value(kKeyUiLanguage, QStringLiteral("system")).toString();
}

void Settings::buildAppearance(SettingsPage *page) {
  m_titleBarNote = new NoteBox(State::Note, tr("The title bar changes when Glate starts again."),
                               tr("Restart now"));
  connect(m_titleBarNote, &NoteBox::actionTriggered, this, &Settings::restartRequested);
  page->setTop(m_titleBarNote);
  Switch *own = page->addSection(tr("Window"))
                    ->addSwitch(tr("Use Glate's own title bar"), tr("Applies after a restart."));
  own->setChecked(ownTitleBar());
  connect(own, &QAbstractButton::toggled, this, [this](bool on) {
    m_settings.setValue(kKeyCsd, on);
    showRestartNotes();
  });
}

void Settings::buildGeneral(SettingsPage *page) {
  m_languageNote = new NoteBox(State::Note, tr("The language changes when Glate starts again."),
                               tr("Restart now"));
  connect(m_languageNote, &NoteBox::actionTriggered, this, &Settings::restartRequested);
  page->setTop(m_languageNote);

  QComboBox *languages = combo(200);
  languages->addItem(tr("Same as the desktop"), QStringLiteral("system"));
  languages->addItem(QStringLiteral("English"), QStringLiteral("en_IN"));
  languages->addItem(QStringLiteral("Deutsch"), QStringLiteral("de_DE"));
  languages->addItem(QStringLiteral("Français"), QStringLiteral("fr_FR"));
  languages->addItem(QStringLiteral("Português (Brasil)"), QStringLiteral("pt_BR"));
  languages->addItem(QStringLiteral("Italiano"), QStringLiteral("it_IT"));
  languages->setCurrentIndex(std::max(0, languages->findData(uiLanguage())));
  connect(languages, &QComboBox::activated, this, [this, languages] {
    m_settings.setValue(kKeyUiLanguage, languages->currentData());
    showRestartNotes();
  });
  const QString title = tr("Glate's language");
  page->addSection(tr("Language"))
      ->addRow(settingRow(title, tr("Applies after a restart."), {languages}), title);

  Switch *tray =
      page->addSection(tr("Background"))
          ->addSwitch(tr("Keep running in the tray when the window is closed"),
                      m_trayAvailable
                          ? tr("Quick Translate works only while Glate runs.")
                          : tr("This desktop shows no tray icons. On GNOME, the AppIndicator "
                               "extension adds them."));
  tray->setEnabled(m_trayAvailable);
  tray->setChecked(closeToTrayEnabled());
  connect(tray, &QAbstractButton::toggled, this,
          [this](bool on) { m_settings.setValue(kKeyTray, on); });
}

void Settings::showRestartNotes() {
  if (m_titleBarNote != nullptr)
    m_titleBarNote->setVisible(ownTitleBar() != m_startedTitleBar);
  if (m_languageNote != nullptr)
    m_languageNote->setVisible(uiLanguage() != m_startedLanguage);
}

bool Settings::closeToTrayEnabled() const {
  return m_trayAvailable && m_settings.value(kKeyTray, true).toBool();
}

// ── Offline, from MainWindow ────────────────────────────────────────────────

void Settings::setOfflineSummary(const QString &summary) {
  m_offlineSummaryText = summary;
  if (m_offlineSummary != nullptr) {
    m_offlineSummary->setText(summary);
    m_offlineSummary->setVisible(!summary.isEmpty());
  }
}

void Settings::setOfflineModeChecked(bool checked) {
  m_settings.setValue(kKeyOfflineMode, checked);
  if (m_offline != nullptr) {
    const QSignalBlocker block(m_offline);
    m_offline->setChecked(checked);
  }
}
