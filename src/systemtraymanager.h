#ifndef SYSTEMTRAYMANAGER_H
#define SYSTEMTRAYMANAGER_H

#include <QIcon>
#include <QObject>
#include <QSystemTrayIcon>

#include <memory>

class QAction;
class QMenu;

// The icon in the tray and its menu (DOCS/mocks/menus.html).
class SystemTrayManager : public QObject {
  Q_OBJECT

public:
  explicit SystemTrayManager(QObject *parent = nullptr);
  ~SystemTrayManager() override;

  // The app's icon in every size it is drawn in, for the tray and the window.
  static QIcon appIcon();

  [[nodiscard]] bool isTrayAvailable() const;
  // The keys of Quick Translate, shown beside its item; empty when there are none.
  void setQuickKeys(const QString &keys);
  [[nodiscard]] QMenu *menu() const { return m_menu.get(); }

signals:
  void openRequested();
  // A press on the icon: shows the window, or hides it.
  void toggleRequested();
  void translateRequested();
  void settingsRequested();
  void quitRequested();

private:
  static QString quickName();
  std::unique_ptr<QMenu> m_menu;
  QSystemTrayIcon *m_icon = nullptr;
  QAction *m_translate = nullptr;
};

#endif // SYSTEMTRAYMANAGER_H
