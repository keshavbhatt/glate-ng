#include "mainview.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSplitter>
#include <QSplitterHandle>
#include <QStackedWidget>
#include <QTextDocument>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

using namespace tk::ui;

namespace {

constexpr int kFoldBelow = 800;    // px at the base text size: the bar keeps its icons only
constexpr qreal kReadingSize = 1.2; // the two texts, on top of the app's text

// The strip between the panes: it can be dragged, and carries Translate and Swap.
class Divider : public QSplitterHandle {
public:
  explicit Divider(QSplitter *parent) : QSplitterHandle(Qt::Horizontal, parent) {
  }
  void carry(QToolButton *translate, QToolButton *swap) {
    m_translate = translate;
    m_swap = swap;
    for (QToolButton *button : {translate, swap}) {
      button->setParent(this);
      button->setCursor(Qt::ArrowCursor);
    }
    place();
  }

protected:
  void resizeEvent(QResizeEvent *event) override {
    QSplitterHandle::resizeEvent(event);
    place();
  }
  void paintEvent(QPaintEvent *) override {}

private:
  void place() {
    if (m_translate == nullptr)
      return;
    m_translate->move((width() - m_translate->width()) / 2,
                      (height() - m_translate->height()) / 2);
    m_swap->move((width() - m_swap->width()) / 2, height() - m_swap->height() - gap::items());
  }
  QToolButton *m_translate = nullptr;
  QToolButton *m_swap = nullptr;
};

class PaneSplitter : public QSplitter {
public:
  using QSplitter::QSplitter;

protected:
  QSplitterHandle *createHandle() override { return new Divider(this); }
};

// One of the two panes: the panel colour with rounded corners.
class TextPane : public QWidget {
public:
  using QWidget::QWidget;

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(tokens().panel);
    painter.drawRoundedRect(rect(), radius::card(), radius::card());
  }
};

class TopBar : public QWidget {
public:
  using QWidget::QWidget;

protected:
  void paintEvent(QPaintEvent *event) override {
    QPainter(this).fillRect(event->rect(), tokens().bar);
  }
};

QTextEdit *textArea(const QString &placeholder, const QString &name, QWidget *parent) {
  auto *edit = new QTextEdit(parent);
  edit->setAcceptRichText(false);
  edit->setFrameShape(QFrame::NoFrame);
  edit->setPlaceholderText(placeholder);
  edit->setAccessibleName(name);
  edit->viewport()->setAutoFillBackground(false);
  edit->setProperty("bare", true);
  edit->setMinimumSize(170, 120);
  return edit;
}

QComboBox *languageBox(const QString &name, QWidget *parent) {
  auto *box = new QComboBox(parent);
  styleComboPopup(box);
  fitToPanel(box);
  box->setAccessibleName(name);
  box->setMaxVisibleItems(14);
  box->setMinimumWidth(scaled(110));
  box->setMaximumWidth(scaled(210));
  box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  return box;
}

QWidget *footOf(QWidget *pane, QHBoxLayout **row) {
  auto *foot = new QWidget(pane);
  auto *column = new QVBoxLayout(foot);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(0);
  column->addWidget(hairline(foot));
  *row = new QHBoxLayout;
  (*row)->setContentsMargins(gap::items(), gap::items(), gap::items(), gap::items());
  (*row)->setSpacing(gap::small());
  column->addLayout(*row);
  return foot;
}

} // namespace

// ── The mark ────────────────────────────────────────────────────────────────

ModeMark::ModeMark(QWidget *parent) : QPushButton(parent) {
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  setAttribute(Qt::WA_Hover);
  connect(notifier(), &StyleNotifier::changed, this, qOverload<>(&QWidget::update));
  connect(notifier(), &StyleNotifier::scaleChanged, this, [this] { setMode(m_mode); });
  setMode(Mode::Online);
}

void ModeMark::setMode(Mode mode) {
  m_mode = mode;
  setRole(this, Role::Small);
  QString about;
  switch (mode) {
  case Mode::Online:
    setText(tr("Online"));
    about = tr("Translations are made by Google.");
    break;
  case Mode::Offline:
    setText(tr("Offline"));
    about = tr("Translations are made on this computer.");
    break;
  case Mode::NoInternet:
    setText(tr("No internet"));
    about = tr("The last translation could not reach Google.");
    break;
  }
  setToolTip(tr("%1 Click to change.").arg(about));
  updateGeometry();
  update();
}

QSize ModeMark::sizeHint() const {
  QFont strong = font();
  strong.setWeight(QFont::DemiBold);
  const int words = QFontMetrics(strong).horizontalAdvance(text());
  return {pad::control() * 2 + size::icon() * 2 + scaled(6) * 2 + words, size::controlSmall()};
}

void ModeMark::paintEvent(QPaintEvent *) {
  const Tokens &look = tokens();
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(look.fill);
  const qreal corner = height() / 2.0;
  painter.drawRoundedRect(rect(), corner, corner);
  if (isDown() || underMouse()) {
    painter.setBrush(isDown() ? look.pressed : look.hover);
    painter.drawRoundedRect(rect(), corner, corner);
  }
  if (showsFocusRing(this)) {
    painter.setPen(QPen(look.focus, 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), corner - 1, corner - 1);
  }

  static const QString kIcons[] = {QStringLiteral("globe"), QStringLiteral("laptop"),
                                   QStringLiteral("circle-alert")};
  const QColor colours[] = {look.accent, look.success, look.danger};
  const int side = size::icon();
  const int top = (height() - side) / 2;
  const auto draw = [&](const QString &name, const QColor &colour, int x) {
    const int at = layoutDirection() == Qt::RightToLeft ? width() - x - side : x;
    painter.drawPixmap(at, top, icons::pixmap(name, colour, side, devicePixelRatioF()));
  };
  draw(kIcons[int(m_mode)], colours[int(m_mode)], pad::control());
  draw(QStringLiteral("chevron-down"), look.muted, width() - pad::control() - side);

  QFont strong = font();
  strong.setWeight(QFont::DemiBold);
  painter.setFont(strong);
  painter.setPen(look.text);
  painter.drawText(rect(), Qt::AlignCenter, text());
}

// ── Translate ───────────────────────────────────────────────────────────────

GoButton::GoButton(QWidget *parent) : QToolButton(parent), m_ring(new BusyRing(false, this)) {
  setAttribute(Qt::WA_Hover);
  setFocusPolicy(Qt::StrongFocus);
  m_ring->setTone(Tone::White);
  m_ring->setAttribute(Qt::WA_TransparentForMouseEvents);
  m_ring->hide();
  connect(notifier(), &StyleNotifier::changed, this, qOverload<>(&QWidget::update));
}

void GoButton::setWorking(bool working) {
  m_ring->setVisible(working);
  setAttribute(Qt::WA_TransparentForMouseEvents, working);
  update();
}

void GoButton::resizeEvent(QResizeEvent *event) {
  QToolButton::resizeEvent(event);
  const QSize ring = m_ring->sizeHint();
  m_ring->setGeometry(QRect(QPoint((width() - ring.width()) / 2, (height() - ring.height()) / 2), ring));
}

void GoButton::paintEvent(QPaintEvent *) {
  const Tokens &look = tokens();
  const bool working = !m_ring->isHidden();
  const bool live = isEnabled() || working;
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(!live ? look.fill
                   : isDown() ? look.accentPressed
                   : underMouse() && !working ? look.accentHover
                                              : look.accentStrong);
  painter.drawEllipse(rect());
  if (!working) {
    const int side = size::iconMedium();
    painter.drawPixmap((width() - side) / 2, (height() - side) / 2,
                       icons::pixmap(QStringLiteral("arrow-right"), live ? look.accentText : look.faint,
                                     side, devicePixelRatioF()));
  }
  if (showsFocusRing(this)) {
    painter.setPen(QPen(look.accentText, 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(rect()).adjusted(3, 3, -3, -3));
  }
}

// ── The view ────────────────────────────────────────────────────────────────

MainView::MainView(QWidget *parent) : QWidget(parent) {
  m_column = new QVBoxLayout(this);
  m_column->setContentsMargins(0, 0, 0, 0);
  m_column->setSpacing(0);
  m_column->addWidget(buildBar());

  m_noteRow = new QWidget(this);
  auto *noteLayout = new QVBoxLayout(m_noteRow);
  noteLayout->setContentsMargins(gap::groups(), gap::items(), gap::groups(), 0);
  m_noteRow->hide();
  m_column->addWidget(m_noteRow);

  auto *body = new QHBoxLayout;
  body->setContentsMargins(gap::groups(), gap::items(), gap::groups(), gap::groups());
  m_splitter = new PaneSplitter(Qt::Horizontal, this);
  m_splitter->setChildrenCollapsible(false);
  m_splitter->addWidget(buildSource());
  m_splitter->addWidget(buildResult());
  m_splitter->setStretchFactor(0, 1);
  m_splitter->setStretchFactor(1, 1);
  m_splitter->setSizes({10000, 10000}); // two halves
  body->addWidget(m_splitter);
  m_column->addLayout(body, 1);

  translate = new GoButton(this);
  translate->setAccessibleName(tr("Translate"));
  translate->setObjectName(QStringLiteral("translate"));
  switch_lang = iconButton(QStringLiteral("arrow-left-right"), tr("Swap the languages"),
                           QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_X), Kind::Flat,
                           Size::Default, this);
  switch_lang->setObjectName(QStringLiteral("switch_lang"));
  connect(notifier(), &StyleNotifier::scaleChanged, this, &MainView::applyFonts,
          Qt::QueuedConnection);
  applyFonts();
  static_cast<Divider *>(m_splitter->handle(1))->carry(translate, switch_lang);
}

QWidget *MainView::buildBar() {
  auto *bar = new TopBar(this);
  auto *grid = new QGridLayout(bar);
  grid->setContentsMargins(gap::groups(), gap::items(), gap::items(), gap::items());
  grid->setHorizontalSpacing(gap::items());

  m_left = new QWidget(bar);
  auto *left = new QHBoxLayout(m_left);
  left->setContentsMargins(0, 0, 0, 0);
  left->setSpacing(gap::items());
  auto *tile = new IconTile(QString(), 28, false, m_left);
  tile->setPicture(QIcon(QStringLiteral(":/icons/app/icon-128.png")));
  tile->setToolTip(QStringLiteral("Glate"));
  m_name = label(QStringLiteral("Glate"), Role::Heading, Tone::Text, m_left);
  left->addWidget(tile);
  left->addWidget(m_name);
  left->addStretch(1);

  mark = new ModeMark(bar);
  mark->setObjectName(QStringLiteral("modeMark"));

  m_right = new QWidget(bar);
  auto *right = new QHBoxLayout(m_right);
  right->setContentsMargins(0, 0, 0, 0);
  right->setSpacing(gap::small());
  right->addStretch(1);
  const auto worded = [this, right](const QString &icon, const QString &name,
                                    const QKeySequence &key, const char *objectName) {
    QPushButton *made = button(name, Kind::Flat, Size::Default, icon, m_right);
    made->setObjectName(QLatin1String(objectName));
    made->setToolTip(tipWithKey(name, key));
    made->setAccessibleName(name);
    made->setShortcut(key);
    made->setProperty("words", name);
    right->addWidget(made);
    return made;
  };
  lineByline = worded(QStringLiteral("line-by-line"), tr("Line by line"),
                      QKeySequence(Qt::CTRL | Qt::Key_L), "lineByline");
  history = worded(QStringLiteral("history"), tr("History"), QKeySequence(Qt::CTRL | Qt::Key_H),
                   "history");
  menu = iconButton(QStringLiteral("menu"), tr("Main menu"), QKeySequence(Qt::Key_F10), Kind::Flat,
                    Size::Default, m_right);
  menu->setObjectName(QStringLiteral("menu"));
  right->addWidget(menu);

  // Equal sides keep the mark in the middle.
  grid->addWidget(m_left, 0, 0);
  grid->addWidget(mark, 0, 1, Qt::AlignCenter);
  grid->addWidget(m_right, 0, 2);
  grid->setColumnStretch(0, 1);
  grid->setColumnStretch(2, 1);
  return bar;
}

QWidget *MainView::buildSource() {
  auto *pane = new TextPane(this);
  auto *column = new QVBoxLayout(pane);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(0);
  src1 = textArea(tr("Type or paste the text to translate"), tr("Text to translate"), pane);
  src1->setObjectName(QStringLiteral("src1"));
  column->addWidget(src1, 1);
  QHBoxLayout *row = nullptr;
  column->addWidget(footOf(pane, &row));

  lang1 = languageBox(tr("Language of the text"), pane);
  lang1->setObjectName(QStringLiteral("lang1"));
  counter = new NumberLabel(QString(), Role::Small, pane);
  counter->setObjectName(QStringLiteral("counter"));
  setTone(counter, Tone::Muted);
  paste = iconButton(QStringLiteral("clipboard-paste"), tr("Paste"),
                     QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V), Kind::Flat, Size::Default,
                     pane);
  paste->setObjectName(QStringLiteral("paste"));
  clear = iconButton(QStringLiteral("x"), tr("Clear both texts"),
                     QKeySequence(Qt::CTRL | Qt::Key_Backspace), Kind::Flat, Size::Default, pane);
  clear->setObjectName(QStringLiteral("clear"));
  play1 = iconButton(QStringLiteral("volume-2"), tr("Read the text aloud"), {}, Kind::Flat,
                     Size::Default, pane);
  play1->setObjectName(QStringLiteral("play1"));
  row->addWidget(lang1, 1);
  row->addStretch(0);
  row->addWidget(counter);
  for (QToolButton *tool : {paste, clear, play1})
    row->addWidget(tool);
  return pane;
}

QWidget *MainView::buildResult() {
  auto *pane = new TextPane(this);
  auto *column = new QVBoxLayout(pane);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(0);

  m_stack = new QStackedWidget(pane);
  src2 = textArea(tr("The translation appears here"), tr("Translation"), m_stack);
  src2->setObjectName(QStringLiteral("src2"));
  src2->setReadOnly(true);
  m_stack->addWidget(src2);
  auto *scroll = new QScrollArea(m_stack);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setWidgetResizable(true);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll->viewport()->setAutoFillBackground(false);
  m_statePage = new QWidget(scroll);
  m_statePage->setAutoFillBackground(false);
  m_stateLayout = new QVBoxLayout(m_statePage);
  m_stateLayout->setContentsMargins(pad::panel(), pad::panel(), pad::panel(), pad::panel());
  scroll->setWidget(m_statePage);
  m_statePage->setAutoFillBackground(false);
  m_stack->addWidget(scroll);
  column->addWidget(m_stack, 1);

  m_captionRow = new QWidget(pane);
  auto *captionLayout = new QVBoxLayout(m_captionRow);
  captionLayout->setContentsMargins(pad::panel(), 0, pad::panel(), gap::items());
  m_caption = statusLine(tk::ui::State::Note, QString(), {}, m_captionRow);
  m_caption->setIcon(QStringLiteral("laptop"));
  m_caption->setObjectName(QStringLiteral("offlineCaption"));
  captionLayout->addWidget(m_caption);
  m_captionRow->hide();
  column->addWidget(m_captionRow);

  QHBoxLayout *row = nullptr;
  column->addWidget(footOf(pane, &row));
  lang2 = languageBox(tr("Language of the translation"), pane);
  lang2->setObjectName(QStringLiteral("lang2"));
  copy = iconButton(QStringLiteral("copy"), tr("Copy the translation"),
                    QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C), Kind::Flat, Size::Default,
                    pane);
  copy->setObjectName(QStringLiteral("copy"));
  share = iconButton(QStringLiteral("share-2"), tr("Share or export"),
                     QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), Kind::Flat, Size::Default,
                     pane);
  share->setObjectName(QStringLiteral("share"));
  play2 = iconButton(QStringLiteral("volume-2"), tr("Read the translation aloud"), {}, Kind::Flat,
                     Size::Default, pane);
  play2->setObjectName(QStringLiteral("play2"));
  row->addWidget(lang2, 1);
  row->addStretch(0);
  for (QToolButton *tool : {copy, share, play2})
    row->addWidget(tool);
  return pane;
}

void MainView::applyFonts() {
  QFont reading = tk::ui::font(Role::Body);
  reading.setPointSizeF(reading.pointSizeF() * kReadingSize);
  for (QTextEdit *edit : {src1, src2}) {
    edit->setFont(reading);
    edit->viewport()->setFont(reading); // the placeholder's
    edit->document()->setDefaultFont(reading);
    edit->document()->setDocumentMargin(pad::panel());
  }
  m_splitter->setHandleWidth(size::controlLarge() + gap::items() * 2);
  translate->setFixedSize(size::controlLarge(), size::controlLarge());
  switch_lang->adjustSize();
  fold();
}

void MainView::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  fold();
}

// In a narrow window the bar keeps the icons; their names stay in the tooltips.
void MainView::fold() {
  const bool tight = width() / textScale() < kFoldBelow;
  m_name->setVisible(!tight);
  for (QPushButton *button : {lineByline, history})
    button->setText(tight ? QString() : button->property("words").toString());
}

void MainView::showState(QWidget *state) {
  clearState();
  m_state = state;
  state->setParent(m_statePage);
  m_stateLayout->addWidget(state, 1);
  state->show();
  m_stack->setCurrentIndex(1);
}

void MainView::clearState() {
  m_stack->setCurrentIndex(0);
  if (m_state == nullptr)
    return;
  m_state->hide();
  m_stateLayout->removeWidget(m_state);
  std::exchange(m_state, nullptr)->deleteLater();
}

void MainView::setCaption(const QString &text) {
  m_caption->setText(text);
  m_captionRow->setVisible(!text.isEmpty());
}

void MainView::setResultOld(bool old) {
  m_old = old;
  QPalette palette = QApplication::palette();
  if (old)
    palette.setColor(QPalette::Text, tokens().faint);
  src2->setPalette(old ? palette : QPalette());
}

void MainView::showNote(tk::ui::State kind, const QString &text, const QString &action,
                        std::function<void()> onAction) {
  clearNote();
  m_note = new NoteBox(kind, text, action, m_noteRow);
  m_note->setDismissible(true);
  connect(m_note, &NoteBox::dismissed, this, &MainView::clearNote);
  if (onAction)
    connect(m_note, &NoteBox::actionTriggered, this, [this, run = std::move(onAction)] {
      clearNote();
      run();
    });
  m_noteRow->layout()->addWidget(m_note);
  m_noteRow->show();
}

void MainView::clearNote() {
  m_noteRow->hide();
  if (m_note != nullptr)
    std::exchange(m_note, nullptr)->deleteLater();
}

// ── The first start ─────────────────────────────────────────────────────────

QWidget *welcomeState(const std::function<void()> &tour, QWidget *parent) {
  auto *page = new QWidget(parent);
  auto *column = new QVBoxLayout(page);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(gap::items());
  column->addStretch(1);
  QLabel *title =
      label(QApplication::translate("MainView", "Welcome to Glate"), Role::Heading, Tone::Text, page);
  title->setAlignment(Qt::AlignCenter);
  column->addWidget(title);
  auto *line = new Paragraph(
      QApplication::translate("MainView", "Translate text and listen to it, online or on this computer."),
      page);
  line->setAlignment(Qt::AlignCenter);
  setTone(line, Tone::Muted);
  column->addWidget(line);
  column->addSpacing(gap::items());

  auto *steps = new QWidget(page);
  steps->setMaximumWidth(scaled(360));
  auto *grid = new QGridLayout(steps);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setHorizontalSpacing(gap::items());
  grid->setVerticalSpacing(gap::items());
  grid->setColumnStretch(1, 1);
  const std::pair<QString, QString> tips[] = {
      {QStringLiteral("type"),
       QApplication::translate("MainView", "Type or paste on the left, then press Shift+Enter or the arrow.")},
      {QStringLiteral("arrow-left-right"),
       QApplication::translate("MainView", "Pick both languages under the texts. The button between them swaps the two.")},
      {QStringLiteral("laptop"),
       QApplication::translate("MainView", "Download a language in Settings to translate it without internet.")}};
  int row = 0;
  for (const auto &[icon, words] : tips) {
    auto *text = new Paragraph(words, steps);
    auto *glyph = new Icon(icon, Tone::Accent, 16, steps);
    glyph->setLineOf(text);
    grid->addWidget(glyph, row, 0, Qt::AlignTop);
    grid->addWidget(text, row, 1);
    if (icon == QLatin1String("laptop"))
      grid->addWidget(proMark(steps), row, 2, Qt::AlignTop);
    ++row;
  }
  auto *middle = new QHBoxLayout;
  middle->addStretch(1);
  middle->addWidget(steps, 20);
  middle->addStretch(1);
  column->addLayout(middle);
  column->addSpacing(gap::items());
  QPushButton *start = button(QApplication::translate("MainView", "Take the tour"), Kind::Default,
                              Size::Default, QStringLiteral("sparkles"), page);
  QObject::connect(start, &QPushButton::clicked, page, tour);
  column->addWidget(start, 0, Qt::AlignHCenter);
  column->addStretch(1);
  return page;
}
