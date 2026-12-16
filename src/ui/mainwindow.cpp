#include "mainwindow.h"
#include "widgets.h"
#include "gamepage.h"
#include "authpage.h"
#include "historypage.h"
#include "statspage.h"
#include "rulespage.h"

#include <QButtonGroup>
#include <QCloseEvent>
#include <QFrame>
#include <QFile>
#include <QResource>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

using namespace std;

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(tr("HanoiTowers — Ханойские башни"));
    resize(1080, 700);
    QWidget* central = new QWidget;
    central->setObjectName("shell");
    setCentralWidget(central);
    QVBoxLayout* shell = new QVBoxLayout(central);
    shell->setContentsMargins(0, 0, 0, 0);
    session = new QStackedWidget;
    shell->addWidget(session);
    auth = new AuthPage;
    session->addWidget(auth);
    playerPage = new QWidget;
    session->addWidget(playerPage);
    QHBoxLayout* layout = new QHBoxLayout(playerPage);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    QFrame* sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    QVBoxLayout* menu = new QVBoxLayout(sidebar);
    menu->setContentsMargins(6, 25, 6, 19);
    menu->setSpacing(7);
    menu->addWidget(makeLabel(tr("HanoiTowers"), "brand"));
    currentUser = new QLabel;
    currentUser->setTextFormat(Qt::PlainText);
    currentUser->setObjectName("currentUser");
    currentUser->setWordWrap(true);
    currentUser->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    menu->addWidget(currentUser);
    menu->addSpacing(20);
    layout->addWidget(sidebar);

    pages = new QStackedWidget;
    pages->setObjectName("playerPages");
    layout->addWidget(pages, 1);
    game = new GamePage;
    pages->addWidget(game);

    history = new HistoryPage;
    pages->addWidget(history);
    stats = new StatsPage;
    pages->addWidget(stats);
    QWidget* rules = createRulesPage();
    pages->addWidget(rules);

    QButtonGroup* navigation = new QButtonGroup(this);
    const QList<QWidget*> sections{game, history, stats, rules};
    const QStringList titles{tr("Новая игра"), tr("История партий"), tr("Статистика"), tr("Правила игры")};
    for (int i = 0; i < sections.size(); ++i) {
        QWidget* page = sections[i];
        QPushButton* button = new QPushButton(titles[i]);
        button->setObjectName(page->objectName());
        button->setProperty("nav", true);
        button->setCheckable(true);
        navigation->addButton(button, pages->indexOf(page));
        if (page == game) {
            gameButton = button;
            button->setChecked(true);
        }
        menu->addWidget(button);
    }
    connect(navigation, &QButtonGroup::idClicked, this, &MainWindow::showPlayerPage);

    connect(game, &GamePage::resultSaved, history, &HistoryPage::refresh);
    menu->addStretch();
    QPushButton* logout = makeButton(tr("Выход из учётной записи"), "logout");
    logout->setProperty("nav", true);
    menu->addWidget(logout);

    connect(auth, &AuthPage::signedIn, this, &MainWindow::signIn);
    connect(logout, &QPushButton::clicked, this, &MainWindow::signOut);

    Q_INIT_RESOURCE(theme);
    QFile theme(":/hanoi/theme.qss");
    if (theme.open(QIODevice::ReadOnly)) setStyleSheet(QString::fromUtf8(theme.readAll()));
}

void MainWindow::showPlayerPage(int index) {
    pages->setCurrentIndex(index);
    if (pages->currentWidget() == history) {
        history->refresh();
    } else if (pages->currentWidget() == stats) {
        stats->refresh();
    }
}

void MainWindow::signIn(const QString& name) {
    QString wrapped = name;
    for (qsizetype i = ((name.size() - 1) / 8) * 8; i > 0; i -= 8) {
        wrapped.insert(i, QChar(0x200b));
    }
    currentUser->setText(tr("Игрок: %1").arg(wrapped));
    currentUser->setAccessibleName(tr("Игрок: %1").arg(name));
    const string login = name.toStdString();
    game->setUser(login);
    history->setUser(login);
    stats->setUser(login);
    pages->setCurrentWidget(game);
    gameButton->setChecked(true);
    session->setCurrentWidget(playerPage);
}

void MainWindow::signOut() {
    if (!game->confirmLeave()) return;
    game->setUser({});
    history->setUser({});
    stats->setUser({});
    currentUser->clear();
    currentUser->setAccessibleName({});
    auth->showLogin();
    session->setCurrentWidget(auth);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (session->currentWidget() == auth || game->confirmLeave()) {
        event->accept();
    } else {
        event->ignore();
    }
}
