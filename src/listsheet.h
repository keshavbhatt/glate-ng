#pragma once

#include <tk/ui/ui.h>

#include <QHBoxLayout>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>

// A sheet with a long list: the list scrolls and runs to the sheet's edge, where its scroll bar
// belongs, while what is above it and the foot stay in place.
class ListSheet : public tk::ui::Sheet {
  Q_OBJECT

public:
  // Width and height in px at the base text size; a small window makes it shorter.
  ListSheet(const QString &title, int width, int height, QWidget *parent = nullptr)
      : Sheet(title, parent), m_scroll(new QScrollArea(this)), m_list(new ScrollBody(m_scroll)),
        m_height(height) {
    using namespace tk::ui;
    setWidthPx(width);
    QMargins margins = body()->contentsMargins();
    margins.setLeft(0);
    margins.setRight(0);
    margins.setBottom(0);
    body()->setContentsMargins(margins);

    m_top = new QVBoxLayout;
    m_top->setContentsMargins(pad::sheet(), 0, pad::sheet(), 0);
    m_top->setSpacing(gap::items());
    body()->addLayout(m_top);

    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->viewport()->setAutoFillBackground(false);
    m_scroll->setWidget(m_list);
    m_list->setAutoFillBackground(false);
    body()->addWidget(m_scroll);
    m_scroll->setFixedHeight(scaled(kLeast)); // fitInto() gives it the rest
  }

protected:
  // Above the list, inset like the title.
  [[nodiscard]] QVBoxLayout *top() const { return m_top; }
  [[nodiscard]] QScrollArea *scroll() const { return m_scroll; }
  // What scrolls: give it a layout. Rows have room of their own at the sides, so their words
  // line up with the title.
  [[nodiscard]] QWidget *list() const { return m_list; }
  [[nodiscard]] static QMargins listMargins() {
    using namespace tk::ui;
    const int side = pad::sheet() - pad::row();
    return {side, 0, side, gap::groups()};
  }

  void fitInto(int wanted, int room) override {
    const int around = wanted - m_scroll->minimumHeight();
    const int height = std::min(tk::ui::scaled(m_height), room) - around;
    m_scroll->setFixedHeight(std::max(tk::ui::scaled(kLeast), height));
  }

private:
  // As tall as its content at the width it has, not at the narrowest one, which would leave a
  // scroll bar with nothing to scroll.
  class ScrollBody : public QWidget {
  public:
    using QWidget::QWidget;
    [[nodiscard]] QSize minimumSizeHint() const override {
      const QSize least = QWidget::minimumSizeHint();
      return layout() != nullptr && layout()->hasHeightForWidth() ? QSize(least.width(), 0) : least;
    }
  };

  static constexpr int kLeast = 140;
  QVBoxLayout *m_top;
  QScrollArea *m_scroll;
  QWidget *m_list;
  int m_height;
};
