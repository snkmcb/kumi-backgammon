#include "check.hpp"
#include "core/game.hpp"
#include "app/local.hpp"

#include <iostream>
#include <random>
#include <sstream>

using namespace bg;

namespace {
void route_tests() {
    Local play;
    play.roll({2, 1});
    auto start = play.game.snapshot();
    play.choose(8);
    CHECK(play.target(7) && play.target(6) && play.target(5));
    CHECK(!play.target(4));
    play.choose(5);
    CHECK(play.game.snapshot() == start);
    CHECK(play.alternatives.size() == 2);
    CHECK(play.alternatives[0].front().die != play.alternatives[1].front().die);
    play.cycle(-1);
    CHECK(play.route == 1);
    auto expected = play.alternatives[1];
    play.applyRoute();
    CHECK(play.game.snapshot().pending == expected);
    CHECK(play.game.routes(5).empty());
    play.undo();
    CHECK(play.game.routes(expected[1].from) == Paths{{expected[1]}});
    play.undo();
    CHECK(play.game.snapshot().board == start.board);
    CHECK(play.selected == -1 && play.alternatives.empty());
}

void command_tests() {
    Game game;
    constexpr auto pos = Side::positive, neg = Side::negative;
    CHECK(!game.roll(0, pos, {1, 2}));
    CHECK(!game.contest(0, {1, 7}));
    CHECK(game.contest(0, {2, 2}));
    CHECK(game.snapshot().phase == Phase::opening_roll);
    CHECK(!game.contest(0, {2, 6}));
    CHECK(game.contest(1, {2, 6}));
    CHECK(game.contests() == std::vector<Roll>{{2, 2}, {2, 6}});
    const auto start = game.snapshot();
    CHECK(start.active == neg && start.remaining == std::vector<int>{2, 6});
    const Step first{24, 18, 6};
    CHECK(!game.contest(2, {3, 4}));
    CHECK(!game.roll(2, neg, {1, 2}));
    CHECK(!game.confirm(2, neg));
    CHECK(!game.move(2, pos, first));
    CHECK(!game.move(2, neg, {24, 18, 2}));
    CHECK(!game.move(1, neg, first));
    CHECK(game.snapshot() == start && game.history().empty());
    CHECK(game.move(2, neg, first));
    auto moved = game.snapshot();
    CHECK(moved.remaining == std::vector<int>{2});
    CHECK(!game.undo(3, pos));
    CHECK(game.undo(3, neg));
    auto restored = game.snapshot();
    CHECK(restored.revision == 4);
    restored.revision = start.revision;
    CHECK(restored == start);
    CHECK(!game.move(2, neg, first));
    CHECK(game.move(4, neg, first));
    moved.revision = 5;
    CHECK(game.snapshot() == moved);
    CHECK(game.move(5, neg, {18, 16, 2}));
    CHECK(game.snapshot().phase == Phase::await_commit);
    CHECK(game.undo(6, neg));
    CHECK(!game.roll(7, neg, {5, 5}));
    CHECK(game.move(7, neg, {18, 16, 2}));
    CHECK(!game.confirm(8, pos));
    CHECK(game.confirm(8, neg));
    auto committed = game.snapshot();
    CHECK(committed.active == pos && committed.pending.empty());
    CHECK(!game.undo(9, neg) && !game.undo(9, pos));
    CHECK(!game.roll(9, neg, {4, 4}));
    CHECK(!game.roll(9, pos, {4, 0}));
    CHECK(game.snapshot() == committed && game.history().size() == 1);
    CHECK(game.roll(9, pos, {4, 4}));
    CHECK(game.snapshot().remaining == std::vector<int>{4, 4, 4, 4});
}

void replay(const Game& original, const std::vector<Snapshot>& commits) {
    Game copy;
    for (Roll dice : original.contests()) CHECK(copy.contest(copy.snapshot().revision, dice));
    for (std::size_t i = 0; i < commits.size(); ++i) {
        const Turn& turn = original.history().at(i);
        if (i != 0) CHECK(copy.roll(copy.snapshot().revision, turn.side, turn.dice));
        for (Step step : turn.steps) CHECK(copy.move(copy.snapshot().revision, turn.side, step));
        if (!turn.steps.empty()) CHECK(copy.confirm(copy.snapshot().revision, turn.side));
        CHECK(copy.snapshot() == commits[i]);
    }
    CHECK(copy.history() == original.history());
    CHECK(copy.contests() == original.contests());
}

int play(unsigned seed, std::ostream& trace) {
    std::mt19937 random(seed);
    auto die = [&] { return 1 + static_cast<int>(random() % 6); };
    Game game;
    std::vector<Snapshot> commits;
    int passes = 0;
    do {
        Roll dice{die(), die()};
        trace << "contest " << dice.first << ' ' << dice.second << '\n';
        CHECK(game.contest(game.snapshot().revision, dice));
    } while (game.snapshot().phase == Phase::opening_roll);

    while (game.snapshot().phase != Phase::game_over) {
        CHECK(commits.size() < 2000);
        auto before = game.snapshot();
        const Side side = before.active.value();
        trace << sign(side) << ' ';
        if (before.phase == Phase::await_roll) {
            Roll dice{die(), die()};
            trace << "roll " << dice.first << ' ' << dice.second << ' ';
            CHECK(game.roll(before.revision, side, dice));
        }
        if (game.snapshot().phase == Phase::await_roll) {
            trace << "pass\n";
            ++passes;
            CHECK(game.history().back().steps.empty());
            CHECK(game.snapshot().active == opponent(side));
            CHECK(game.snapshot().board == before.board);
            CHECK(!game.undo(game.snapshot().revision, side));
        } else {
            while (game.snapshot().phase == Phase::moving) {
                auto choices = game.choices();
                CHECK(!choices.empty());
                Step step = choices[random() % choices.size()];
                trace << step.from << '-' << step.to << '/' << step.die << ' ';
                auto prev = game.snapshot();
                CHECK(game.move(prev.revision, side, step));
                auto now = game.snapshot();
                CHECK(now.board.valid() && !now.winner);
                CHECK(now.remaining.size() + now.pending.size() == now.dice->expanded().size());
                if (now.board.tray(opponent(side)).bar > prev.board.tray(opponent(side)).bar ||
                    now.board.tray(side).off == 15) {
                    // Exercise undo without adding transient revisions to the replay.
                    Game branch = game;
                    CHECK(branch.undo(now.revision, side));
                    prev.revision = now.revision + 1;
                    CHECK(branch.snapshot() == prev);
                    CHECK(branch.move(prev.revision, side, step));
                    now.revision = prev.revision + 1;
                    CHECK(branch.snapshot() == now);
                    now = game.snapshot();
                }
                if (now.board.tray(side).off == 15) {
                    CHECK(now.phase == Phase::await_commit && game.choices().empty());
                    CHECK(!game.move(now.revision, side, step));
                }
            }
            trace << "confirm\n";
            CHECK(game.confirm(game.snapshot().revision, side));
        }
        commits.push_back(game.snapshot());
        CHECK(game.history().size() == commits.size());
        CHECK(commits.back().pending.empty() && !commits.back().dice);
    }
    auto end = game.snapshot();
    CHECK(end.board.tray(end.winner.value()).off == 15);
    CHECK(!game.undo(end.revision, *end.winner));
    CHECK(!game.roll(end.revision, *end.winner, {1, 2}));
    CHECK(!game.confirm(end.revision, *end.winner));
    CHECK(game.snapshot() == end);
    replay(game, commits);
    return passes;
}
} // namespace

void game_tests() {
    route_tests();
    command_tests();
    int passes = 0;
    for (unsigned seed = 0; seed < 16; ++seed) {
        std::ostringstream trace;
        try {
            passes += play(seed, trace);
        } catch (...) {
            std::cerr << "Seed " << seed << '\n' << trace.str();
            throw;
        }
    }
    CHECK(passes > 0);
    std::cout << "Replayed 16 games including " << passes << " forced passes\n";
}
