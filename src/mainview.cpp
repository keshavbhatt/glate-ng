#include "mainview.h"

#include <tk/ui/ui.h>

#include <QAbstractItemView>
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
#include <QStyle>
#include <QTextDocument>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

using namespace tk::ui;

namespace {

constexpr int kFoldBelow = 900;    // px at the base text size: the bar keeps its icons only
constexpr qreal kReadingSize = 1.2; // the two texts, on top of the app's text

// The gap between the panes: it can be dragged, and draws nothing.
class Divider : public QSplitterHandle {
public:
  explicit Divider(QSplitter *parent) : QSplitterHandle(Qt::Horizontal, parent) {}

protected:
  void paintEvent(QPaintEvent *) override {}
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
    QPainter(this).fillRect(event->rect(), tokens().bg);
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

// A language in the top bar: soft and round like the mark beside it, not a field with an outline.
// It is drawn by a face over the box, since ktechpit-style paints a box with a cut text itself.
class LanguageBox : public QComboBox {
public:
  explicit LanguageBox(QWidget *parent) : QComboBox(parent), m_face(new Face(this)) {
    setAttribute(Qt::WA_Hover);
    connect(notifier(), &StyleNotifier::changed, this, qOverload<>(&QWidget::update));
    connect(this, &QComboBox::currentTextChanged, this, [this] { nameWhenCut(); });
  }

protected:
  void resizeEvent(QResizeEvent *event) override {
    QComboBox::resizeEvent(event);
    m_face->setGeometry(rect());
    nameWhenCut();
  }

  void paintEvent(QPaintEvent *) override {}

private:
  class Face : public QWidget {
  public:
    explicit Face(LanguageBox *box) : QWidget(box), m_box(box) {
      setAttribute(Qt::WA_TransparentForMouseEvents);
    }

  protected:
    void paintEvent(QPaintEvent *) override { m_box->draw(this); }

  private:
    LanguageBox *m_box;
  };

  void draw(QWidget *face) const {
    const Tokens &look = tokens();
    QPainter painter(face);
    painter.fillRect(rect(), look.bg);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(look.fill);
    const qreal corner = height() / 2.0;
    painter.drawRoundedRect(rect(), corner, corner);
    const bool open = view()->isVisible();
    if (open || underMouse()) {
      painter.setBrush(open ? look.pressed : look.hover);
      painter.drawRoundedRect(rect(), corner, corner);
    }
    if (showsFocusRing(this)) {
      painter.setPen(QPen(look.focus, 2));
      painter.setBrush(Qt::NoBrush);
      painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), corner - 1, corner - 1);
    }

    const int side = size::icon();
    const int top = (height() - side) / 2;
    const auto placed = [this](const QRect &part) {
      return QStyle::visualRect(layoutDirection(), rect(), part);
    };
    const QIcon icon = itemIcon(currentIndex());
    if (!icon.isNull())
      icon.paint(&painter, placed({edge(), top, side, side}));
    painter.drawPixmap(placed({width() - edge() - side, top, side, side}).topLeft(),
                       icons::pixmap(QStringLiteral("chevron-down"), look.muted, side, devicePixelRatioF()));
    const QRect words = wordsRect();
    painter.setFont(font());
    painter.setPen(look.text);
    painter.drawText(placed(words), int(QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft) | Qt::AlignVCenter),
                     fontMetrics().elidedText(currentText(), Qt::ElideRight, words.width()));
  }

  int edge() const { return width() < scaled(130) ? scaled(10) : scaled(14); }

  QRect wordsRect() const {
    const int lead = itemIcon(currentIndex()).isNull() ? 0 : size::icon() + gap::related();
    const int left = edge() + lead;
    return {left, 0, width() - left - edge() - size::icon() - gap::small(), height()};
  }

  void nameWhenCut() {
    const bool cut = fontMetrics().horizontalAdvance(currentText()) > wordsRect().width();
    setToolTip(cut ? currentText() : QString());
  }

  Face *m_face;
};

QComboBox *languageBox(const QString &name, QWidget *parent) {
  auto *box = new LanguageBox(parent);
  styleComboPopup(box);
  box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  box->setMinimumContentsLength(6);
  box->setAccessibleName(name);
  box->setMaxVisibleItems(14);
  box->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  return box;
}

// The tools of a text, at the foot of its pane. The row keeps its height while they are hidden.
QWidget *footOf(QWidget *pane, QHBoxLayout **row) {
  auto *foot = new QWidget(pane);
  *row = new QHBoxLayout(foot);
  (*row)->setContentsMargins(gap::items(), gap::related(), gap::items(), gap::related());
  (*row)->setSpacing(gap::small());
  (*row)->addStrut(size::control());
  return foot;
}

} // namespace

// ── The mark ────────────────────────────────────────────────────────────────

ModeMark::ModeMark(QWidget *parent) : QPushButton(parent) {
  setProperty("noFocusRing", true); // it draws its own, which follows the round ends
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
  setAccessibleName(text());
  const QString tip = tr("%1 Click to change.").arg(about);
  setToolTip(m_folded ? tr("%1. %2").arg(text(), tip) : tip);
  updateGeometry();
  update();
}

void ModeMark::setFolded(bool folded) {
  if (folded == m_folded)
    return;
  m_folded = folded;
  setMode(m_mode);
}

QSize ModeMark::sizeHint() const {
  if (m_folded)
    return {scaled(40), size::controlSmall()};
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
  if (m_folded) {
    draw(kIcons[int(m_mode)], colours[int(m_mode)], (width() - side) / 2);
    return;
  }
  draw(kIcons[int(m_mode)], colours[int(m_mode)], pad::control());
  draw(QStringLiteral("chevron-down"), look.muted, width() - pad::control() - side);

  QFont strong = font();
  strong.setWeight(QFont::DemiBold);
  painter.setFont(strong);
  painter.setPen(look.text);
  painter.drawText(rect(), Qt::AlignCenter, text());
}

// ── The view ────────────────────────────────────────────────────────────────

MainView::MainView(QWidget *parent) : QWidget(parent) {
  m_column = new QVBoxLayout(this);
  m_column->setContentsMargins(0, 0, 0, 0);
  m_column->setSpacing(0);
  m_column->addWidget(buildBar());

  m_noteRow = new QWidget(this);
  auto *noteLayout = new QVBoxLayout(m_noteRow);
  noteLayout->setContentsMargins(gap::related(), 0, gap::related(), gap::related());
  m_noteRow->hide();
  m_column->addWidget(m_noteRow);

  auto *body = new QHBoxLayout;
  body->setContentsMargins(gap::related(), 0, gap::related(), gap::related());
  m_splitter = new PaneSplitter(Qt::Horizontal, this);
  m_splitter->setChildrenCollapsible(false);
  m_splitter->addWidget(buildSource());
  m_splitter->addWidget(buildResult());
  m_splitter->setStretchFactor(0, 1);
  m_splitter->setStretchFactor(1, 1);
  m_splitter->setSizes({10000, 10000}); // two halves
  body->addWidget(m_splitter);
  m_column->addLayout(body, 1);

  connect(notifier(), &StyleNotifier::scaleChanged, this, &MainView::applyFonts,
          Qt::QueuedConnection);
  // Another theme styles the app anew, which gives the texts the app's own font.
  connect(notifier(), &StyleNotifier::changed, this, &MainView::applyFonts, Qt::QueuedConnection);
  applyFonts();
}

QWidget *MainView::buildBar() {
  auto *bar = new TopBar(this);
  auto *grid = new QGridLayout(bar);
  grid->setContentsMargins(scaled(14), gap::related(), scaled(14), gap::related());
  grid->setHorizontalSpacing(gap::related());

  auto *views = new QWidget(bar);
  auto *left = new QHBoxLayout(views);
  left->setContentsMargins(0, 0, 0, 0);
  left->setSpacing(gap::related());
  const auto worded = [left, views](const QString &icon, const QString &name,
                                    const QKeySequence &key, const char *objectName) {
    QPushButton *made = button(name, Kind::Flat, Size::Default, icon, views);
    made->setObjectName(QLatin1String(objectName));
    made->setToolTip(tipWithKey(name, key));
    made->setAccessibleName(name);
    made->setShortcut(key);
    made->setProperty("words", name);
    left->addWidget(made);
    return made;
  };
  history = worded(QStringLiteral("history"), tr("History"), QKeySequence(Qt::CTRL | Qt::Key_H),
                   "history");
  lineByline = worded(QStringLiteral("line-by-line"), tr("Line by line"),
                      QKeySequence(Qt::CTRL | Qt::Key_L), "lineByline");
  left->addStretch(1);

  // The languages, with Swap over the gap between the two texts.
  auto *pair = new QWidget(bar);
  auto *middle = new QHBoxLayout(pair);
  middle->setContentsMargins(0, 0, 0, 0);
  middle->setSpacing(gap::related());
  lang1 = languageBox(tr("Language of the text"), pair);
  lang1->setObjectName(QStringLiteral("lang1"));
  switch_lang = iconButton(QStringLiteral("arrow-left-right"), tr("Swap the languages"),
                           QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_X), Kind::Flat,
                           Size::Default, pair);
  switch_lang->setObjectName(QStringLiteral("switch_lang"));
  lang2 = languageBox(tr("Language of the translation"), pair);
  lang2->setObjectName(QStringLiteral("lang2"));
  middle->addWidget(lang1);
  middle->addWidget(switch_lang);
  middle->addWidget(lang2);

  auto *end = new QWidget(bar);
  auto *right = new QHBoxLayout(end);
  right->setContentsMargins(0, 0, 0, 0);
  right->setSpacing(gap::related());
  right->addStretch(1);
  mark = new ModeMark(end);
  mark->setObjectName(QStringLiteral("modeMark"));
  right->addWidget(mark);
  menu = iconButton(QStringLiteral("menu"), tr("Main menu"), QKeySequence(Qt::Key_F10), Kind::Flat,
                    Size::Default, end);
  menu->setObjectName(QStringLiteral("menu"));
  right->addWidget(menu);

  // Equal sides keep the languages in the middle.
  grid->addWidget(views, 0, 0);
  grid->addWidget(pair, 0, 1, Qt::AlignCenter);
  grid->addWidget(end, 0, 2);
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
  QWidget *foot = footOf(pane, &row);
  keepToastsAbove(foot);
  column->addWidget(foot);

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
  translate = button(tr("Translate"), Kind::Primary, Size::Default, {}, pane);
  translate->setObjectName(QStringLiteral("translate"));
  setBusyWords(translate, tr("Translate"));
  for (QToolButton *tool : {play1, paste, clear})
    row->addWidget(tool);
  row->addStretch(1);
  row->addWidget(counter);
  row->addSpacing(gap::related());
  row->addWidget(translate);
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
  captionLayout->setContentsMargins(pad::panel(), gap::related(), pad::panel(), gap::related());
  m_caption = statusLine(tk::ui::State::Note, QString(), {}, m_captionRow);
  m_caption->setIcon(QStringLiteral("laptop"));
  m_caption->setObjectName(QStringLiteral("offlineCaption"));
  captionLayout->addWidget(m_caption);
  m_captionRow->hide();
  column->addWidget(m_captionRow);

  QHBoxLayout *row = nullptr;
  m_resultFoot = footOf(pane, &row);
  column->addWidget(m_resultFoot);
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
  for (QToolButton *tool : {play2, copy, share})
    row->addWidget(tool);
  row->addStretch(1);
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
  m_splitter->setHandleWidth(gap::related());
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
  if (tight != m_tight) {
    m_tight = tight;
    setLanguageIcons();
    showCount();
  }
  mark->setFolded(tight);
  for (QPushButton *button : {lineByline, history}) {
    const QKeySequence keys = button->shortcut(); // setText() drops it
    button->setText(tight ? QString() : button->property("words").toString());
    button->setShortcut(keys);
  }
  // Large text on a small screen: the languages take what the tools on both sides leave.
  const auto widthOf = [](const QWidget *part) { return part->sizeHint().width(); };
  const int sides = 2 * std::max(widthOf(history) + widthOf(lineByline), widthOf(mark) + widthOf(menu));
  const int gaps = 2 * scaled(14) + 6 * gap::related();
  const int room = (width() - sides - gaps - widthOf(switch_lang)) / 2;
  for (QComboBox *box : {lang1, lang2})
    box->setFixedWidth(std::clamp(room, scaled(80), scaled(tight ? 170 : 220)));
}

void MainView::setLanguageIcons() {
  for (QComboBox *box : {lang1, lang2}) {
    for (int i = 0; i < box->count(); i++) {
      const bool detect = box == lang1 && i == 0;
      box->setItemIcon(i, m_tight ? QIcon()
                                  : icons::themed(detect ? QStringLiteral("wand")
                                                         : QStringLiteral("languages")));
    }
  }
}

void MainView::setCount(qsizetype length, int longest) {
  m_length = length;
  m_longest = longest;
  showCount();
}

void MainView::showCount() {
  const QString full = tr("%L1 of %L2 characters").arg(m_length).arg(m_longest);
  counter->setText(m_tight ? QStringLiteral("%L1").arg(m_length)
                           : tr("%L1 / %L2").arg(m_length).arg(m_longest));
  counter->setToolTip(full);
  counter->setAccessibleName(full);
}

void MainView::showState(QWidget *state) {
  clearState();
  m_state = state;
  state->setParent(m_statePage);
  state->setMinimumWidth(1); // the pane says how wide, and it stacks its buttons to fit
  m_stateLayout->addWidget(state, 1);
  state->show();
  m_stack->setCurrentIndex(1);
  m_resultFoot->hide();
}

void MainView::clearState() {
  m_stack->setCurrentIndex(0);
  m_resultFoot->show();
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
                        std::function<void()> onAction, const QString &lead) {
  clearNote();
  m_note = new NoteBox(kind, text, action, m_noteRow);
  if (!lead.isEmpty())
    m_note->setRichText(QStringLiteral("<b>%1</b> %2").arg(lead.toHtmlEscaped(), text.toHtmlEscaped()));
  m_note->setDismissible(true);
  connect(m_note, &NoteBox::dismissed, this, &MainView::clearNote);
  if (onAction)
    connect(m_note, &NoteBox::actionTriggered, this, [this, run = std::move(onAction)] {
      clearNote();
      run();
    });
  // The box is as tall as its words at the width it has; the module leaves that out.
  if (auto *words = m_note->findChild<Paragraph *>()) {
    QSizePolicy wraps = words->sizePolicy();
    wraps.setHeightForWidth(true);
    words->setSizePolicy(wraps);
  }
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
       QApplication::translate("MainView", "Type or paste on the left, then press Shift+Enter or Translate.")},
      {QStringLiteral("arrow-left-right"),
       QApplication::translate("MainView", "Pick both languages above the texts. The button between them swaps the two.")},
      {QStringLiteral("laptop"),
       QApplication::translate("MainView", "Download a language in Settings to translate it without internet.")}};
  int row = 0;
  for (const auto &[icon, words] : tips) {
    auto *text = new Paragraph(words, steps);
    auto *glyph = new Icon(icon, Tone::Accent, size::icon(), steps);
    glyph->setLineOf(text);
    grid->addWidget(glyph, row, 0, Qt::AlignTop);
    const bool pro = icon == QLatin1String("laptop");
    grid->addWidget(text, row, 1, 1, pro ? 1 : 2);
    if (pro)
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
