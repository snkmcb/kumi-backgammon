#include "cpu.hpp"

namespace bg {
namespace {
int strength(const Board& board, Side side) {
    auto [bar, off] = board.tray(side);
    int score = 6 * off - board.pips(side) - 8 * bar;
    for (int point : board.points) {
        int count = point * sign(side);
        if (count == 1) score -= 4;
        if (count >= 2) score += 3;
    }
    return score;
}

int evaluate(Board board, Side side, const Path& path) {
    for (auto step : path) board = detail::advance(board, side, step);
    if (board.tray(side).off == 15) return 10000;
    return strength(board, side) - strength(board, opponent(side));
}
} // namespace

std::optional<CpuTurn> choose_turn(const Snapshot& s, const Paths& paths, std::stop_token stop,
                                   std::mt19937* baseline) {
    if (stop.stop_requested() || s.phase != Phase::moving || !s.pending.empty() || paths.empty()) return {};
    Side side = s.active.value();
    const Path* best = &paths.front();
    if (baseline) {
        best = &paths[std::uniform_int_distribution<std::size_t>(0, paths.size() - 1)(*baseline)];
    } else {
        int highest = -10000;
        for (const auto& path : paths) {
            if (stop.stop_requested()) return {};
            int score = evaluate(s.board, side, path);
            if (score > highest) {
                highest = score;
                best = &path;
            }
        }
    }
    return CpuTurn{s.revision, side, *best, stop};
}
} // namespace bg
