#pragma once
#include "storage.h"

void printBoard(const Hanoi& game);
void printGames(const std::string& login, bool report);
void printStats(const std::string& login, GameConfig config);
void printSortedGames(const std::string& login, int field, bool descending);
void printRecord(const GameRecord& record);
std::uint64_t saveGame(const std::string& login, GameConfig config,
                       std::uint64_t moves, int minimum);
