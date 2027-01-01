#include "check.hpp"
#include "core/turn.hpp"

#include <algorithm>

using namespace bg;

namespace {
Board fixture(Side side, std::initializer_list<int> own, std::initializer_list<int> other) {
    Board board;
    for (int p : own) {
        if (p == 25)
            ++board.tray(side).bar;
        else
            board.points[index_of(side, p)] += sign(side);
    }
    for (int p : other) board.points[index_of(side, p)] -= sign(side);
    board.tray(side).off = 15 - static_cast<int>(own.size());
    board.tray(opponent(side)).off = 15 - static_cast<int>(other.size());
    CHECK(board.valid());
    return board;
}

void positions(Side s) {
    auto turns = [s](std::initializer_list<int> own, std::initializer_list<int> other, Roll dice = {1, 2}) {
        return legal_turns(fixture(s, own, other), s, dice);
    };
    CHECK(turns({8}, {6, 6}) == Paths{{{8, 7, 1}, {7, 5, 2}}});
    CHECK(turns({8}, {5, 5}) == Paths{{{8, 6, 2}}});
    CHECK(turns({8}, {6, 6, 5, 5}) == Paths{{{8, 7, 1}}});
    CHECK(turns({8}, {24}) == Paths{{{8, 7, 1}, {7, 5, 2}}, {{8, 6, 2}, {6, 5, 1}}});
    CHECK(turns({25, 6}, {24, 24, 23, 23}) == Paths{Path{}});
    auto entry = turns({25, 6}, {24, 23, 23});
    CHECK(entry == Paths{{{25, 24, 1}, {24, 22, 2}}, {{25, 24, 1}, {6, 4, 2}}});
    CHECK(next_steps(entry, {}) == Path{{25, 24, 1}});
    CHECK(next_steps(entry, {{25, 24, 1}}) == Path{{24, 22, 2}, {6, 4, 2}});
    CHECK(next_steps(entry, {{25, 24, 2}}).empty());
    Board hit = detail::advance(fixture(s, {25, 6}, {24, 23, 23}), s, {25, 24, 1});
    CHECK(hit.valid() && hit.tray(opponent(s)).bar == 1);
    for (auto step : next_steps(legal_turns(hit, opponent(s), {1, 2}), {})) CHECK(step.from == 25);
    CHECK(turns({10}, {4, 4}, {2, 2}) == Paths{{{10, 8, 2}, {8, 6, 2}}});
    CHECK(next_steps(turns({5, 2}, {24}, {6, 1}), {}) == Path{{5, 0, 6}, {5, 4, 1}, {2, 1, 1}});
    auto home = turns({7, 2}, {24});
    CHECK(next_steps(home, {{7, 6, 1}}) == Path{{6, 4, 2}, {2, 0, 2}});
    CHECK(next_steps(home, {}) == Path{{7, 6, 1}, {2, 1, 1}, {7, 5, 2}});
    CHECK(turns({1}, {24}, {2, 5}) == Paths{{{1, 0, 5}}});
    CHECK(turns({25, 25, 6}, {1}) == Paths{{{25, 24, 1}, {25, 23, 2}}, {{25, 23, 2}, {25, 24, 1}}});
    CHECK(turns({}, {24}).empty());
}
} // namespace

void turn_tests() {
    for (auto s : {Side::positive, Side::negative}) positions(s);
    const auto start = Board::opening();
    for (int a = 1; a <= 6; ++a) {
        for (int b = a; b <= 6; ++b) {
            auto paths = legal_turns(start, Side::positive, {a, b});
            CHECK(!paths.empty());
            CHECK(paths == legal_turns(start, Side::negative, {a, b}));
            for (const auto& route : paths) {
                Board board = start;
                auto dice = Roll{a, b}.expanded();
                for (auto step : route) {
                    auto it = std::find(dice.begin(), dice.end(), step.die);
                    CHECK(it != dice.end());
                    dice.erase(it);
                    board = detail::advance(board, Side::positive, step);
                    CHECK(board.valid());
                }
                CHECK(dice.empty());
            }
        }
    }
    rejects<std::invalid_argument>([&] { legal_turns(start, Side::positive, {0, 1}); });
    rejects<std::invalid_argument>([] { legal_turns({}, Side::negative, {1, 2}); });
}
