#pragma once

#include "turn.hpp"

#include <cstdint>
#include <optional>

namespace bg {
using Revision = std::uint64_t;
enum class Phase { opening_roll, await_roll, moving, await_commit, game_over };

struct Snapshot {
    Board board = Board::opening();
    Revision revision = 0;
    Phase phase = Phase::opening_roll;
    std::optional<Side> active;
    std::optional<Roll> dice;
    std::vector<int> remaining;
    Path pending;
    std::optional<Side> winner;
    bool operator==(const Snapshot&) const = default;
};

struct Turn {
    Side side;
    Roll dice;
    Path steps; // Empty for an automatic pass.
    bool operator==(const Turn&) const = default;
};

class Game {
public:
    Snapshot snapshot() const { return state_; }
    const std::vector<Roll>& contests() const { return contests_; }
    const std::vector<Turn>& history() const { return history_; }
    Path choices() const;
    // Full paths from the start of the roll, before any pending steps.
    const Paths& turn_paths() const { return paths_; }
    Paths routes(int from) const;

    // One die per player, positive first. Ties require another contest.
    bool contest(Revision, Roll);
    bool roll(Revision, Side, Roll);
    bool move(Revision, Side, Step);
    bool undo(Revision, Side);
    bool confirm(Revision, Side);

private:
    void begin(Side, Roll);
    void finish();
    void update_pending();

    Snapshot state_;
    Board start_;
    Paths paths_;
    std::vector<Roll> contests_;
    std::vector<Turn> history_;
};
} // namespace bg
