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
#include <QPainter>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cstdlib>

using namespace tk::ui;

namespace {

constexpr qint64 kDay = 24LL * 60 * 60;
constexpr int kSoonDays = 14; // Account says that a plan ends soon
constexpr int kNoteDays = 7;  // and the main window says it once
constexpr int kNewsDays = 30; // what ended longer ago is no news
// The server tells when a plan ends, not when it began: the time left is shown against a year.
constexpr double kDaysInYear = 365.0;

int daysUntil(qint64 end)
{
    const qint64 left = end - QDateTime::currentSecsSinceEpoch();
    return int(std::max<qint64>(0, (left + kDay - 1) / kDay));
}

bool endedLately(qint64 end)
{
    const qint64 since = QDateTime::currentSecsSinceEpoch() - end;
    return end > 0 && since >= 0 && since <= kNewsDays * kDay;
}

QString dayOf(qint64 seconds)
{
    const QDate date = QDateTime::fromSecsSinceEpoch(seconds).date();
    // The year only where it could be another one.
    const bool near = std::abs(QDate::currentDate().daysTo(date)) < 180;
    return QLocale().toString(date, near ? QStringLiteral("d MMMM") : QStringLiteral("d MMMM yyyy"));
}

QString freeHas()
{
    return AccountSheet::tr("online translation, history and %1 readings aloud a day")
        .arg(LicenseService::kFreeTierDailyTtsLimit);
}

} // namespace

Standing standingOf(const AccountLicenseManager::LicenseStatus& status)
{
    if (status.active) {
        if (status.licenseType.contains(QLatin1String("lifetime"), Qt::CaseInsensitive) || status.expiryTimestamp <= 0)
            return Standing::Forever;
        // Past its end the last answer is old: Pro stays on until Ktechpit is asked again.
        const int left = daysUntil(status.expiryTimestamp);
        return left > 0 && left <= kSoonDays ? Standing::EndsSoon : Standing::Until;
    }
    if (status.evaluationActive)
        return Standing::Trial;
    const bool ended = status.expiryTimestamp > 0 && status.expiryTimestamp <= QDateTime::currentSecsSinceEpoch();
    return ended ? Standing::Ended : Standing::Free;
}

QString standingWord(const AccountLicenseManager::LicenseStatus& status)
{
    switch (standingOf(status)) {
    case Standing::Trial:
        return {};
    case Standing::Forever:
        return AccountSheet::tr("Forever");
    case Standing::Until:
    case Standing::EndsSoon:
        return AccountSheet::tr("Until %1").arg(QLocale().toString(
            QDateTime::fromSecsSinceEpoch(status.expiryTimestamp).date(), QStringLiteral("d MMM yyyy")));
    case Standing::Free:
    case Standing::Ended:
        break;
    }
    return AccountSheet::tr("Free");
}

Ending endingOf(const AccountLicenseManager::LicenseStatus& status)
{
    const auto day = [](qint64 seconds) {
        return QDateTime::fromSecsSinceEpoch(seconds).date().toString(Qt::ISODate);
    };
    switch (standingOf(status)) {
    case Standing::EndsSoon:
        if (daysUntil(status.expiryTimestamp) > kNoteDays)
            return {};
        return {.event = QStringLiteral("plan-ends-") + day(status.expiryTimestamp),
                .lead = AccountSheet::tr("Your Pro plan ends on %1.").arg(dayOf(status.expiryTimestamp)),
                .words = AccountSheet::tr("Choose a plan to add more time; it starts when this one ends.")};
    case Standing::Ended:
        if (!endedLately(status.expiryTimestamp))
            return {};
        return {.event = QStringLiteral("plan-ended-") + day(status.expiryTimestamp),
                .lead = AccountSheet::tr("Your Pro plan ended on %1.").arg(dayOf(status.expiryTimestamp)),
                .words = AccountSheet::tr("Glate is Free again: %1.").arg(freeHas())};
    case Standing::Free:
        if (!endedLately(status.evaluationEndTimestamp))
            return {};
        return {.event = QStringLiteral("trial-ended"),
                .lead = AccountSheet::tr("Your Pro trial has ended."),
                .words = AccountSheet::tr("Glate stays free with %1.").arg(freeHas()),
                .ofTrial = true};
    case Standing::Trial:
    case Standing::Forever:
    case Standing::Until:
        break;
    }
    return {};
}

// ---- The line of time ----

TimeLeft::TimeLeft(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void TimeLeft::setLeft(double fraction, const QString& words)
{
    m_fraction = std::clamp(fraction, 0.0, 1.0);
    setToolTip(words);
    setAccessibleName(words);
    update();
}

QSize TimeLeft::sizeHint() const
{
    return {scaled(120), scaled(4)};
}

void TimeLeft::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const double round = height() / 2.0;
    painter.setBrush(tokens().track);
    painter.drawRoundedRect(QRectF(rect()), round, round);
    if (m_fraction <= 0)
        return;
    painter.setBrush(tokens().accentStrong);
    const double wide = std::max<double>(height(), width() * m_fraction);
    painter.drawRoundedRect(QRectF(layoutDirection() == Qt::RightToLeft ? width() - wide : 0, 0, wide, height()), round,
                            round);
}

// ---- Account ----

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
    m_days = new TimeLeft;
    setRole(m_about, Role::Small);
    setTone(m_about, Tone::Muted);
    words->addWidget(m_plan);
    words->addWidget(m_about);
    words->addSpacing(gap::related());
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
    m_failed = statusLine(State::Error, QString(), {}, id);
    column->addWidget(m_failed);
    body()->addWidget(id);

    m_pass = passLine(m_manager, body(), this);

    const FootButtons foot = setFoot(tr("Choose a plan"));
    setButtonIcon(foot.primary, QStringLiteral("external-link"));
    foot.cancel->setText(tr("Close"));
    connect(foot.primary, &QPushButton::clicked, this, [this] { openCheckout(m_manager); });
    QPushButton* purchases = button(tr("Manage purchases"), Kind::Link);
    purchases->setToolTip(tr("Opens your purchases on ktechpit.com"));
    connect(purchases, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl(m_manager->config().selfServicePortalUrl)); });
    addFootLead(purchases);

    connect(m_about, &QLabel::linkActivated, this, &AccountSheet::follow);
    connect(m_check, &QLabel::linkActivated, this, &AccountSheet::follow);
    connect(m_manager, &AccountLicenseManager::licenseCheckInProgressChanged, this,
            &AccountSheet::setChecking);
    connect(m_manager, &AccountLicenseManager::licenseStatusUpdated, this, &AccountSheet::show);
    show(status);
}

void AccountSheet::follow(const QString& href)
{
    if (href == QLatin1String("plans"))
        (new PlansSheet(m_manager))->openOver(this);
    else
        m_manager->checkPurchase(m_manager->serial(), /*force=*/true);
}

void AccountSheet::show(const Status& status)
{
    m_status = status;
    const Standing standing = standingOf(status);
    const int planDays = daysUntil(status.expiryTimestamp);
    QString plan;
    QString about;
    QString left;
    double fraction = -1;
    switch (standing) {
    case Standing::Trial: {
        const int days = std::max(0, status.evaluationDaysRemaining);
        const int all = std::max(1, int(m_manager->config().evaluationDurationSecs / kDay));
        plan = days == 1 ? tr("Pro trial: 1 day left") : tr("Pro trial: %1 days left").arg(days);
        about = tr("Everything in Pro is yours to use until %1. After that Glate stays free with %2.")
                    .arg(dayOf(status.evaluationEndTimestamp), freeHas());
        fraction = double(days) / all;
        left = tr("%1 of %2 days left").arg(days).arg(all);
        break;
    }
    case Standing::Free:
        plan = tr("Free");
        about = tr("Online translation, history and %1 readings aloud a day.")
                    .arg(LicenseService::kFreeTierDailyTtsLimit);
        break;
    case Standing::Forever:
        plan = tr("Pro, Forever");
        about = tr("Thank you. Every Pro feature is yours, in every update.");
        break;
    case Standing::Until:
        plan = tr("Pro, until %1")
                   .arg(QLocale().toString(QDateTime::fromSecsSinceEpoch(status.expiryTimestamp).date(),
                                           QStringLiteral("d MMMM yyyy")));
        about = tr("Thank you. Every Pro feature is yours until then. Choose a plan again before it ends "
                   "to add more time.");
        break;
    case Standing::EndsSoon:
        plan = planDays == 1 ? tr("Pro ends in 1 day") : tr("Pro ends in %1 days").arg(planDays);
        about = tr("Your plan runs until %1. After that Glate goes back to Free: %2. Choose a plan to add "
                   "more time; it starts when this one ends.")
                    .arg(dayOf(status.expiryTimestamp), freeHas());
        break;
    case Standing::Ended:
        plan = tr("Your Pro plan ended on %1").arg(dayOf(status.expiryTimestamp));
        about = tr("Glate is Free again: %1. Your history and downloaded languages are all still here; "
                   "choose a plan to switch Pro back on.")
                    .arg(freeHas());
        break;
    }
    const bool timed = standing == Standing::Until || standing == Standing::EndsSoon;
    if (timed) {
        fraction = planDays / kDaysInYear;
        left = planDays == 1 ? tr("1 day left") : tr("%1 days left").arg(planDays);
    }
    const bool forGood = standing == Standing::Forever;
    m_plan->setText(plan);
    QString html = about.toHtmlEscaped();
    if (!forGood)
        html += QLatin1Char(' ') + inlineLink(QStringLiteral("plans"), tr("See what Pro adds").replace(QLatin1Char(' '), QChar::Nbsp)) + QLatin1Char('.');
    m_about->setRichParagraph(html);

    m_days->setVisible(fraction >= 0);
    m_days->setLeft(fraction, left);

    m_pass->setRichParagraph(passWords(forGood));
    // Nothing to buy for who has it for good.
    primaryButton()->setVisible(!forGood);
    primaryButton()->setText(timed ? tr("Add more time") : tr("Choose a plan"));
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
        if (!m_status.active)
            text += tr("Bought already?") + QLatin1Char(' ');
    }
    QString html = text.toHtmlEscaped();
    if (!checking)
        html += inlineLink(QStringLiteral("check"), tr("Check again")) + QLatin1Char('.');
    m_check->setRichParagraph(html);

    const bool failed = !checking && m_status.fromNetworkError;
    m_failed->setVisible(failed);
    if (failed)
        m_failed->setText(m_status.active ? tr("Could not reach Ktechpit. Pro keeps working.")
                                          : tr("Could not reach Ktechpit."));
}
