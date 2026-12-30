#pragma once

#include <QObject>
#include <QStringList>

#include <functional>

class QWidget;

// The sheets every app has, filled for Glate: About, credits, What's new, Report a problem,
// Keyboard shortcuts and More apps. MainWindow owns one.
class GlateShell : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(GlateShell)

public:
    // appLines: extra diagnostics lines (offline engine state, theme), asked
    // for each time diagnostics are shown, so they are current.
    GlateShell(QWidget* window, std::function<QStringList()> appLines);
    ~GlateShell() override = default;

    [[nodiscard]] static QString logDirectory();
    [[nodiscard]] static QString logFilePath();
    [[nodiscard]] QString diagnostics() const;

    void showAbout();
    void showCredits();
    void showWhatsNew();
    void showBugReport(const QString& description = {});
    void showShortcuts();
    void showMoreApps();
    static void openLogFolder();
    static void openDonate();
    // Opens What's new once after an update (never on a first install).
    void showWhatsNewIfUpdated();

private:
    QWidget* m_window;
    std::function<QStringList()> m_appLines;
    QString m_reportDraft; // typed and not sent yet, kept until Glate quits
};
