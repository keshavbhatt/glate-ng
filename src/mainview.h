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
class BusyRing;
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
  [[nodiscard]] QSize sizeHint() const override;
  [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  Mode m_mode = Mode::Online;
};

// Translate: the round button on the divider. A ring turns in it while a translation is on its way.
class GoButton : public QToolButton {
  Q_OBJECT

public:
  explicit GoButton(QWidget *parent = nullptr);
  void setWorking(bool working);

protected:
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;

private:
  tk::ui::BusyRing *m_ring;
};

// The main window's content (DOCS/mocks/main.html): the bar, the two panes with a bar of their
// own, and between them the divider that carries Translate and Swap. It only shows; MainWindow
// connects and fills it.
class MainView : public QWidget {
  Q_OBJECT

public:
  explicit MainView(QWidget *parent = nullptr);

  // The bar
  ModeMark *mark = nullptr;
  QPushButton *lineByline = nullptr;
  QPushButton *history = nullptr;
  QToolButton *menu = nullptr;
  // The text
  QTextEdit *src1 = nullptr;
  QComboBox *lang1 = nullptr;
  QLabel *counter = nullptr;
  QToolButton *paste = nullptr;
  QToolButton *clear = nullptr;
  QToolButton *play1 = nullptr;
  // Between the two
  GoButton *translate = nullptr;
  QToolButton *switch_lang = nullptr;
  // The translation
  QTextEdit *src2 = nullptr;
  QComboBox *lang2 = nullptr;
  QToolButton *copy = nullptr;
  QToolButton *share = nullptr;
  QToolButton *play2 = nullptr;

  // Shows `state` where the translation would be, until clearState(). Takes it over.
  void showState(QWidget *state);
  void clearState();
  [[nodiscard]] QWidget *state() const { return m_state; }

  // The line under a translation: where it was made. Empty hides it.
  void setCaption(const QString &text);
  // The last translation, paler while the next one is on its way.
  void setResultOld(bool old);

  // A note over both panes that the user can dismiss, with one action.
  void showNote(tk::ui::State kind, const QString &text, const QString &action = {},
                std::function<void()> onAction = {});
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
  void applyFonts();

  QLabel *m_name = nullptr;
  QWidget *m_left = nullptr;
  QWidget *m_right = nullptr;
  QVBoxLayout *m_column = nullptr;
  QSplitter *m_splitter = nullptr;
  QStackedWidget *m_stack = nullptr;
  QWidget *m_statePage = nullptr;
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
