#pragma once

#include <QMainWindow>

class GamePage;
class AuthPage;
class HistoryPage;
class StatsPage;
class QLabel;
class QPushButton;
class QStackedWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void showPlayerPage(int index);
    void signIn(const QString& name);
    void signOut();

    GamePage* game;
    AuthPage* auth;
    HistoryPage* history;
    StatsPage* stats;
    QStackedWidget* session;
    QStackedWidget* pages;
    QWidget* playerPage;
    QLabel* currentUser;
    QPushButton* gameButton;
};
