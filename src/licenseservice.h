// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#pragma once

#include <QObject>

class AccountLicenseManager;

/**
 * @brief Application-wide gate for the features of Pro.
 *
 * Any class asks LicenseService::instance()->checkAccess(Feature::Audio) without knowing about
 * AccountLicenseManager or MainWindow. MainWindow keeps hasPaidAccess() in step through
 * setHasPaidAccess() and answers proNeeded() with the question (ProQuestion).
 */
class LicenseService : public QObject
{
    Q_OBJECT
public:
    enum class Feature {
        Offline,   ///< translate on this computer
        Audio,     ///< export as audio
        Link,      ///< create a link
        ReadAloud, ///< more readings than a day allows for free
    };
    Q_ENUM(Feature)

    /// Returns the application-wide singleton, creating it on first call.
    static LicenseService *instance();

    /// True when the feature may be used. Otherwise proNeeded() is sent and it returns false.
    bool checkAccess(Feature feature);

    /// Counts one reading aloud. Free allows kFreeTierDailyTtsLimit a day; past that proNeeded()
    /// is sent and it returns false.
    bool checkTtsAccess();

    static constexpr int kFreeTierDailyTtsLimit = 20;

    void setHasPaidAccess(bool hasPaidAccess)
    {
        m_hasPaidAccess = hasPaidAccess;
        m_known = true;
    }
    [[nodiscard]] bool hasPaidAccess() const { return m_hasPaidAccess; }
    /// Whether features of Pro carry their label: only on Free, never in the trial, once Pro is
    /// bought, or before the answer is known.
    [[nodiscard]] bool showsProLabel() const { return m_known && !m_hasPaidAccess; }
    /// Where the readings of the day are counted, instead of plain QSettings.
    void setAccountManager(AccountLicenseManager *manager) { m_accountManager = manager; }

signals:
    void proNeeded(LicenseService::Feature feature);
    /// A checkout was opened in the browser. MainWindow shows Account and asks Ktechpit about the
    /// purchase when the user comes back.
    void checkoutOpened();

private:
    explicit LicenseService(QObject *parent = nullptr);

    [[nodiscard]] int ttsPlaysToday() const;
    void incrementTtsPlays() const;

    bool m_hasPaidAccess = false;
    bool m_known = false;
    AccountLicenseManager *m_accountManager = nullptr;
};
