#pragma once

#include "auth.h"

#include <QWidget>
#include <array>

class BoardWidget;
class QLabel;
class QLineEdit;
class QPushButton;

class AuthPage : public QWidget {
    Q_OBJECT

public:
    explicit AuthPage(QWidget* parent = nullptr);
    ~AuthPage() override;
    void showLogin();

signals:
    void signedIn(const QString& login);

private:
    enum class Mode { Login, Register, Confirm };
    void selectPeg(int peg);
    void submit();
    void switchForm();
    void setMode(Mode next);
    void resetMoves();
    void undoMove();
    void refreshMoves();
    bool matchesSavedPrefix() const;
    std::size_t firstDifferentMove() const;
    bool showMismatch();
    void clearSavedSequence();

    QLineEdit* login;
    QLabel* title;
    QLabel* instructions;
    QLabel* count;
    QLabel* status;
    QPushButton* submitButton;
    QPushButton* switchButton;
    QPushButton* undoButton;
    QPushButton* showMoves;
    QLineEdit* history;
    BoardWidget* board;
    Hanoi position{authConfig};
    Mode mode = Mode::Login;
    int selected = -1;
    std::array<char, maxSecretMoves * 3> sequence{};
    std::array<char, maxSecretMoves * 3> savedSequence{};
    std::size_t savedSize = 0;
};
