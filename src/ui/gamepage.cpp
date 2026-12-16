#include "gamepage.h"
#include "widgets.h"
#include "configwidget.h"
#include "boardwidget.h"
#include "solver.h"
#include "storage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <exception>
#include <utility>

using namespace std;

GamePage::GamePage(QWidget* parent) : QWidget(parent) {
    setObjectName("game");
    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(26, 22, 26, 22);
    page->setSpacing(14);

    page->addWidget(makeLabel(tr("Новая игра"), "pageTitle"));

    QVBoxLayout* setup = addPanel(page, 16, 12, 12);
    settings = new ConfigWidget(nullptr, true);
    setup->addWidget(settings);
    goal = makeLabel({}, "goal");
    goal->setWordWrap(true);
    setup->addWidget(goal);

    QVBoxLayout* gameLayout = addPanel(page, 16, 12, 12, 1);
    QHBoxLayout* metrics = new QHBoxLayout;
    metrics->addWidget(makeLabel(tr("Игровое поле"), "sectionTitle"));
    metrics->addStretch();
    metrics->addWidget(new QLabel(tr("Ходы")));
    moves = makeLabel({}, "moves");
    metrics->addWidget(moves);
    metrics->addSpacing(14);
    metrics->addWidget(new QLabel(tr("Минимум")));
    minimum = makeLabel({}, "minimum");
    metrics->addWidget(minimum);
    gameLayout->addLayout(metrics);
    board = new BoardWidget;
    gameLayout->addWidget(board, 1);
    status = makeLabel({}, "status");
    status->setWordWrap(true);
    gameLayout->addWidget(status);

    QHBoxLayout* actions = new QHBoxLayout;
    start = makeButton(tr("Начать партию"), "start");
    actions->addWidget(start);
    abort = makeButton(tr("Прервать партию"), "abort");
    actions->addWidget(abort);
    retry = makeButton(tr("Повторить сохранение"), "retrySave");
    retry->hide();
    actions->addWidget(retry);
    actions->addStretch();
    page->addLayout(actions);

    connect(settings, &ConfigWidget::changed, this, &GamePage::updatePreview);
    connect(start, &QPushButton::clicked, this, &GamePage::startGame);
    connect(abort, &QPushButton::clicked, this, &GamePage::confirmAbort);
    connect(board, &BoardWidget::pegClicked, this, &GamePage::selectPeg);
    connect(retry, &QPushButton::clicked, this, &GamePage::saveResult);
    setPlaying(false);
    updatePreview();
}

void GamePage::updatePreview() {
    GameConfig config = settings->config();
    if (config.rules == Rules::Classic) {
        goal->setText(tr("Цель — собрать башню на любом стержне, кроме первого."));
    } else if (config.rules == Rules::Adjacent) {
        goal->setText(tr("Цель — третий стержень. Ходы только между соседними стержнями."));
    } else {
        goal->setText(tr("Цель — третий стержень. Малое кольцо нельзя класть на средний."));
    }
    selected = -1;
    game.emplace(config);
    board->showPosition(*game, selected, false);
    moves->setText("0");
    minimum->setText("—");
    status->setText(tr("Выберите параметры и начните партию."));
}

void GamePage::startGame() {
    if (player.empty() || playing || pendingResult) return;
    try {
        const GameConfig config = settings->config();
        Hanoi initial(config);
        best = minimumMoves(config);
        game = std::move(initial);
    } catch (const exception& error) {
        status->setText(tr("Не удалось начать партию. %1").arg(QString::fromUtf8(error.what())));
        return;
    }
    selected = -1;
    moves->setText("0");
    minimum->setText(QString::number(best));
    status->setText(tr("Выберите стержень с кольцом."));
    setPlaying(true);
    board->showPosition(*game, selected, true);
}

void GamePage::selectPeg(int peg) {
    if (player.empty() || !playing) return;
    if (selected == -1) {
        if (game->getPegs()[peg].empty()) {
            status->setText(tr("На этом стержне нет колец. Выберите другой."));
            return;
        }
        selected = peg;
        status->setText(tr("Стержень %1 выбран. Укажите, куда перенести кольцо.").arg(peg + 1));
    } else {
        const char* error = game->move(selected, peg);
        selected = -1;
        if (error) {
            status->setText(QString::fromUtf8(error));
        } else {
            moves->setText(QString::number(game->moves()));
            if (game->won()) {
                pendingResult = true;
                setPlaying(false);
                saveResult();
            } else {
                status->setText(tr("Выберите стержень с кольцом."));
            }
        }
    }
    board->showPosition(*game, selected, playing);
}

void GamePage::setPlaying(bool active) {
    playing = active;
    start->setVisible(!pendingResult);
    abort->setVisible(!pendingResult);
    start->setEnabled(!active && !pendingResult && !player.empty());
    abort->setEnabled(active);
    settings->setEditable(!active && !pendingResult && !player.empty());
}

void GamePage::saveResult() {
    if (!pendingResult || player.empty()) return;
    const QString result = tr("Победа! Ходов — %1. Минимум — %2.").arg(game->moves()).arg(best);
    try {
        addGame(player, settings->config(), game->moves(), best);
    } catch (const exception& error) {
        status->setText(result + tr(" Не удалось сохранить результат. %1")
                                     .arg(QString::fromUtf8(error.what())));
        retry->show();
        return;
    }
    pendingResult = false;
    retry->hide();
    setPlaying(false);
    status->setText(result + tr(" Результат сохранён."));
    emit resultSaved();
}

void GamePage::setUser(const string& login) {
    player = login;
    pendingResult = false;
    retry->hide();
    settings->reset();
    setPlaying(false);
    updatePreview();
}

bool GamePage::confirmLeave() {
    if (!pendingResult) return confirmAbort();
    QMessageBox dialog(QMessageBox::Warning, tr("Результат не сохранён"),
                       tr("Покинуть игру без сохранения результата?"),
                       QMessageBox::Yes | QMessageBox::No, this);
    dialog.button(QMessageBox::Yes)->setText(tr("Покинуть игру"));
    dialog.button(QMessageBox::No)->setText(tr("Остаться"));
    dialog.setDefaultButton(QMessageBox::No);
    return dialog.exec() == QMessageBox::Yes;
}

bool GamePage::confirmAbort() {
    if (!playing) return true;
    QMessageBox dialog(QMessageBox::Question, tr("Прервать партию"),
                       tr("Завершить текущую партию?"), QMessageBox::Yes | QMessageBox::No, this);
    dialog.button(QMessageBox::Yes)->setText(tr("Прервать партию"));
    dialog.button(QMessageBox::No)->setText(tr("Продолжить игру"));
    dialog.setDefaultButton(QMessageBox::No);
    if (dialog.exec() != QMessageBox::Yes) {
        return false;
    }
    setPlaying(false);
    updatePreview();
    status->setText(tr("Партия прервана."));
    return true;
}
