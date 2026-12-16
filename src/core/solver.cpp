#include "solver.h"
#include <array>
#include <queue>
#include <stdexcept>

using namespace std;

int minimumMoves(GameConfig config) {
    if (!validConfig(config)) {
        throw invalid_argument("Недопустимые параметры поиска.");
    }

    array<int, 8> weights{};
    int stateCount = 1;
    int towerWeight = 0;
    for (int disk = 0; disk < config.disks; ++disk) {
        weights[disk] = stateCount;
        towerWeight += stateCount;
        stateCount *= config.pegs;
    }

    vector<int> distance(stateCount, -1);
    queue<int> pending;
    distance[0] = 0;
    pending.push(0);

    while (!pending.empty()) {
        int state = pending.front();
        pending.pop();

        bool goal = state == 2 * towerWeight;
        if (config.rules == Rules::Classic) {
            goal = state != 0 && state % towerWeight == 0;
        }
        if (goal) {
            return distance[state];
        }

        array<int, 6> top{};
        top.fill(config.disks);
        int digits = state;
        for (int disk = 0; disk < config.disks; ++disk) {
            int peg = digits % config.pegs;
            digits /= config.pegs;
            if (top[peg] == config.disks) {
                top[peg] = disk;
            }
        }

        for (int from = 0; from < config.pegs; ++from) {
            int disk = top[from];
            for (int to = 0; to < config.pegs; ++to) {
                if (disk >= top[to] ||
                    !allowedByRules(config.rules, disk + 1, from, to)) {
                    continue;
                }
                int next = state + (to - from) * weights[disk];
                if (distance[next] == -1) {
                    distance[next] = distance[state] + 1;
                    pending.push(next);
                }
            }
        }
    }
    throw runtime_error("Целевая раскладка недостижима.");
}
