#include "hanoi.h"
#include <cstdlib>
#include <limits>
#include <stdexcept>

using namespace std;

bool validConfig(GameConfig config) {
    return config.pegs >= 3 && config.pegs <= 6 &&
           config.disks >= 1 && config.disks <= 8 &&
           (config.rules == Rules::Classic ||
            (config.pegs == 3 && (config.rules == Rules::Adjacent ||
                                  config.rules == Rules::SmallestRestricted)));
}

bool allowedByRules(Rules rules, int disk, int from, int to) {
    if (rules == Rules::Adjacent) {
        return abs(from - to) == 1;
    }
    if (rules == Rules::SmallestRestricted) {
        return disk != 1 || to != 1;
    }
    return true;
}

Hanoi::Hanoi(GameConfig config) : config(config) {
    if (!validConfig(config)) {
        throw invalid_argument("Недопустимая конфигурация.");
    }
    pegs.resize(config.pegs);
    for (int disk = config.disks; disk >= 1; --disk) {
        pegs[0].push_back(disk);
    }
}

const char* Hanoi::move(int from, int to) {
    if (from < 0 || to < 0 || from >= config.pegs ||
        to >= config.pegs || from == to) {
        return "Укажи два разных стержня.";
    }
    if (pegs[from].empty()) {
        return "На исходном стержне нет колец.";
    }

    int disk = pegs[from].back();
    if (!pegs[to].empty() && pegs[to].back() < disk) {
        return "Большое кольцо нельзя положить на меньшее.";
    }
    if (!allowedByRules(config.rules, disk, from, to)) {
        return "Этот ход запрещён в выбранном режиме.";
    }

    if (moveCount == numeric_limits<uint64_t>::max()) {
        return "Достигнут предел числа ходов.";
    }
    pegs[to].push_back(disk);
    pegs[from].pop_back();
    ++moveCount;
    return nullptr;
}

bool Hanoi::won() const {
    for (int peg = 1; peg < config.pegs; ++peg) {
        if (config.rules != Rules::Classic && peg != 2) {
            continue;
        }
        if (static_cast<int>(pegs[peg].size()) == config.disks) {
            return true;
        }
    }
    return false;
}

uint64_t Hanoi::moves() const {
    return moveCount;
}

const vector<vector<int>>& Hanoi::getPegs() const {
    return pegs;
}
