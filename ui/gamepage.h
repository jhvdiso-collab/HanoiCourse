#pragma once

#include "hanoi.h"

#include <QWidget>
#include <optional>
#include <string>

class BoardWidget;
class ConfigWidget;
class QLabel;
class QPushButton;

class GamePage : public QWidget {
    Q_OBJECT
public:
    explicit GamePage(QWidget* parent = nullptr);
    void setUser(const std::string& login);
    bool confirmLeave();

signals:
    void resultSaved();

private:
    void updatePreview();
    void startGame();
    void selectPeg(int peg);
    void setPlaying(bool active);
    bool confirmAbort();
    void saveResult();

    ConfigWidget* settings;
    BoardWidget* board;
    QLabel* goal;
    QLabel* status;
    QLabel* moves;
    QLabel* minimum;
    QPushButton* start;
    QPushButton* abort;
    QPushButton* retry;
    std::string player;
    bool pendingResult = false;
    std::optional<Hanoi> game;
    int selected = -1;
    int best = 0;
    bool playing = false;
};
