// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#include "accountdialog.h"

#include "licenseservice.h"
#include "planscomparisiondialog.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

using namespace tk::ui;

AccountSheet::AccountSheet(AccountLicenseManager* manager, const Status& status, QWidget* parent)
    : Sheet(tr("Account"), parent)
    , m_manager(manager)
{
    setObjectName(QStringLiteral("accountSheet"));
    setWidthPx(520);

    // What this copy has.
    auto* top = new QHBoxLayout;
    top->setSpacing(gap::items());
    auto* picture = new QLabel(this);
    picture->setPixmap(QIcon(QStringLiteral(":/icons/app/icon-128.png")).pixmap(scaled(36), scaled(36)));
    top->addWidget(picture, 0, Qt::AlignTop);
    auto* words = new QVBoxLayout;
    words->setSpacing(0);
    m_plan = label(QString(), Role::BodyStrong, Tone::Text, this);
    m_about = new Paragraph;
    m_days = new ProgressLine;
    setRole(m_about, Role::Small);
    setTone(m_about, Tone::Muted);
    words->addWidget(m_plan);
    words->addWidget(m_about);
    words->addWidget(m_days);
    top->addLayout(words, 1);
    body()->addLayout(top);

    // The ID.
    auto* id = new QWidget(this);
    auto* column = new QVBoxLayout(id);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(gap::small());
    QLabel* name = label(tr("Account ID"), Role::Small, Tone::Muted, id);
    column->addWidget(name);
    auto* line = new QHBoxLayout;
    line->setSpacing(gap::related());
    auto* serial = new QLineEdit(m_manager->serial(), id);
    serial->setReadOnly(true);
    serial->setAccessibleName(tr("Account ID"));
    setRole(serial, Role::Mono);
    serial->setCursorPosition(0);
    name->setBuddy(serial);
    QPushButton* copy = button(tr("Copy"), Kind::Default, Size::Default, QStringLiteral("copy"));
    copy->setToolTip(tr("Copy the Account ID"));
    connect(copy, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(m_manager->serial());
        showToast(window(), tr("Account ID copied"));
    });
    line->addWidget(serial, 1);
    line->addWidget(copy);
    column->addLayout(line);
    m_check = new Paragraph;
    setRole(m_check, Role::Small);
    setTone(m_check, Tone::Muted);
    column->addWidget(m_check);
    body()->addWidget(id);

    const FootButtons foot = setFoot(tr("Choose a plan"));
    setButtonIcon(foot.primary, QStringLiteral("external-link"));
    foot.cancel->setText(tr("Close"));
    connect(foot.primary, &QPushButton::clicked, this, [this] { openCheckout(m_manager); });
    QPushButton* purchases = button(tr("Manage purchases"), Kind::Link);
    purchases->setToolTip(tr("Opens your purchases on ktechpit.com"));
    connect(purchases, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl(m_manager->config().selfServicePortalUrl)); });
    addFootLead(purchases);

    const auto follow = [this](const QString& href) {
        if (href == QLatin1String("plans"))
            (new PlansSheet(m_manager))->openOver(this);
        else
            m_manager->checkPurchase(m_manager->serial(), /*force=*/true);
    };
    connect(m_about, &QLabel::linkActivated, this, follow);
    connect(m_check, &QLabel::linkActivated, this, follow);
    connect(m_manager, &AccountLicenseManager::licenseCheckInProgressChanged, this,
            &AccountSheet::setChecking);
    connect(m_manager, &AccountLicenseManager::licenseStatusUpdated, this, &AccountSheet::show);
    show(status);
}

void AccountSheet::show(const Status& status)
{
    m_status = status;
    const bool lifetime = status.licenseType.trimmed().compare(QLatin1String("lifetime"), Qt::CaseInsensitive) == 0;
    const QLocale locale;
    const auto day = [&locale](qint64 seconds) {
        const QDate date = QDateTime::fromSecsSinceEpoch(seconds).date();
        return locale.toString(date, date.year() == QDate::currentDate().year()
                                         ? QStringLiteral("d MMMM")
                                         : QStringLiteral("d MMMM yyyy"));
    };
    const bool trial = status.evaluationActive && !status.active;
    const int left = std::max(0, status.evaluationDaysRemaining);
    QString plan;
    QString about;
    if (status.active) {
        const bool ends = !lifetime && status.expiryTimestamp > 0;
        plan = lifetime ? tr("Pro, Forever") : ends ? tr("Pro until %1").arg(day(status.expiryTimestamp)) : tr("Pro");
        about = lifetime ? tr("Thank you. Every Pro feature is yours, in every update.")
                         : tr("Thank you. Every Pro feature is yours.");
    } else if (trial) {
        plan = left == 1 ? tr("Pro trial: 1 day left") : tr("Pro trial: %1 days left").arg(left);
        about = tr("Everything in Pro is yours to use until %1. After that Glate stays free for online "
                   "translation.")
                    .arg(day(status.evaluationEndTimestamp));
    } else {
        plan = tr("Free");
        about = tr("Online translation, history and %1 readings aloud a day.")
                    .arg(LicenseService::kFreeTierDailyTtsLimit);
    }
    m_plan->setText(plan);
    m_about->setRichParagraph(about.toHtmlEscaped() + QLatin1Char(' ') +
                              inlineLink(QStringLiteral("plans"), tr("See what Pro adds")) + QLatin1Char('.'));

    const int days = std::max(1, int(m_manager->config().evaluationDurationSecs / 86400));
    m_days->setVisible(trial);
    m_days->setFraction(std::min(1.0, double(left) / days));
    m_days->setToolTip(tr("%1 of %2 days left").arg(left).arg(days));

    // Nothing to buy for who has it for good.
    const bool canBuy = !status.active || !lifetime;
    primaryButton()->setVisible(canBuy);
    setChecking(false);
}

QString AccountSheet::lastCheck() const
{
    const qint64 then = m_manager->storeValue(QStringLiteral("license/last_check_utc"), 0).toLongLong();
    if (then <= 0)
        return tr("Not checked with Ktechpit yet.");
    const qint64 minutes = (QDateTime::currentSecsSinceEpoch() - then) / 60;
    if (minutes < 1)
        return tr("Checked with Ktechpit just now.");
    if (minutes < 60)
        return minutes == 1 ? tr("Checked with Ktechpit a minute ago.")
                            : tr("Checked with Ktechpit %1 minutes ago.").arg(minutes);
    if (minutes < 24 * 60)
        return minutes < 120 ? tr("Checked with Ktechpit an hour ago.")
                             : tr("Checked with Ktechpit %1 hours ago.").arg(minutes / 60);
    return tr("Checked with Ktechpit on %1.")
        .arg(QLocale().toString(QDateTime::fromSecsSinceEpoch(then).date(), QLocale::LongFormat));
}

void AccountSheet::setChecking(bool checking)
{
    QString text = tr("The checkout asks for it, and it is how a purchase finds this copy of Glate.") + QLatin1Char(' ');
    if (checking) {
        text += tr("Checking with Ktechpit...");
    } else {
        text += lastCheck() + QLatin1Char(' ');
        if (m_status.fromNetworkError && m_status.active)
            text += tr("Pro keeps working.") + QLatin1Char(' ');
        if (!m_status.active)
            text += tr("Bought already?") + QLatin1Char(' ');
    }
    QString html = text.toHtmlEscaped();
    if (!checking)
        html += inlineLink(QStringLiteral("check"), tr("Check again")) + QLatin1Char('.');
    m_check->setRichParagraph(html);

    const bool failed = !checking && m_status.fromNetworkError;
    setFootLine(State::Error, !failed ? QString()
                                      : tr("Could not reach Ktechpit."));
}
