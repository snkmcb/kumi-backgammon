#pragma once
#include "core/game.hpp"
#include <random>
#include <stop_token>

namespace bg {
struct CpuTurn {
    Revision revision;
    Side side;
    Path steps;
    std::stop_token cancellation;
};

// With no baseline generator, rank the resulting boards and keep the first tie.
std::optional<CpuTurn> choose_turn(const Snapshot&, const Paths&, std::stop_token, std::mt19937* baseline = nullptr);
} // namespace bg
