#pragma once

#include "hanoi.h"

#include <string>
#include <string_view>

constexpr GameConfig authConfig{3, 4, Rules::Classic};
constexpr int minSecretMoves = 12;
constexpr int maxSecretMoves = 64;

void initAuth();
void registerUser(const std::string& login, std::string_view sequence,
                  std::string_view confirmation);
bool authenticate(const std::string& login, std::string_view sequence);
