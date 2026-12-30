// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#pragma once

#include "AccountLicenseManager.h"

#include <tk/ui/overlays.h>

class QLabel;

namespace tk::ui {
class Paragraph;
class ProgressLine;
} // namespace tk::ui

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
    // "Checked with Ktechpit 2 minutes ago."
    [[nodiscard]] QString lastCheck() const;

    AccountLicenseManager* m_manager;
    Status m_status;
    QLabel* m_plan;
    tk::ui::Paragraph* m_about;
    tk::ui::ProgressLine* m_days;
    tk::ui::Paragraph* m_check;
};
