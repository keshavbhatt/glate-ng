// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#pragma once

#include "AccountLicenseManager.h"

#include <tk/ui/overlays.h>

class QLabel;

namespace tk::ui {
class Paragraph;
class StatusLine;
} // namespace tk::ui

// Where this copy of Glate stands.
enum class Standing {
    Trial,
    Free,
    Forever,
    Until,    // a plan for a time
    EndsSoon, // its last two weeks
    Ended,    // Free again after a plan
};
Standing standingOf(const AccountLicenseManager::LicenseStatus& status);

// The word at the right of Account in the main menu. Empty in the trial: nothing outside Account
// says that it ends.
QString standingWord(const AccountLicenseManager::LicenseStatus& status);

// What is said once over the texts: the trial has ended, a plan ends within a week or has ended.
struct Ending
{
    QString event; // names it, so that it is said once; empty when there is nothing to say
    QString lead;
    QString words;
    bool ofTrial = false;
};
Ending endingOf(const AccountLicenseManager::LicenseStatus& status);

// How much time is left, as a line that runs out.
class TimeLeft : public QWidget
{
    Q_OBJECT

public:
    explicit TimeLeft(QWidget* parent = nullptr);
    // 0 to 1, and the same in words.
    void setLeft(double fraction, const QString& words);
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    double m_fraction = 0;
};

// Account (DOCS/mocks/account.html): what this copy of Glate has, the ID a purchase finds it by,
// and the way to buy or to manage purchases.
class AccountSheet : public tk::ui::Sheet
{
    Q_OBJECT

public:
    using Status = AccountLicenseManager::LicenseStatus;

    AccountSheet(AccountLicenseManager* manager, const Status& status, QWidget* parent = nullptr);

private:
    void show(const Status& status);
    void setChecking(bool checking);
    void follow(const QString& href);
    // "Checked with Ktechpit 2 minutes ago."
    [[nodiscard]] QString lastCheck() const;

    AccountLicenseManager* m_manager;
    Status m_status;
    QLabel* m_plan;
    tk::ui::Paragraph* m_about;
    TimeLeft* m_days;
    tk::ui::Paragraph* m_check;
    tk::ui::StatusLine* m_failed;
    tk::ui::Paragraph* m_pass;
};
