#pragma once
#include <cstdint>
#include <vector>

enum class Rules { Classic = 1, Adjacent, SmallestRestricted };

struct GameConfig {
    int pegs;
    int disks;
    Rules rules;
};

bool allowedByRules(Rules rules, int disk, int from, int to);
bool validConfig(GameConfig config);

class Hanoi {
public:
    explicit Hanoi(GameConfig config);
    const char* move(int from, int to);
    bool won() const;
    std::uint64_t moves() const;
    const std::vector<std::vector<int>>& getPegs() const;
private:
    GameConfig config;
    std::vector<std::vector<int>> pegs;
    std::uint64_t moveCount = 0;
};
