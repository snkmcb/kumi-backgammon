#pragma once

#include "board.hpp"

#include <vector>

namespace bg {
struct Roll {
    int first, second;
    bool valid() const;
    std::vector<int> expanded() const;
    bool operator==(const Roll&) const = default;
};

// Mover-relative endpoints, with the bar at 25 and off at 0.
struct Step {
    int from, to, die;
    bool operator==(const Step&) const = default;
};

using Path = std::vector<Step>;
using Paths = std::vector<Path>;

// A forced pass is one empty path. Finished games have no paths.
Paths legal_turns(const Board&, Side, Roll);
std::vector<Step> next_steps(const Paths&, const Path& prefix);

namespace detail {
// Only for steps generated for this position.
Board advance(Board, Side, Step);
}
} // namespace bg
