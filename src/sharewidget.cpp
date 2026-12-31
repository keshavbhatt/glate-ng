#include "sharewidget.h"

#include "Mail.h"
#include "audioexportdialog.h"
#include "licenseservice.h"
#include "listsheet.h"
#include "textheight.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

using namespace tk::ui;

Share::Share(const QString &text, const QString &langCode, QWidget *parent)
    : Sheet(tr("Share or export"), parent), m_langCode(langCode), m_rows(new QWidget(this)),
      m_network(new QNetworkAccessManager(this)) {
  setObjectName(QStringLiteral("shareSheet"));
  setWidthPx(520);
  Field *field = Field::area(tr("Text to share"));
  field->setHelp(tr("You can change it here before you share it."));
  m_text = field->textArea();
  m_text->setPlainText(text);
  glate::makeHeightAdjustable(m_text);
  body()->addWidget(field);

  QVBoxLayout *rows = listColumn(m_rows);
  body()->addWidget(m_rows);

  m_mail = new ListRow(tr("Send by email"), m_rows);
  m_mail->setLeadingIcon(QStringLiteral("mail"));
  m_mail->setNote(tr("Opens your mail app with the text in it."));
  m_mail->setClickable(true);
  m_mail->addAction(new Icon(QStringLiteral("chevron-right"), Tone::Muted, size::icon()));
  connect(m_mail, &ListRow::clicked, this, &Share::sendMail);
  rows->addWidget(m_mail);
  m_link = new ListRow(QString(), m_rows);
  rows->addWidget(m_link);
  m_audio = new ListRow(tr("Export as audio..."), m_rows);
  m_audio->setLeadingIcon(QStringLiteral("audio-lines"));
  if (LicenseService::instance()->showsProLabel())
    m_audio->setTitleMark(proMark());
  m_audio->setNote(tr("An MP3, WAV, FLAC or M4A file of the text read aloud."));
  m_audio->setClickable(true);
  m_audio->addAction(new Icon(QStringLiteral("chevron-right"), Tone::Muted, size::icon()));
  connect(m_audio, &ListRow::clicked, this, [this] {
    if (LicenseService::instance()->checkAccess(LicenseService::Feature::Audio))
      (new AudioExportDialog(this->text(), m_langCode))->openOver(this);
  });
  rows->addWidget(m_audio);
  m_file = new ListRow(QString(), m_rows);
  rows->addWidget(m_file);
  showLink();
  showSaved();

  // An empty text has nothing to share.
  const auto offer = [this] { m_rows->setEnabled(!this->text().trimmed().isEmpty()); };
  connect(m_text, &QPlainTextEdit::textChanged, this, offer);
  offer();
  setCloseFoot();
}

Share::~Share() {
  if (m_upload != nullptr) {
    m_upload->disconnect(this);
    m_upload->abort();
  }
}

QString Share::text() const { return m_text->toPlainText(); }

QString Share::fileNameFor(const QString &text) {
  static const QRegularExpression kUnsafe(QStringLiteral("[/\\\\:*?\"<>|.\\x00-\\x1f]+"));
  constexpr int kLongest = 32;
  QString name = text.simplified().remove(kUnsafe);
  if (name.size() > kLongest) {
    name.truncate(kLongest);
    if (name.contains(QLatin1Char(' ')))
      name.truncate(name.lastIndexOf(QLatin1Char(' '))); // whole words
  }
  name = name.trimmed();
  return name.isEmpty() ? tr("Translation") : name;
}

// After a row was replaced: the keyboard goes on from where it was.
void Share::settle(ListRow *row, bool keyboard) {
  keepRowOrder(m_rows->layout(), m_text);
  if (keyboard)
    giveKeyboard(row);
}

ListRow *Share::renew(ListRow **slot, const QString &icon, const QString &title) {
  auto *row = new ListRow(title, m_rows);
  row->setLeadingIcon(icon);
  delete m_rows->layout()->replaceWidget(*slot, row);
  (*slot)->hide();
  (*slot)->deleteLater(); // it may be the one that was pressed
  *slot = row;
  return row;
}

void Share::sendMail() {
  if (glate::shell::composeMail({}, {}, text()))
    m_mail->setNote(tr("Opened in your mail app."), State::Success);
  else
    m_mail->setNote(tr("No mail app opened."), State::Error);
}

// ── A link on paste.rs ──────────────────────────────────────────────────────

void Share::createLink() {
  if (!LicenseService::instance()->checkAccess(LicenseService::Feature::Link))
    return;
  m_linkUrl.clear();
  m_linkError.clear();
  m_linkPartial = false;

  QNetworkRequest request(QUrl(QStringLiteral("https://paste.rs")));
  request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                       QNetworkRequest::NoLessSafeRedirectPolicy);
  request.setHeader(QNetworkRequest::ContentTypeHeader,
                    QStringLiteral("text/plain; charset=utf-8"));
  request.setRawHeader("Accept", "text/plain");
  request.setTransferTimeout(15000);
  QByteArray payload = text().toUtf8();
  if (!payload.endsWith('\n'))
    payload.append('\n');

  QNetworkReply *reply = m_network->post(request, payload);
  m_upload = reply;
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    reply->deleteLater();
    m_upload = nullptr;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QString answer = QString::fromUtf8(reply->readAll()).trimmed();
    if ((status == 201 || status == 206) && answer.startsWith(QLatin1String("https://"))) {
      m_linkUrl = answer;
      m_linkPartial = status == 206;
      QApplication::clipboard()->setText(m_linkUrl);
    } else if (reply->error() != QNetworkReply::OperationCanceledError) {
      m_linkError = status == 0 ? tr("Could not reach paste.rs. Check your internet connection.")
                                : tr("paste.rs did not take the text (error %1).").arg(status);
    }
    showLink();
  });
  showLink();
}

void Share::showLink() {
  const bool keyboard = hasKeyboard(m_link);
  const auto small = [](const QString &words) {
    return button(words, Kind::Default, Size::Small);
  };
  if (m_upload != nullptr) {
    ListRow *row = renew(&m_link, QStringLiteral("link"), tr("Create a link"));
    row->setBusy(tr("Uploading to paste.rs..."));
    QPushButton *cancel = small(tr("Cancel"));
    connect(cancel, &QPushButton::clicked, m_upload, &QNetworkReply::abort);
    row->addAction(cancel);
  } else if (!m_linkUrl.isEmpty()) {
    ListRow *row = renew(&m_link, QStringLiteral("link"), m_linkUrl);
    if (m_linkPartial)
      row->setNote(tr("Link copied. The text was too long: only its beginning is there."),
                   State::Warning, true);
    else
      row->setNote(tr("Link copied. Anyone who has it can read the text."), State::Success);
    QPushButton *copy = small(tr("Copy"));
    connect(copy, &QPushButton::clicked, this, [this] {
      QApplication::clipboard()->setText(m_linkUrl);
      showToast(window(), tr("Link copied"));
    });
    row->addAction(copy);
    QPushButton *open = small(tr("Open"));
    connect(open, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl(m_linkUrl)); });
    row->addAction(open);
  } else if (!m_linkError.isEmpty()) {
    ListRow *row = renew(&m_link, QStringLiteral("link"), tr("Create a link"));
    row->setNote(m_linkError, State::Error, true);
    QPushButton *again = small(tr("Try again"));
    connect(again, &QPushButton::clicked, this, &Share::createLink);
    row->addAction(again);
  } else {
    ListRow *row = renew(&m_link, QStringLiteral("link"), tr("Create a link"));
    if (LicenseService::instance()->showsProLabel())
      row->setTitleMark(proMark());
    row->setNote(tr("Puts the text on paste.rs, where anyone with the link can read it."));
    row->setClickable(true);
    row->addAction(new Icon(QStringLiteral("chevron-right"), Tone::Muted, size::icon()));
    connect(row, &ListRow::clicked, this, &Share::createLink);
  }
  settle(m_link, keyboard);
}

// ── A text file ─────────────────────────────────────────────────────────────

void Share::saveText() {
  QSettings settings;
  const QString folder =
      settings.value(QStringLiteral("sharePath"),
                     QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
          .toString();
  const QString path = QFileDialog::getSaveFileName(
      this, tr("Save as text"), QDir(folder).filePath(fileNameFor(text()) + QStringLiteral(".txt")),
      tr("Text files (*.txt)"));
  if (path.isEmpty())
    return;
  QSaveFile file(path);
  m_savedPath.clear();
  m_saveError.clear();
  if (file.open(QIODevice::WriteOnly) && file.write(text().toUtf8()) >= 0 && file.commit()) {
    m_savedPath = QFileInfo(path).absoluteFilePath();
    settings.setValue(QStringLiteral("sharePath"), QFileInfo(path).absolutePath());
  } else {
    m_saveError = tr("Could not save it: %1.").arg(file.errorString());
  }
  showSaved();
}

void Share::showSaved() {
  const QFileInfo saved(m_savedPath);
  const bool keyboard = hasKeyboard(m_file);
  ListRow *row = renew(&m_file, QStringLiteral("file-text"),
                       m_savedPath.isEmpty() ? tr("Save as text...")
                                             : tr("Saved as %1").arg(saved.fileName()));
  if (!m_savedPath.isEmpty()) {
    row->setNote(tr("In %1.").arg(saved.dir().dirName()), State::Success);
    QPushButton *show = button(tr("Show in folder"), Kind::Default, Size::Small);
    connect(show, &QPushButton::clicked, this, [folder = saved.absolutePath()] {
      QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
    });
    row->addAction(show);
    settle(row, keyboard);
    return;
  }
  if (m_saveError.isEmpty())
    row->setNote(tr("A plain text file."));
  else
    row->setNote(m_saveError, State::Error, true);
  row->setClickable(true);
  row->addAction(new Icon(QStringLiteral("chevron-right"), Tone::Muted, size::icon()));
  connect(row, &ListRow::clicked, this, &Share::saveText);
  settle(row, keyboard);
}
