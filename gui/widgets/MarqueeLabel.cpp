#include "MarqueeLabel.h"

#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>

MarqueeLabel::MarqueeLabel(const QString& text, QWidget* parent) : QWidget(parent), message(text) {
    setObjectName(QStringLiteral("Marquee"));
    setAttribute(Qt::WA_StyledBackground, true);
    QFont f(QStringLiteral("VT323"));
    f.setPixelSize(22);
    setFont(f);
    setFixedHeight(32);
    timer.setInterval(30);
    connect(&timer, &QTimer::timeout, this, [this] {
        offset += 2;
        update();
    });
}

void MarqueeLabel::setText(const QString& text) {
    message = text;
    offset = 0;
    update();
}

QSize MarqueeLabel::sizeHint() const {
    return {400, 32};
}

void MarqueeLabel::showEvent(QShowEvent*) {
    timer.start();
}

void MarqueeLabel::hideEvent(QHideEvent*) {
    timer.stop();
}

void MarqueeLabel::paintEvent(QPaintEvent*) {
    QPainter p(this);
    QStyleOption opt;
    opt.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);

    const QString spaced = message + QStringLiteral("   \u2605   ");
    const int textWidth = QFontMetrics(font()).horizontalAdvance(spaced);
    if (textWidth <= 0) {
        return;
    }
    const int start = width() - (offset % (width() + textWidth));
    p.setPen(QColor(255, 60, 80));
    p.setFont(font());
    for (int x = start; x < width(); x += textWidth) {
        p.drawText(QRect(x, 0, textWidth, height()), Qt::AlignVCenter | Qt::AlignLeft, spaced);
    }
    if (start > 0) {
        p.drawText(QRect(start - textWidth, 0, textWidth, height()), Qt::AlignVCenter | Qt::AlignLeft, spaced);
    }
}
