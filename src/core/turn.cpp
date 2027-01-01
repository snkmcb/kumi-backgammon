#include "turn.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace bg {
bool Roll::valid() const {
    return first >= 1 && first <= 6 && second >= 1 && second <= 6;
}

std::vector<int> Roll::expanded() const {
    if (!valid()) throw std::invalid_argument("roll");
    if (first == second) return std::vector<int>(4, first);
    return {first, second};
}

Board detail::advance(Board board, Side side, Step step) {
    if (step.from == 25) --board.tray(side).bar;
    else board.points[index_of(side, step.from)] -= sign(side);

    if (step.to == 0) {
        ++board.tray(side).off;
    } else {
        int& dest = board.points[index_of(side, step.to)];
        if (dest == -sign(side)) {
            ++board.tray(opponent(side)).bar;
            dest = 0;
        }
        dest += sign(side);
    }
    return board;
}

namespace {
void search(const Board& board, Side side, std::vector<int> dice, Path& path, Paths& best) {
    auto count = [&](int p) { return board.points[index_of(side, p)] * sign(side); };
    const bool entering = board.tray(side).bar > 0;
    int highest = entering ? 25 : 24;
    while (!entering && highest > 0 && count(highest) <= 0) --highest;

    bool extended = false;
    for (std::size_t i = 0; i < dice.size(); ++i) {
        if (i && dice[i] == dice[i - 1]) continue; // Identical uses of doubles.
        const int die = dice[i];
        auto remaining = dice;
        remaining.erase(remaining.begin() + i);
        for (int p = highest; p >= (entering ? 25 : 1); --p) {
            if (!entering && count(p) <= 0) continue;
            int to = p - die;
            if (to > 0) {
                if (count(to) <= -2) continue;
            } else {
                if (highest > 6 || (to < 0 && p != highest)) continue;
                to = 0;
            }
            extended = true;
            path.push_back({p, to, die});
            search(detail::advance(board, side, path.back()), side, remaining, path, best);
            path.pop_back();
        }
    }
    if (extended) return;

    // Compare complete routes only. A higher die breaks a one-step tie.
    auto rank = [](const Path& route) {
        return std::pair{route.size(), route.size() == 1 ? route.front().die : 0};
    };
    if (!best.empty() && rank(path) > rank(best.front())) best.clear();
    if (best.empty() || rank(path) == rank(best.front())) best.push_back(path);
}
} // namespace

Paths legal_turns(const Board& board, Side side, Roll roll) {
    if (!board.valid() || !roll.valid()) throw std::invalid_argument("position or roll");
    if (board.tray(side).off == 15 || board.tray(opponent(side)).off == 15) return {};
    Paths best;
    Path path;
    search(board, side, roll.expanded(), path, best);
    return best;
}

std::vector<Step> next_steps(const Paths& paths, const Path& prefix) {
    std::vector<Step> steps;
    for (const auto& route : paths) {
        if (route.size() <= prefix.size() ||
            !std::equal(prefix.begin(), prefix.end(), route.begin())) continue;
        Step step = route[prefix.size()];
        if (std::find(steps.begin(), steps.end(), step) == steps.end()) steps.push_back(step);
    }
    return steps;
}
} // namespace bg
