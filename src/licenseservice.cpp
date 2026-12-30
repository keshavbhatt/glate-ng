// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#include "licenseservice.h"
#include "AccountLicenseManager.h"

#include <QCoreApplication>
#include <QDate>
#include <QSettings>

LicenseService::LicenseService(QObject *parent) : QObject(parent) {}

LicenseService *LicenseService::instance()
{
    static auto *service = new LicenseService(qApp);
    return service;
}

bool LicenseService::checkAccess(Feature feature)
{
    if (m_hasPaidAccess)
        return true;
    emit proNeeded(feature);
    return false;
}

// ── TTS daily-limit gate ──────────────────────────────────────────────────────

// Keys are prefixed with "license/" so AccountLicenseStore treats them as
// sensitive and stores them XOR-encrypted with obfuscated key names.
static const QString kTtsDateKey  = QStringLiteral("license/tts_free/date");
static const QString kTtsPlaysKey = QStringLiteral("license/tts_free/plays");

int LicenseService::ttsPlaysToday() const
{
    const QString today = QDate::currentDate().toString(Qt::ISODate);

    if (m_accountManager) {
        if (m_accountManager->storeValue(kTtsDateKey).toString() != today)
            return 0;
        return m_accountManager->storeValue(kTtsPlaysKey, 0).toInt();
    }

    // Fallback (should not happen in normal operation)
    QSettings s;
    if (s.value(kTtsDateKey).toString() != today)
        return 0;
    return s.value(kTtsPlaysKey, 0).toInt();
}

void LicenseService::incrementTtsPlays() const {
    const QString today = QDate::currentDate().toString(Qt::ISODate);

    if (m_accountManager) {
        if (m_accountManager->storeValue(kTtsDateKey).toString() != today) {
            m_accountManager->setStoreValue(kTtsDateKey,  today);
            m_accountManager->setStoreValue(kTtsPlaysKey, 1);
        } else {
            m_accountManager->setStoreValue(
                kTtsPlaysKey,
                m_accountManager->storeValue(kTtsPlaysKey, 0).toInt() + 1);
        }
        return;
    }

    // Fallback
    QSettings s;
    if (s.value(kTtsDateKey).toString() != today) {
        s.setValue(kTtsDateKey,  today);
        s.setValue(kTtsPlaysKey, 1);
    } else {
        s.setValue(kTtsPlaysKey, s.value(kTtsPlaysKey, 0).toInt() + 1);
    }
}

bool LicenseService::checkTtsAccess()
{
    if (m_hasPaidAccess)
        return true;
    if (ttsPlaysToday() < kFreeTierDailyTtsLimit) {
        incrementTtsPlays();
        return true;
    }
    emit proNeeded(Feature::ReadAloud);
    return false;
}
