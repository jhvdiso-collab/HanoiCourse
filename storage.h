#pragma once

#include "hanoi.h"
#include "login.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct GameRecord {
    std::uint64_t id;
    std::int64_t timestamp;
    std::uint64_t moves;
    std::uint32_t minimum;
    std::uint32_t pegs;
    std::uint32_t disks;
    std::uint32_t rules;
    std::array<char, loginSize> login;
};

struct AddedGame {
    std::uint64_t id;
    bool createdFile;
};

struct GameList {
    std::vector<GameRecord> records;
    bool emptyFile = true;
};

struct GameStats {
    std::uint64_t count = 0;
    std::uint64_t best = 0;
};

AddedGame addGame(const std::string& login, GameConfig config,
                  std::uint64_t moves, int minimum);
bool hasSavedGames(const std::string& login);
bool findGame(const std::string& login, std::uint64_t id, GameRecord& result);
bool editMoves(const std::string& login, std::uint64_t id, std::uint64_t moves);
bool deleteGame(const std::string& login, std::uint64_t id);
GameList loadGames(const std::string& login, bool report);
GameStats getStats(const std::string& login, GameConfig config);
void sortGames(std::vector<GameRecord>& records, int field, bool descending);
std::size_t exportGames(const std::string& login, GameConfig config);
