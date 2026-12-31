// SPDX-FileCopyrightText: 2026 Keshav Bhatt (Ktechpit)
// SPDX-License-Identifier: LicenseRef-Ktechpit-Licensing-Module

#include "planscomparisiondialog.h"

#include "AccountLicenseManager.h"

#include <tk/ui/ui.h>

#include <QDesktopServices>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

using namespace tk::ui;

void openCheckout(const AccountLicenseManager* manager)
{
    QDesktopServices::openUrl(QUrl(manager->config().checkoutUrlTemplate.arg(manager->serial())));
    emit LicenseService::instance()->checkoutOpened();
}

// ---- Ktechpit Pass ----

QString passWords(bool owned)
{
    const QString see = inlineLink(QStringLiteral("see"), PlansSheet::tr("See the Pass"));
    if (owned) {
        return QStringLiteral("<b>%1</b> %2")
            .arg(PlansSheet::tr("Use other Ktechpit apps too?").toHtmlEscaped(),
                 PlansSheet::tr("Ktechpit Pass unlocks every one of them in one purchase. %1.").toHtmlEscaped().arg(see));
    }
    return QStringLiteral("<b>%1</b> %2")
        .arg(PlansSheet::tr("Or, if you use other Ktechpit apps too:").toHtmlEscaped(),
             PlansSheet::tr("Ktechpit Pass unlocks every one of them in one purchase, Glate included. %1. Have it "
                            "already? %2.")
                 .toHtmlEscaped()
                 .arg(see, inlineLink(QStringLiteral("add"), PlansSheet::tr("Add Glate to it"))));
}

Paragraph* passLine(const AccountLicenseManager* manager, QVBoxLayout* column, QWidget* parent)
{
    auto* part = new QWidget(parent);
    auto* rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setSpacing(gap::items());
    rows->addWidget(hairline(part));
    auto* words = new Paragraph({}, part);
    words->setObjectName(QStringLiteral("passLine"));
    setRole(words, Role::Small);
    setTone(words, Tone::Muted);
    words->setRichParagraph(passWords(false));
    QObject::connect(words, &QLabel::linkActivated, part, [manager](const QString& href) {
        const QString page = href == QLatin1String("see")
                                 ? QStringLiteral("checkout.php?slug=ktechpit-pass&source=in_app_glate&accountId=%1")
                                 : QStringLiteral("user/ktechpit_pass.php?app=glate&acc_id=%1");
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://ktechpit.com/USS/public/") + page.arg(manager->serial())));
        emit LicenseService::instance()->checkoutOpened();
    });
    rows->addWidget(words);
    column->addWidget(part);
    return words;
}

// ---- What Pro adds ----

PlansSheet::PlansSheet(AccountLicenseManager* manager, QWidget* parent)
    : Sheet(tr("What Pro adds"), parent)
{
    setObjectName(QStringLiteral("plansSheet"));
    setWidthPx(560);
    body()->addWidget(new Paragraph(tr("Glate stays free for online translation. Pro adds offline "
                                       "translation and the extras below, with one purchase.")));

    auto* table = new QWidget(this);
    auto* grid = new QGridLayout(table);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(gap::groups());
    grid->setVerticalSpacing(gap::related());
    grid->setColumnStretch(0, 1);
    grid->setColumnMinimumWidth(1, scaled(70));
    grid->setColumnMinimumWidth(2, scaled(70));
    grid->addWidget(label(tr("What you get"), Role::Small, Tone::Muted, table), 0, 0);
    grid->addWidget(label(tr("Free"), Role::Small, Tone::Muted, table), 0, 1, Qt::AlignRight);
    grid->addWidget(label(tr("Pro"), Role::Small, Tone::Muted, table), 0, 2, Qt::AlignRight);

    const QString yes = QStringLiteral("+");
    const QString no;
    const struct
    {
        QString name;
        QString free;
        QString pro;
    } kRows[] = {
        {tr("Online translation, 100+ languages"), yes, yes},
        {tr("Quick Translate from any app"), yes, yes},
        {tr("History and line by line"), yes, yes},
        {tr("Send by email, save as text"), yes, yes},
        {tr("Read aloud"), tr("%1 a day").arg(LicenseService::kFreeTierDailyTtsLimit), tr("Unlimited")},
        {tr("Offline translation"), no, yes},
        {tr("Export as audio"), no, yes},
        {tr("Create a link"), no, yes},
    };
    int line = 1;
    for (const auto& row : kRows) {
        grid->addWidget(hairline(table), line++, 0, 1, 3);
        grid->addWidget(label(row.name, Role::Body, Tone::Text, table), line, 0);
        int column = 1;
        for (const QString& value : {row.free, row.pro}) {
            QWidget* cell = nullptr;
            if (value == yes) {
                cell = new Icon(QStringLiteral("check"), Tone::Text, size::icon(), table);
                cell->setToolTip(tr("Included"));
                cell->setAccessibleName(tr("Included"));
            } else {
                cell = label(value.isEmpty() ? QStringLiteral("-") : value, Role::Body,
                             value.isEmpty() ? Tone::Muted : Tone::Text, table);
                if (value.isEmpty()) {
                    cell->setToolTip(tr("Not included"));
                    cell->setAccessibleName(tr("Not included"));
                }
            }
            grid->addWidget(cell, line, column++, Qt::AlignRight | Qt::AlignVCenter);
        }
        ++line;
    }
    body()->addWidget(table);

    if (manager->hasPremiumAccess() && !manager->isEvaluationActive()) {
        setCloseFoot();
        return;
    }
    passLine(manager, body(), this);
    const FootButtons foot = setFoot(tr("Choose a plan"));
    setButtonIcon(foot.primary, QStringLiteral("external-link"));
    foot.cancel->setText(tr("Close"));
    connect(foot.primary, &QPushButton::clicked, this, [manager] { openCheckout(manager); });
}

// ---- The question ----

namespace {

struct Words
{
    QString title;
    QString text;
};

Words wordsFor(LicenseService::Feature feature)
{
    using Feature = LicenseService::Feature;
    switch (feature) {
    case Feature::Offline:
        return {ProQuestion::tr("Translate offline with Pro"),
                ProQuestion::tr("Pro translates on this computer, without internet, also while Google "
                                "limits requests.")};
    case Feature::Audio:
        return {ProQuestion::tr("Export as audio with Pro"),
                ProQuestion::tr("Pro saves the text read aloud as an MP3, WAV, FLAC or M4A file.")};
    case Feature::Link:
        return {ProQuestion::tr("Create a link with Pro"),
                ProQuestion::tr("Pro puts the text on the web and gives you a link to send.")};
    case Feature::ReadAloud:
        break;
    }
    return {ProQuestion::tr("Read more aloud with Pro"),
            ProQuestion::tr("Free reads %1 texts a day, and today's %1 are used. Pro reads as many as "
                            "you like.")
                .arg(LicenseService::kFreeTierDailyTtsLimit)};
}

} // namespace

QString ProQuestion::freeWay(LicenseService::Feature feature)
{
    switch (feature) {
    case LicenseService::Feature::Offline:
        return tr("Translate online");
    case LicenseService::Feature::Audio:
        return tr("Save as text");
    case LicenseService::Feature::Link:
    case LicenseService::Feature::ReadAloud:
        break;
    }
    return {};
}

ProQuestion::ProQuestion(LicenseService::Feature feature, AccountLicenseManager* manager, QWidget* parent)
    : Sheet(wordsFor(feature).title, parent)
    , m_manager(manager)
{
    setObjectName(QStringLiteral("proQuestion"));
    setWidthPx(480);
    body()->addWidget(new Paragraph(wordsFor(feature).text));
    auto* more = new Paragraph;
    setRole(more, Role::Small);
    setTone(more, Tone::Muted);
    more->setRichParagraph(
        tr("Online translation, Quick Translate, history and line by line stay free. %1. Bought "
           "already? %2.")
            .arg(inlineLink(QStringLiteral("plans"), tr("What Pro adds")),
                 inlineLink(QStringLiteral("check"), tr("Check again"))));
    connect(more, &QLabel::linkActivated, this, [this](const QString& href) {
        if (href == QLatin1String("plans")) {
            (new PlansSheet(m_manager))->openOver(this);
        } else {
            checkAgain();
        }
    });
    body()->addWidget(more);

    const FootButtons foot = setFoot(tr("Choose a plan"));
    setButtonIcon(foot.primary, QStringLiteral("external-link"));
    connect(foot.primary, &QPushButton::clicked, this, [this] { openCheckout(m_manager); });
    if (const QString words = freeWay(feature); !words.isEmpty()) {
        QPushButton* way = button(words);
        connect(way, &QPushButton::clicked, this, [this] {
            finish(true);
            emit freeWayChosen();
        });
        addFootLead(way);
    }

    connect(m_manager, &AccountLicenseManager::licenseStatusUpdated, this,
            [this](const AccountLicenseManager::LicenseStatus& status) {
                if (status.hasPaidAccess) {
                    QWidget* host = window();
                    finish(true);
                    showToast(host, tr("Pro is on. Thank you."));
                } else if (m_checking) {
                    m_checking = false;
                    setFootLine(status.fromNetworkError ? State::Error : State::Note,
                                status.fromNetworkError ? tr("Could not reach Ktechpit.")
                                                        : tr("No purchase found."));
                }
            });
}

void ProQuestion::checkAgain()
{
    if (m_checking)
        return;
    m_checking = true;
    setFootLine(State::Busy, tr("Checking..."));
    m_manager->checkPurchase(m_manager->serial(), /*force=*/true);
}
