#pragma once

#include <tk/ui/text.h>

#include <QList>
#include <QPushButton>
#include <QToolButton>
#include <QWidget>

#include <functional>

class QComboBox;
class QHBoxLayout;
class QLabel;
class QSplitter;
class QStackedWidget;
class QTextEdit;
class QVBoxLayout;

namespace tk::ui {
class EmptyState;
class NoteBox;
class StatusLine;
} // namespace tk::ui

// Where translations are made, said at the top of the window. A click opens the choice.
class ModeMark : public QPushButton {
  Q_OBJECT

public:
  enum class Mode { Online, Offline, NoInternet };

  explicit ModeMark(QWidget *parent = nullptr);
  void setMode(Mode mode);
  [[nodiscard]] Mode mode() const { return m_mode; }
  // The icon alone; the word moves to the tooltip.
  void setFolded(bool folded);
  [[nodiscard]] QSize sizeHint() const override;
  [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  Mode m_mode = Mode::Online;
  bool m_folded = false;
};

// The main window's content (DOCS/mocks/main.html): the bar with the languages, and the two texts,
// each a pane with its own tools at the foot. It only shows; MainWindow connects and fills it.
class MainView : public QWidget {
  Q_OBJECT

public:
  explicit MainView(QWidget *parent = nullptr);

  // The bar
  QPushButton *history = nullptr;
  QPushButton *lineByline = nullptr;
  QComboBox *lang1 = nullptr;
  QToolButton *switch_lang = nullptr;
  QComboBox *lang2 = nullptr;
  ModeMark *mark = nullptr;
  QToolButton *menu = nullptr;
  // The text
  QTextEdit *src1 = nullptr;
  QLabel *counter = nullptr;
  QToolButton *paste = nullptr;
  QToolButton *clear = nullptr;
  QToolButton *play1 = nullptr;
  QPushButton *translate = nullptr;
  // The translation
  QTextEdit *src2 = nullptr;
  QToolButton *copy = nullptr;
  QToolButton *share = nullptr;
  QToolButton *play2 = nullptr;

  // Shows `state` where the translation would be, until clearState(). Takes it over.
  void showState(QWidget *state);
  void clearState();
  // The boxes carry icons where there is room: call this after filling them.
  void setLanguageIcons();
  // How long the text is, of how much fits in one translation.
  void setCount(qsizetype length, int longest);
  [[nodiscard]] QWidget *state() const { return m_state; }

  // The line under a translation: where it was made. Empty hides it.
  void setCaption(const QString &text);
  // The last translation, paler while the next one is on its way.
  void setResultOld(bool old);

  // A note over both panes that the user can dismiss, with one action and a bold lead.
  void showNote(tk::ui::State kind, const QString &text, const QString &action = {},
                std::function<void()> onAction = {}, const QString &lead = {});
  void clearNote();
  [[nodiscard]] tk::ui::NoteBox *note() const { return m_note; }

  [[nodiscard]] QSplitter *splitter() const { return m_splitter; }

protected:
  void resizeEvent(QResizeEvent *event) override;

private:
  QWidget *buildBar();
  QWidget *buildSource();
  QWidget *buildResult();
  void fold();
  void showCount();
  void applyFonts();

  QVBoxLayout *m_column = nullptr;
  QSplitter *m_splitter = nullptr;
  QStackedWidget *m_stack = nullptr;
  QWidget *m_statePage = nullptr;
  QWidget *m_resultFoot = nullptr;
  qsizetype m_length = 0;
  int m_longest = 0;
  bool m_tight = false;
  QVBoxLayout *m_stateLayout = nullptr;
  QWidget *m_state = nullptr;
  QWidget *m_captionRow = nullptr;
  tk::ui::StatusLine *m_caption = nullptr;
  QWidget *m_noteRow = nullptr;
  tk::ui::NoteBox *m_note = nullptr;
  bool m_old = false;
};

// "Welcome to Glate", in the empty result pane of the first start.
QWidget *welcomeState(const std::function<void()> &tour, QWidget *parent = nullptr);
