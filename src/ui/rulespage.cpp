#include "rulespage.h"
#include "widgets.h"
#include "auth.h"

#include <QFrame>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

using namespace std;

static QLabel* heading(const QString& text, const char* name) {
    QLabel* label = makeLabel(text, name);
    label->setWordWrap(true);
    return label;
}

static void addSection(QVBoxLayout* page, const QString& title, const QString& text) {
    QVBoxLayout* layout = addPanel(page, 16, 12, 14);
    layout->addWidget(heading(title, "sectionTitle"));
    QLabel* body = new QLabel(text);
    body->setTextFormat(Qt::PlainText);
    body->setWordWrap(true);
    layout->addWidget(body);
}

QWidget* createRulesPage() {
    QWidget* page = new QWidget;
    page->setObjectName("rules");
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(26, 22, 26, 22);
    layout->setSpacing(14);
    layout->addWidget(heading(QObject::tr("Правила игры"), "pageTitle"));

    QScrollArea* scroll = new QScrollArea;
    scroll->setObjectName("rulesScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidgetResizable(true);
    QWidget* content = new QWidget;
    content->setObjectName("rulesContent");
    QVBoxLayout* sections = new QVBoxLayout(content);
    sections->setContentsMargins(0, 0, 8, 0);
    sections->setSpacing(12);
    addSection(sections, QObject::tr("Как перемещать кольца"),
        QObject::tr("В начале все кольца на первом стержне. Нажмите на стержень с кольцом, "
                    "затем на стержень назначения. За ход переносится только верхнее кольцо. "
                    "Большое кольцо нельзя класть на меньшее. Недопустимый ход не учитывается."));
    addSection(sections, QObject::tr("Режимы и условия победы"),
        QObject::tr("Классический режим. Перенесите всю башню на любой другой стержень. "
                    "Доступно от 3 до 6 стержней.\n\n"
                    "Соседние ходы. Перенесите башню на третий стержень. Ходы разрешены "
                    "только между соседними стержнями.\n\n"
                    "Малое кольцо. Перенесите башню на третий стержень. Самое маленькое "
                    "кольцо нельзя класть на средний стержень.\n\n"
                    "В двух дополнительных режимах всегда три стержня. В каждом режиме можно выбрать от 1 до 8 колец."));
    addSection(sections, QObject::tr("Минимум ходов"),
        QObject::tr("Программа находит кратчайшее решение для выбранной конфигурации "
                    "поиском в ширину (BFS). После победы можно сравнить свой результат с этим минимумом."));
    addSection(sections, QObject::tr("Вход в учётную запись"),
        QObject::tr("Секрет состоит из %1–%2 допустимых ходов. При входе и регистрации используется "
                    "классическая раскладка с %3 стержнями и %4 кольцами. При регистрации повторите "
                    "последовательность с начальной раскладки.\n\n"
                    "Программа хранит хеш секрета, полученный с помощью Argon2id. Этот алгоритм "
                    "усложняет подбор секрета. Случайная соль хранится вместе с хешем, чтобы одинаковые "
                    "последовательности у разных игроков давали разные хеши.")
            .arg(minSecretMoves).arg(maxSecretMoves).arg(authConfig.pegs).arg(authConfig.disks));
    sections->addStretch();
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);
    return page;
}
