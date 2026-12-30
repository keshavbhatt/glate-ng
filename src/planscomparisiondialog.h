// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#pragma once

#include "licenseservice.h"

#include <tk/ui/overlays.h>

class AccountLicenseManager;

// What Pro adds (DOCS/mocks/account.html): the free features and the paid ones side by side.
class PlansSheet : public tk::ui::Sheet
{
    Q_OBJECT

public:
    explicit PlansSheet(AccountLicenseManager* manager, QWidget* parent = nullptr);
};

// Asked where a feature of Pro is used without it: what it does, what stays free, and the way on.
class ProQuestion : public tk::ui::Sheet
{
    Q_OBJECT

public:
    ProQuestion(LicenseService::Feature feature, AccountLicenseManager* manager, QWidget* parent = nullptr);

    // The free way to the same end ("Translate online"), when there is one.
    static QString freeWay(LicenseService::Feature feature);

signals:
    void freeWayChosen();

private:
    void checkAgain();

    AccountLicenseManager* m_manager;
    bool m_checking = false;
};

// Opens the checkout in the browser, for this copy of Glate.
void openCheckout(const AccountLicenseManager* manager);
