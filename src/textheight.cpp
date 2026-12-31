#include "textheight.h"

#include <tk/ui/ui.h>

#include <QAbstractTextDocumentLayout>
#include <QCoreApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QTextBlock>
#include <QTextLayout>
#include <QtMath>

#include <algorithm>
#include <cmath>

using namespace tk::ui;

namespace {

constexpr int kFewestLines = 2;
constexpr int kMostLines = 6; // by itself; dragged, it goes on

class HeightHandle : public QWidget {
public:
  explicit HeightHandle(QPlainTextEdit *area) : QWidget(area), m_area(area) {
    setObjectName(QStringLiteral("heightHandle"));
    setCursor(Qt::SizeVerCursor);
    setAttribute(Qt::WA_Hover);
    setToolTip(QCoreApplication::translate("glate::textheight", "Drag to change the height"));
    area->installEventFilter(this);
    // After the design system's own fitting, which counts every line as a Latin one.
    connect(area->document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this,
            [this] { fit(); });
    connect(notifier(), &StyleNotifier::scaleChanged, this, [this] { fit(); }, Qt::QueuedConnection);
    fit();
    place();
  }

protected:
  bool eventFilter(QObject * /*watched*/, QEvent *event) override {
    if (event->type() == QEvent::Resize)
      place();
    // The lines are laid out anew only after these.
    if (event->type() == QEvent::Show || event->type() == QEvent::FontChange ||
        (event->type() == QEvent::Resize && m_width != m_area->width())) {
      m_width = m_area->width();
      QMetaObject::invokeMethod(this, [this] { fit(); }, Qt::QueuedConnection);
    }
    return false;
  }

  void mousePressEvent(QMouseEvent *event) override {
    if (event->button() != Qt::LeftButton)
      return;
    m_from = event->globalPosition().toPoint().y();
    m_height = m_area->height();
  }

  void mouseMoveEvent(QMouseEvent *event) override {
    if (!event->buttons().testFlag(Qt::LeftButton) || m_height == 0)
      return;
    m_chosen = std::max(1, m_height + event->globalPosition().toPoint().y() - m_from);
    fit();
  }

  void mouseReleaseEvent(QMouseEvent * /*event*/) override { m_height = 0; }

  void mouseDoubleClickEvent(QMouseEvent * /*event*/) override {
    m_chosen = 0;
    fit();
  }

  void paintEvent(QPaintEvent * /*event*/) override {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(underMouse() ? tokens().muted : tokens().outline);
    const QSizeF bar(scaled(28), scaled(3));
    const QRectF line(QPointF((width() - bar.width()) / 2, height() - bar.height() - scaled(3)), bar);
    painter.drawRoundedRect(line, bar.height() / 2, bar.height() / 2);
  }

private:
  void fit() {
    const QTextDocument *document = m_area->document();
    const QAbstractTextDocumentLayout *layout = document->documentLayout();
    qreal text = 0;
    qreal line = m_area->fontMetrics().lineSpacing();
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
      text += layout->blockBoundingRect(block).height();
      for (int i = 0; i < block.layout()->lineCount(); i++)
        line = std::max(line, block.layout()->lineAt(i).height());
    }
    const int frame = (2 * scaled(7)) + 2 + qRound(2 * document->documentMargin());
    const int lowest = qCeil(kFewestLines * line) + frame;
    const int whole = qCeil(text) + frame;
    const int highest = std::max(lowest, m_area->window()->height() * 2 / 3);
    // Whole lines, or the handle would lie over half of one.
    const int dragged = qCeil(std::round((m_chosen - frame) / line) * line) + frame;
    const int height = m_chosen > 0 ? std::clamp(dragged, lowest, highest)
                                    : std::clamp(whole, lowest, qCeil(kMostLines * line) + frame);
    m_area->setVerticalScrollBarPolicy(whole > height ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
    m_area->setFixedHeight(height);
  }

  void place() {
    const int side = scaled(16); // clear of the scroll bar and the round corners
    const int tall = scaled(9);
    setGeometry(side, m_area->height() - tall, m_area->width() - (2 * side), tall);
    raise();
  }

  QPlainTextEdit *m_area;
  int m_chosen = 0; // the height it was dragged to
  int m_height = 0; // at the press
  int m_from = 0;
  int m_width = 0;
};

} // namespace

void glate::makeHeightAdjustable(QPlainTextEdit *area) { new HeightHandle(area); }
