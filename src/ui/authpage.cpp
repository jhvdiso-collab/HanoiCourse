#include "authpage.h"
#include "widgets.h"
#include "boardwidget.h"
#include "login.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <sodium.h>
#include <utility>

using namespace std;

AuthPage::AuthPage(QWidget* parent) : QWidget(parent) {
    setObjectName("auth");
    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(26, 22, 26, 22);
    page->setSpacing(14);

    title = makeLabel({}, "pageTitle");
    page->addWidget(title);

    QVBoxLayout* fields = addPanel(page, 16, 12, 12);
    QLabel* caption = new QLabel(tr("Логин"));
    login = new QLineEdit;
    login->setObjectName("loginInput");
    login->setPlaceholderText(tr("До 31 символа. Латиница, цифры, подчёркивание и дефис"));
    login->setMaxLength(128);
    caption->setBuddy(login);
    fields->addWidget(caption);
    fields->addWidget(login);

    QVBoxLayout* secretLayout = addPanel(page, 16, 12, 12, 1);
    QHBoxLayout* header = new QHBoxLayout;
    header->addWidget(makeLabel(tr("Секретная последовательность"), "sectionTitle"));
    header->addStretch();
    count = makeLabel({}, "secretCount");
    header->addWidget(count);
    secretLayout->addLayout(header);

    instructions = makeLabel({}, "secretInstructions");
    instructions->setWordWrap(true);
    secretLayout->addWidget(instructions);
    board = new BoardWidget;
    board->setObjectName("authBoard");
    board->setMinimumHeight(160);
    secretLayout->addWidget(board, 1);
    status = makeLabel({}, "authStatus");
    status->setWordWrap(true);
    secretLayout->addWidget(status);

    QHBoxLayout* tools = new QHBoxLayout;
    undoButton = makeButton(tr("Отменить ход"), "undoSecret");
    showMoves = makeButton(tr("Показать ходы"), "showSecretMoves");
    showMoves->setCheckable(true);
    showMoves->setToolTip(tr("Показывает введённые ходы. При подтверждении подсказывает следующий ход. Не показывайте посторонним."));
    history = new QLineEdit;
    history->setObjectName("secretHistory");
    history->setReadOnly(true);
    history->setPlaceholderText(tr("Введённые ходы"));
    history->setAccessibleName(tr("Введённые ходы"));
    QSizePolicy historySize = history->sizePolicy();
    historySize.setRetainSizeWhenHidden(true);
    history->setSizePolicy(historySize);
    tools->addWidget(undoButton);
    tools->addWidget(showMoves);
    tools->addWidget(history, 1);
    secretLayout->addLayout(tools);

    QHBoxLayout* actions = new QHBoxLayout;
    submitButton = makeButton({}, "submitAuth");
    actions->addWidget(submitButton);
    QPushButton* reset = makeButton(tr("Сбросить ходы"), "resetSecret");
    actions->addWidget(reset);
    actions->addStretch();
    switchButton = makeButton({}, "switchAuth");
    actions->addWidget(switchButton);
    page->addLayout(actions);

    connect(board, &BoardWidget::pegClicked, this, &AuthPage::selectPeg);
    connect(reset, &QPushButton::clicked, this, &AuthPage::resetMoves);
    connect(undoButton, &QPushButton::clicked, this, &AuthPage::undoMove);
    connect(showMoves, &QPushButton::clicked, this, &AuthPage::refreshMoves);
    connect(submitButton, &QPushButton::clicked, this, &AuthPage::submit);
    connect(switchButton, &QPushButton::clicked, this, &AuthPage::switchForm);
    showLogin();
}

AuthPage::~AuthPage() {
    history->clear();
    instructions->clear();
    sodium_memzero(sequence.data(), sequence.size());
    clearSavedSequence();
}

void AuthPage::switchForm() {
    if (mode == Mode::Login) {
        setMode(Mode::Register);
    } else {
        showLogin();
    }
}

void AuthPage::showLogin() {
    login->clear();
    setMode(Mode::Login);
    login->setFocus();
}

void AuthPage::clearSavedSequence() {
    sodium_memzero(savedSequence.data(), savedSequence.size());
    savedSize = 0;
}

void AuthPage::setMode(Mode next) {
    mode = next;
    if (mode != Mode::Confirm) clearSavedSequence();
    login->setReadOnly(mode == Mode::Confirm);
    if (mode == Mode::Confirm) {
        title->setText(tr("Подтверждение секрета"));
        submitButton->setText(tr("Создать учётную запись"));
    } else {
        title->setText(mode == Mode::Login ? tr("Вход") : tr("Регистрация"));
        submitButton->setText(mode == Mode::Login ? tr("Войти") : tr("Продолжить"));
    }
    switchButton->setText(mode == Mode::Login ? tr("Регистрация") : tr("Вернуться ко входу"));
    resetMoves();
}

void AuthPage::resetMoves() {
    sodium_memzero(sequence.data(), sequence.size());
    position = Hanoi(authConfig);
    selected = -1;
    showMoves->setChecked(false);
    refreshMoves();
    status->setText(tr("Выберите стержень с кольцом."));
    board->showPosition(position, selected, true);
}

void AuthPage::refreshMoves() {
    const size_t size = position.moves() * 3;
    count->setText(tr("%1 из %2").arg(position.moves()).arg(maxSecretMoves));
    undoButton->setEnabled(size != 0);
    const bool visible = showMoves->isChecked();
    showMoves->setText(visible ? tr("Скрыть ходы") : tr("Показать ходы"));
    QString text;
    if (visible) {
        for (size_t i = 0; i < size; i += 3) {
            if (i != 0) text += "  ";
            text += QChar::fromLatin1(sequence[i]);
            text += QStringLiteral("→");
            text += QChar::fromLatin1(sequence[i + 1]);
        }
    }
    history->setText(text);
    history->setCursorPosition(text.size());
    history->setVisible(visible);

    if (mode != Mode::Confirm) {
        instructions->setText(tr("Сделайте от 12 до 64 ходов. Сначала выберите исходный стержень, затем целевой."));
    } else if (!visible) {
        instructions->setText(tr("Повторите те же ходы. Все кольца снова на первом стержне."));
    } else if (!matchesSavedPrefix()) {
        constexpr int charsPerMove = 5; // «1→2» и два пробела между ходами.
        history->setCursorPosition(static_cast<int>(firstDifferentMove() * charsPerMove));
        instructions->setText(tr("Ходы отличаются. Отмените ошибочные ходы или сбросьте ввод."));
    } else if (size == savedSize) {
        instructions->setText(tr("Последовательности совпадают. Можно создать учётную запись."));
    } else {
        instructions->setText(tr("Следующий ход: %1→%2.")
                                  .arg(QChar::fromLatin1(savedSequence[size]))
                                  .arg(QChar::fromLatin1(savedSequence[size + 1])));
    }
}

bool AuthPage::matchesSavedPrefix() const {
    const size_t size = position.moves() * 3;
    return size <= savedSize && sodium_memcmp(sequence.data(), savedSequence.data(), size) == 0;
}

size_t AuthPage::firstDifferentMove() const {
    const size_t size = position.moves() * 3;
    size_t offset = 0;
    while (offset < size && offset < savedSize &&
           sodium_memcmp(sequence.data() + offset, savedSequence.data() + offset, 3) == 0) {
        offset += 3;
    }
    return offset / 3;
}

bool AuthPage::showMismatch() {
    if (mode != Mode::Confirm || matchesSavedPrefix()) return false;
    status->setText(tr("Ходы не совпадают. Первое отличие — ход %1.").arg(firstDifferentMove() + 1));
    return true;
}

void AuthPage::undoMove() {
    if (position.moves() == 0) return;
    const size_t last = (position.moves() - 1) * 3;
    Hanoi restored(authConfig);
    for (size_t i = 0; i < last; i += 3) {
        restored.move(sequence[i] - '1', sequence[i + 1] - '1');
    }
    position = std::move(restored);
    sodium_memzero(sequence.data() + last, 3);
    selected = -1;
    refreshMoves();
    if (!showMismatch()) {
        status->setText(tr("Последний ход отменён. Выберите стержень с кольцом."));
    }
    board->showPosition(position, selected, true);
}

void AuthPage::selectPeg(int peg) {
    if (position.moves() >= maxSecretMoves) {
        status->setText(tr("Достигнут предел: 64 хода."));
        return;
    }
    if (selected == -1) {
        if (position.getPegs()[peg].empty()) {
            status->setText(tr("На этом стержне нет колец."));
            return;
        }
        selected = peg;
        status->setText(tr("Выберите стержень назначения."));
    } else {
        const size_t offset = position.moves() * 3;
        const char* error = position.move(selected, peg);
        if (error) {
            status->setText(QString::fromUtf8(error));
        } else {
            sequence[offset] = char('1' + selected);
            sequence[offset + 1] = char('1' + peg);
            sequence[offset + 2] = ' ';
            refreshMoves();
            if (!showMismatch()) status->setText(tr("Выберите стержень с кольцом."));
        }
        selected = -1;
    }
    board->showPosition(position, selected, true);
}

void AuthPage::submit() {
    const QString name = login->text();
    const string user = name.toStdString();
    const string_view current(sequence.data(), position.moves() * 3);
    const QString invalid = tr("Неверный логин или секретная последовательность.");
    if (mode == Mode::Login) {
        bool accepted = false;
        QString message = invalid;
        try {
            accepted = authenticate(user, current);
        } catch (const exception& error) {
            message = tr("Ошибка входа. %1").arg(QString::fromUtf8(error.what()));
        }
        if (accepted) {
            showLogin();
            emit signedIn(name);
        } else {
            resetMoves();
            status->setText(message);
        }
        return;
    }

    if (!validLogin(user)) {
        status->setText(tr("Недопустимый логин. Используйте от 1 до 31 символа. Разрешены латинские буквы, цифры, подчёркивание и дефис."));
        return;
    }
    if (showMismatch()) return;
    if (mode == Mode::Confirm && current.size() != savedSize) {
        status->setText(tr("Повторите все ходы секретной последовательности."));
        return;
    }
    if (position.moves() < minSecretMoves) {
        status->setText(tr("Нужно выполнить не менее 12 ходов."));
        return;
    }
    if (mode == Mode::Register) {
        savedSequence = sequence;
        savedSize = current.size();
        setMode(Mode::Confirm);
        return;
    }

    try {
        registerUser(user, string_view(savedSequence.data(), savedSize), current);
    } catch (const exception& error) {
        setMode(Mode::Register);
        status->setText(tr("%1 Введите секрет заново, затем повторите его.")
                            .arg(QString::fromUtf8(error.what())));
        return;
    }
    setMode(Mode::Login);
    status->setText(tr("Учётная запись создана. Введите секрет для входа."));
}
