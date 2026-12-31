#include "systemtraymanager.h"

#include "quicksource.h"

#include <tk/ui/overlays.h>

#include <QAction>
#include <QApplication>
#include <QMenu>

QString SystemTrayManager::quickName() {
  return glate::kTranslatesCopied ? tr("Translate the copied text")
                                  : tr("Translate the selected text");
}

SystemTrayManager::SystemTrayManager(QObject *parent)
    : QObject(parent), m_menu(std::make_unique<QMenu>()) {
  using namespace tk::ui;
  // The desktop draws this menu itself: no headings or widgets, they come out as empty rows.
  const auto item = [this](const char *icon, const QString &name, auto signal) {
    QAction *action = addMenuItem(m_menu.get(), QLatin1String(icon), name);
    connect(action, &QAction::triggered, this, signal);
    return action;
  };
  item("languages", tr("Open Glate"), &SystemTrayManager::openRequested);
  m_translate = item("keyboard", quickName(),
                     &SystemTrayManager::translateRequested);
  m_menu->addSeparator();
  item("settings", tr("Settings"), &SystemTrayManager::settingsRequested);
  m_menu->addSeparator();
  item("power", tr("Quit Glate"), &SystemTrayManager::quitRequested);

  if (!QSystemTrayIcon::isSystemTrayAvailable())
    return;
  m_icon = new QSystemTrayIcon(appIcon(), this);
  m_icon->setToolTip(QApplication::applicationName());
  m_icon->setContextMenu(m_menu.get());
  connect(m_icon, &QSystemTrayIcon::activated, this,
          [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger)
              emit toggleRequested();
          });
  m_icon->show();
}

SystemTrayManager::~SystemTrayManager() {
  delete m_icon; // before its menu
}

QIcon SystemTrayManager::appIcon() {
  QIcon icon;
  for (const int size : {16, 24, 32, 48, 64, 128, 256})
    icon.addFile(QStringLiteral(":/icons/app/icon-%1.png").arg(size), QSize(size, size));
  return icon;
}

bool SystemTrayManager::isTrayAvailable() const {
  return m_icon != nullptr && QSystemTrayIcon::isSystemTrayAvailable();
}

void SystemTrayManager::setQuickKeys(const QString &keys) {
  // Shown only: the keys belong to the desktop or to the global grab, not to this menu.
  const QString name = quickName();
  m_translate->setText(keys.isEmpty() ? name : name + QLatin1Char('\t') + keys);
}
