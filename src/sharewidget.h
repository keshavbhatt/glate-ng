#ifndef SHARE_H
#define SHARE_H

#include <tk/ui/overlays.h>

#include <QPointer>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;
class QPlainTextEdit;

namespace tk::ui {
class ListRow;
} // namespace tk::ui

// Share or export (DOCS/mocks/share.html): the text, which can be changed first, and the ways to
// send or keep it. Each way says under its own name what came of it.
class Share : public tk::ui::Sheet {
  Q_OBJECT

public:
  // `langCode`: the language of the text, for reading it aloud.
  Share(const QString &text, const QString &langCode, QWidget *parent = nullptr);
  ~Share() override;

  // A file name from the first words of `text`, without its extension.
  [[nodiscard]] static QString fileNameFor(const QString &text);
  void saveText();

private:
  void sendMail();
  void createLink();
  void showLink();
  void showSaved();
  [[nodiscard]] QString text() const;
  // Puts a fresh row in the place of `*slot`.
  void settle(tk::ui::ListRow *row, bool keyboard);
  tk::ui::ListRow *renew(tk::ui::ListRow **slot, const QString &icon, const QString &title);

  QPlainTextEdit *m_text;
  QString m_langCode;
  QWidget *m_rows;
  tk::ui::ListRow *m_mail = nullptr;
  tk::ui::ListRow *m_link = nullptr;
  tk::ui::ListRow *m_audio = nullptr;
  tk::ui::ListRow *m_file = nullptr;
  QNetworkAccessManager *m_network;
  QPointer<QNetworkReply> m_upload;
  QString m_linkUrl;
  bool m_linkPartial = false;
  QString m_linkError;
  QString m_savedPath;
  QString m_saveError;
};

#endif // SHARE_H
