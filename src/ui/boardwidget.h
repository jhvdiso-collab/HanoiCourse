#pragma once

#include <QWidget>

class Hanoi;

class BoardWidget : public QWidget {
    Q_OBJECT

public:
    explicit BoardWidget(QWidget* parent = nullptr);
    void showPosition(const Hanoi& position, int selected, bool interactive);

signals:
    void pegClicked(int peg);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    const Hanoi* game = nullptr;
    int selectedPeg = -1;
    bool acceptsMoves = false;
};
