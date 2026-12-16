#include "boardwidget.h"
#include "hanoi.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <array>

using namespace std;

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setObjectName("board");
    setMinimumSize(320, 205);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAccessibleName(tr("Игровое поле"));
}

void BoardWidget::showPosition(const Hanoi& position, int selected, bool interactive) {
    game = &position;
    selectedPeg = selected;
    acceptsMoves = interactive;
    setCursor(interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#f5f8f6"));
    painter.drawRoundedRect(rect(), 16, 16);
    if (!game) return;

    static const array<QColor, 8> colors{
        QColor("#dda464"), QColor("#b9819a"), QColor("#8e87b9"), QColor("#6f9dc1"),
        QColor("#79ad9d"), QColor("#557fa0"), QColor("#43847e"), QColor("#305c66")
    };

    const vector<vector<int>>& pegs = game->getPegs();
    const qreal column = width() / qreal(pegs.size());
    const int labelHeight = fontMetrics().height() + 10;
    const qreal base = height() - labelHeight - 14;
    const qreal ringHeight = min({(base - 28) / 8, column * 0.21, 28.0});
    const qreal top = base - 8 * ringHeight - 12;
    const qreal maxDiskWidth = column * 0.77;

    for (size_t peg = 0; peg < pegs.size(); ++peg) {
        const qreal left = peg * column;
        const qreal center = left + column / 2;
        const bool selected = int(peg) == selectedPeg;

        painter.setPen(Qt::NoPen);
        if (selected) {
            painter.setBrush(QColor("#e0eee8"));
            painter.drawRoundedRect(QRectF(left + 5, 6, column - 10, height() - 12), 12, 12);
        }
        painter.setBrush(QColor(selected ? "#38766b" : "#b8c8c0"));
        painter.drawRoundedRect(QRectF(center - 3, top, 6, base - top), 3, 3);
        painter.setBrush(QColor(selected ? "#38766b" : "#869d94"));
        painter.drawRoundedRect(QRectF(center - maxDiskWidth / 2, base,
                                      maxDiskWidth, 6), 3, 3);

        qreal y = base;
        for (int disk : pegs[peg]) {
            y -= ringHeight;
            const qreal diskWidth = maxDiskWidth * (0.28 + 0.09 * disk);
            painter.setBrush(colors[disk - 1]);
            painter.drawRoundedRect(QRectF(center - diskWidth / 2, y + 2,
                                          diskWidth, ringHeight - 2), 5, 5);
        }
        painter.setPen(QColor(selected ? "#215849" : "#53675e"));
        painter.drawText(QRectF(left, base + 9, column, labelHeight),
                         Qt::AlignCenter, QString::number(peg + 1));
    }
}

void BoardWidget::mousePressEvent(QMouseEvent* event) {
    if (!acceptsMoves || event->button() != Qt::LeftButton ||
        !QRectF(rect()).contains(event->position()) || event->position().x() >= width()) {
        return;
    }
    const int count = int(game->getPegs().size());
    emit pegClicked(int(event->position().x() * count / width()));
}
