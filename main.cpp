#include "auth.h"
#include "console.h"
#include "database_lock.h"
#include "hanoi.h"
#include "solver.h"
#include "storage.h"
#include <charconv>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sodium.h>
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>

using namespace std;

struct EndOfInput {};
struct Cancelled {};

static constexpr uint64_t maxNumber = numeric_limits<uint64_t>::max();

static string ask(const char* prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) throw EndOfInput{};
    return line;
}

struct SecretLine {
    string value;

    ~SecretLine() {
        sodium_memzero(value.data(), value.size());
    }
};

static void askSecret(const char* prompt, SecretLine& secret) {
    if (!isatty(STDIN_FILENO)) {
        cout << prompt << flush;
        if (!getline(cin, secret.value)) throw EndOfInput{};
        return;
    }
    termios old{};
    if (tcgetattr(STDIN_FILENO, &old) != 0) throw runtime_error("Ошибка терминала.");
    termios settings = old;
    settings.c_lflag &= ~static_cast<tcflag_t>(ECHO);
    if (tcsetattr(STDIN_FILENO, TCSANOW, &settings) != 0) {
        throw runtime_error("Не удалось скрыть ввод.");
    }
    try {
        cout << prompt << flush;
        if (!getline(cin, secret.value)) throw EndOfInput{};
    } catch (...) {
        tcsetattr(STDIN_FILENO, TCSANOW, &old);
        throw;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &old);
    cout << '\n';
}

static uint64_t number(const char* prompt, uint64_t low, uint64_t high,
                       int fallback = -1, bool canCancel = false) {
    while (true) {
        istringstream input(ask(prompt));
        string token;
        string extra;
        if (!(input >> token) && fallback >= 0) {
            return static_cast<uint64_t>(fallback);
        }

        uint64_t value = 0;
        const from_chars_result parsed = from_chars(token.data(), token.data() + token.size(), value);
        if (!token.empty() && parsed.ec == errc{} &&
            parsed.ptr == token.data() + token.size() && !(input >> extra)) {
            if (value == 0 && canCancel) {
                throw Cancelled{};
            }
            if (value >= low && value <= high) {
                return value;
            }
        }
        cout << "Введи целое число от " << low << " до " << high << '.';
        if (canCancel) {
            cout << " Для отмены введи 0.";
        }
        cout << '\n';
    }
}

static GameConfig config(bool canCancel = false) {
    cout << "1. Классика\n2. Ходы только между соседними стержнями\n"
            "3. Самое маленькое кольцо нельзя класть на средний стержень\n";
    if (canCancel) {
        cout << "Введи 0 в любом поле, чтобы отменить операцию.\n";
    }
    const Rules rules = static_cast<Rules>(number("Правила: ", 1, 3, -1, canCancel));
    int pegs = 3;
    if (rules == Rules::Classic) {
        pegs = static_cast<int>(number("Число стержней (3–6): ", 3, 6, -1, canCancel));
    }
    const int disks = static_cast<int>(number("Число колец (Enter — 8): ",
                                             1, 8, 8, canCancel));
    return {pegs, disks, rules};
}

static void play(const string& login) {
    GameConfig settings = config();
    Hanoi game(settings);
    int minimum = minimumMoves(settings);
    if (settings.rules == Rules::Classic) {
        cout << "Собери башню на любом стержне, кроме первого.\n";
    } else {
        cout << "Собери башню на третьем стержне.\n";
    }
    cout << "Введи номера двух стержней. 0 0 — выход из партии.\n";

    while (!game.won()) {
        printBoard(game);
        cout << "Ходов: " << game.moves() << '\n';
        istringstream input(ask("Ход: "));
        int from, to;
        string extra;
        if (!(input >> from >> to) || input >> extra) {
            cout << "Нужно ввести два целых числа.\n";
            continue;
        }
        if (from == 0 && to == 0) return;
        if (from < 1 || to < 1 || from > settings.pegs || to > settings.pegs) {
            cout << "Укажи существующие стержни.\n";
            continue;
        }
        if (const char* error = game.move(from - 1, to - 1)) {
            cout << error << '\n';
        }
    }

    printBoard(game);
    cout << "Партия завершена. Ходов: " << game.moves() << ". Минимум: " << minimum << ".\n";
    uint64_t id = saveGame(login, settings, game.moves(), minimum);
    cout << "Сохранена партия №" << id << ".\n";
}

static void changeGame(const string& login, bool removeRecord) {
    const uint64_t id = number("ID партии (0 — отмена): ", 1, maxNumber, -1, true);
    GameRecord record{};
    if (!findGame(login, id, record)) {
        cout << "Запись не найдена.\n";
        return;
    }
    printRecord(record);

    bool changed;
    if (removeRecord) {
        number("Удалить запись? (1 — да, 0 — отмена): ", 1, 1, -1, true);
        changed = deleteGame(login, id);
    } else {
        cout << "Минимум ходов для этой партии: " << record.minimum << ".\n";
        const uint64_t moves = number("Новое число ходов (0 — отмена): ",
                                      record.minimum, maxNumber, -1, true);
        number("Сохранить изменение? (1 — да, 0 — отмена): ", 1, 1, -1, true);
        changed = editMoves(login, id, moves);
    }
    if (!changed) {
        cout << "Запись не найдена.\n";
    } else if (removeRecord) {
        cout << "Запись удалена.\n";
    } else {
        cout << "Запись обновлена.\n";
    }
}

static void databaseMenu(const string& login) {
    while (true) {
        cout << "\nБаза партий\n1. Показать партии\n2. Добавить запись\n3. Найти по ID\n"
                "4. Исправить число ходов\n5. Удалить запись\n6. Сортировать\n"
                "7. Фильтровать и создать report.bin\n8. Показать report.bin\n"
                "9. Статистика по конфигурации\n0. Назад\n";
        try {
            switch (number("> ", 0, 9)) {
            case 0:
                return;
            case 1:
                printGames(login, false);
                break;
            case 2: {
                const GameConfig settings = config(true);
                const int minimum = minimumMoves(settings);
                cout << "Минимум ходов: " << minimum << ".\n";
                const uint64_t moves = number("Число ходов (0 — отмена): ",
                                              minimum, maxNumber, -1, true);
                const uint64_t id = saveGame(login, settings, moves, minimum);
                cout << "Добавлена запись №" << id << ".\n";
                break;
            }
            case 3: {
                const uint64_t id = number("ID партии (0 — отмена): ", 1, maxNumber, -1, true);
                GameRecord record{};
                if (findGame(login, id, record)) {
                    printRecord(record);
                } else {
                    cout << "Запись не найдена.\n";
                }
                break;
            }
            case 4:
                changeGame(login, false);
                break;
            case 5:
                changeGame(login, true);
                break;
            case 6: {
                const int field = static_cast<int>(number(
                    "Поле (1 — ID, 2 — ходы, 3 — дата, 0 — отмена): ", 1, 3, -1, true));
                const bool descending = number(
                    "Порядок (1 — по возрастанию, 2 — по убыванию, 0 — отмена): ",
                    1, 2, -1, true) == 2;
                printSortedGames(login, field, descending);
                break;
            }
            case 7: {
                const size_t count = exportGames(login, config(true));
                cout << "Записей в report.bin: " << count << ".\n";
                printGames(login, true);
                break;
            }
            case 8:
                printGames(login, true);
                break;
            case 9:
                printStats(login, config(true));
                break;
            }
        } catch (const Cancelled&) {
            cout << "Операция отменена.\n";
        } catch (const exception& error) {
            cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

static void playerMenu(const string& login) {
    while (true) {
        cout << "\nИгрок: " << login << "\n1. Новая партия\n2. База партий\n"
                "0. Выйти из учётной записи\n";
        try {
            const uint64_t option = number("> ", 0, 2);
            if (option == 0) return;
            if (option == 1) play(login);
            if (option == 2) databaseMenu(login);
        } catch (const exception& error) {
            cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && string(argv[1]) == "--check") {
            for (int mode = 1; mode <= 3; ++mode) {
                int expected[] = {255, 6560, 4373};
                int actual = minimumMoves({3, 8, static_cast<Rules>(mode)});
                if (actual != expected[mode - 1]) return 1;
                cout << "Режим " << mode << " | 8 колец | минимум: " << actual << '\n';
            }
            if (minimumMoves({4, 8, Rules::Classic}) != 33) return 1;
            cout << "Классика | 4 стержня | 8 колец | минимум: 33\n";
            return 0;
        }
        if (argc != 1) {
            cerr << "Использование: ./hanoi [--check]\n";
            return 1;
        }

        umask(0077);
        DatabaseLock lock;
        initAuth();
        cout << "=== Ханойские башни ===\n";
        while (true) {
            cout << "\n1. Регистрация\n2. Вход\n0. Выход\n";
            try {
                int option = number("> ", 0, 2);
                if (option == 0) return 0;
                string login = ask("Логин: ");
                cout << "Секрет: 12–64 хода через пробел, например 13 12 32.\n"
                        "Четыре кольца на первом стержне, классические правила.\n";
                bool accepted = false;
                {
                    SecretLine secret;
                    askSecret("Последовательность: ", secret);
                    if (option == 1) {
                        SecretLine confirmation;
                        askSecret("Повтори последовательность: ", confirmation);
                        registerUser(login, secret.value, confirmation.value);
                    } else {
                        accepted = authenticate(login, secret.value);
                    }
                }
                if (option == 1) {
                    cout << "Учётная запись создана.\n";
                } else if (accepted) {
                    playerMenu(login);
                } else {
                    cout << "Логин или последовательность не совпадают.\n";
                }
            } catch (const exception& error) {
                cout << "Ошибка: " << error.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        return 0;
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
