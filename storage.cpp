#include "storage.h"
#include "solver.h"
#include "binary_io.h"

#include <algorithm>
#include <ctime>
#include <limits>
#include <vector>

using namespace std;

static const string gamesPath = "games.bin";
static const string reportPath = "report.bin";

// Для каждой допустимой конфигурации достаточно одного обхода BFS.
static int checkedMinimum(GameConfig config) {
    static int minima[3][4][8]{};
    int& value = minima[static_cast<int>(config.rules) - 1][config.pegs - 3][config.disks - 1];
    if (value == 0) value = minimumMoves(config);
    return value;
}

class GameReader {
    string path;
    ifstream input;
    uint64_t maxId = 0;
    size_t count = 0;

    // Старые файлы могут быть не упорядочены. Проверяем префикс без массива ID.
    void checkId(uint64_t id) const {
        if (id > maxId) return;
        ifstream previous = openBinaryInput(path);
        GameRecord earlier{};
        for (size_t i = 0; i < count; ++i) {
            if (!readRecord(previous, earlier, path) || earlier.id == id) {
                throw runtime_error("Нарушена уникальность ID в " + path + ".");
            }
        }
    }

public:
    explicit GameReader(const string& filename, bool allowMissing = false)
        : path(filename), input(openBinaryInput(path, allowMissing)) {}

    bool missing() const { return !input.is_open(); }

    bool read(GameRecord& record) {
        if (missing() || !readRecord(input, record, path)) return false;
        if (record.id == 0 || !validStoredLogin(record.login) ||
            record.moves < record.minimum || record.pegs > 6 || record.disks > 8 ||
            record.rules < 1 || record.rules > 3) {
            throw runtime_error("Нарушен формат " + path + ": неверные поля партии.");
        }
        GameConfig config{static_cast<int>(record.pegs), static_cast<int>(record.disks),
                          static_cast<Rules>(record.rules)};
        if (!validConfig(config) || record.minimum != static_cast<uint32_t>(checkedMinimum(config))) {
            throw runtime_error("Неверная конфигурация или минимум в " + path + ".");
        }
        time_t date = record.timestamp;
        if (record.timestamp < 0 || !localtime(&date)) {
            throw runtime_error("Неверное время партии в " + path + ".");
        }
        checkId(record.id);
        maxId = max(maxId, record.id);
        ++count;
        return true;
    }
};

static bool matches(const GameRecord& record, GameConfig config) {
    return record.pegs == static_cast<uint32_t>(config.pegs) &&
           record.disks == static_cast<uint32_t>(config.disks) &&
           record.rules == static_cast<uint32_t>(config.rules);
}

bool hasSavedGames(const string& login) {
    for (const string& path : {gamesPath, reportPath}) {
        GameReader input(path, true);
        GameRecord record{};
        while (input.read(record)) {
            if (login == record.login.data()) return true;
        }
    }
    return false;
}

bool findGame(const string& login, uint64_t id, GameRecord& result) {
    GameReader input(gamesPath);
    GameRecord record{};
    bool found = false;

    while (input.read(record)) {
        if (record.id == id && login == record.login.data()) {
            result = record;
            found = true;
        }
    }
    return found;
}

static bool rewriteGame(const string& login, uint64_t id,
                        bool removeRecord, uint64_t newMoves) {
    GameReader input(gamesPath);
    BinaryOutput output(gamesPath);
    GameRecord record{};
    bool found = false;

    while (input.read(record)) {
        if (record.id == id && login == record.login.data()) {
            found = true;
            if (removeRecord) {
                continue;
            }
            if (newMoves < record.minimum) {
                throw invalid_argument("Число ходов меньше минимума.");
            }
            record.moves = newMoves;
        }
        output.write(record);
    }

    if (found) {
        output.save();
    }
    return found;
}

bool editMoves(const string& login, uint64_t id, uint64_t moves) {
    return rewriteGame(login, id, false, moves);
}

bool deleteGame(const string& login, uint64_t id) {
    return rewriteGame(login, id, true, 0);
}

AddedGame addGame(const string& login, GameConfig config, uint64_t moves, int minimum) {
    if (!validLogin(login) || !validConfig(config) ||
        minimum != checkedMinimum(config) || moves < static_cast<uint64_t>(minimum)) {
        throw invalid_argument("Некорректные данные партии.");
    }

    GameReader input(gamesPath, true);
    const bool newFile = input.missing();
    BinaryOutput output(gamesPath);
    GameRecord record{};
    uint64_t maxId = 0;

    while (input.read(record)) {
        maxId = max(maxId, record.id);
        output.write(record);
    }
    if (maxId == numeric_limits<uint64_t>::max()) {
        throw overflow_error("Закончились номера записей.");
    }

    record = {};
    record.id = maxId + 1;
    record.timestamp = time(nullptr);
    if (record.timestamp == -1) throw runtime_error("Не удалось получить время партии.");
    record.moves = moves;
    record.minimum = minimum;
    record.pegs = config.pegs;
    record.disks = config.disks;
    record.rules = static_cast<uint32_t>(config.rules);
    copy(login.begin(), login.end(), record.login.begin());
    output.write(record);
    output.save();

    return {record.id, newFile};
}

GameList loadGames(const string& login, bool report) {
    const string& path = report ? reportPath : gamesPath;
    GameReader input(path);
    GameRecord record{};
    GameList games;
    while (input.read(record)) {
        games.emptyFile = false;
        if (login == record.login.data()) {
            games.records.push_back(record);
        }
    }
    return games;
}

GameStats getStats(const string& login, GameConfig config) {
    GameReader input(gamesPath);
    GameRecord record{};
    GameStats stats;
    while (input.read(record)) {
        if (login == record.login.data() && matches(record, config)) {
            if (stats.count == 0 || record.moves < stats.best) {
                stats.best = record.moves;
            }
            ++stats.count;
        }
    }
    return stats;
}

static bool byId(const GameRecord& first, const GameRecord& second) {
    return first.id < second.id;
}

static bool byMoves(const GameRecord& first, const GameRecord& second) {
    if (first.moves == second.moves) {
        return byId(first, second);
    }
    return first.moves < second.moves;
}

static bool byDate(const GameRecord& first, const GameRecord& second) {
    if (first.timestamp == second.timestamp) {
        return byId(first, second);
    }
    return first.timestamp < second.timestamp;
}

void sortGames(vector<GameRecord>& records, int field, bool descending) {
    if (field == 1) {
        sort(records.begin(), records.end(), byId);
    } else if (field == 2) {
        sort(records.begin(), records.end(), byMoves);
    } else {
        sort(records.begin(), records.end(), byDate);
    }
    if (descending) {
        reverse(records.begin(), records.end());
    }
}

size_t exportGames(const string& login, GameConfig config) {
    if (!validLogin(login) || !validConfig(config)) {
        throw invalid_argument("Некорректные параметры выборки.");
    }
    GameReader input(gamesPath);
    BinaryOutput output(reportPath);
    GameRecord record{};
    size_t count = 0;

    while (input.read(record)) {
        if (login == record.login.data() && matches(record, config)) {
            output.write(record);
            ++count;
        }
    }

    output.save();
    return count;
}
