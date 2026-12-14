#include "console.h"
#include <ctime>
#include <iomanip>
#include <iostream>

using namespace std;

void printBoard(const Hanoi& game) {
    const vector<vector<int>>& pegs = game.getPegs();
    for (size_t peg = 0; peg < pegs.size(); ++peg) {
        cout << "Стержень " << peg + 1 << " |";
        for (int disk : pegs[peg]) {
            cout << ' ' << disk;
        }
        cout << '\n';
    }
}

uint64_t saveGame(const string& login, GameConfig config, uint64_t moves, int minimum) {
    AddedGame result = addGame(login, config, moves, minimum);
    if (result.createdFile) {
        cout << "Создан файл games.bin.\n";
    }
    return result.id;
}

static const char* rulesName(uint32_t rules) {
    switch (static_cast<Rules>(rules)) {
    case Rules::Classic:
        return "Классика";
    case Rules::Adjacent:
        return "Соседние стержни";
    case Rules::SmallestRestricted:
        return "Ограничение малого кольца";
    }
    return "Неизвестный режим";
}

static void printHeader() {
    cout << "ID | Дата и время | Стержни | Кольца | Ходы / минимум | Режим\n";
}

void printRecord(const GameRecord& record) {
    time_t date = static_cast<time_t>(record.timestamp);
    cout << record.id << " | ";
    if (const tm* local = localtime(&date)) {
        cout << put_time(local, "%Y-%m-%d %H:%M");
    } else {
        cout << '?';
    }
    cout << " | " << record.pegs << " | " << record.disks
         << " | " << record.moves << " / " << record.minimum
         << " | " << rulesName(record.rules) << '\n';
}

static void printList(const GameList& games, const string& login, bool report) {
    if (games.emptyFile) {
        cout << "Файл " << (report ? "report.bin" : "games.bin") << " пуст.\n";
    } else if (games.records.empty()) {
        cout << "Нет записей для игрока " << login << ".\n";
    } else {
        printHeader();
        for (const GameRecord& record : games.records) {
            printRecord(record);
        }
    }
}

void printGames(const string& login, bool report) {
    printList(loadGames(login, report), login, report);
}

void printSortedGames(const string& login, int field, bool descending) {
    GameList games = loadGames(login, false);
    sortGames(games.records, field, descending);
    printList(games, login, false);
}

void printStats(const string& login, GameConfig config) {
    GameStats stats = getStats(login, config);
    if (stats.count == 0) {
        cout << "Нет партий с выбранными параметрами.\n";
    } else {
        cout << "Партий: " << stats.count << " | Лучший результат: " << stats.best << '\n';
    }
}
