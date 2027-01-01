#include "app/local.hpp"
#include "check.hpp"
#include <iostream>
#include <sstream>

namespace {
using namespace bg;

void responses() {
    Local play;
    play.roll({1, 6});
    auto choose = [&] { return choose_turn(play.game.snapshot(), play.game.turn_paths(), play.cpu.get_token()); };
    auto before = play.game.snapshot();
    CHECK(before.board.pips(Side::negative) == 167);
    auto answer = choose().value();
    auto invalid = answer;
    invalid.steps.pop_back();
    CHECK(!play.applyCpu(invalid));
    invalid = answer;
    invalid.side = Side::positive;
    CHECK(!play.applyCpu(invalid));
    CHECK(play.game.snapshot() == before && play.game.history().empty());
    CHECK(play.game.move(before.revision, answer.side, answer.steps.front()));
    CHECK(!choose());
    play.undo();
    CHECK(!play.applyCpu(answer));
    auto fresh = choose().value();
    CHECK(fresh.steps == answer.steps);
    play.cpu.request_stop();
    CHECK(!choose() && !play.applyCpu(fresh));
    play = Local{};
    play.roll({1, 6});
    CHECK(play.game.snapshot() == before);
    CHECK(!play.applyCpu(answer));
    CHECK(play.applyCpu(choose().value()));
    CHECK(!play.applyCpu(answer));
}

bool match(unsigned seed, Side evaluator, std::ostream& trace) {
    Local play;
    std::mt19937 rolls(seed), baseline(seed + 1000);
    std::uniform_int_distribution<int> die(1, 6);
    for (int n = 0; n < 2000; ++n) {
        Roll dice{die(rolls), die(rolls)};
        trace << "\nroll " << dice.first << ' ' << dice.second;
        play.roll(dice);
        auto s = play.game.snapshot();
        if (s.phase != Phase::moving) continue; // Tie or forced pass.
        auto answer =
            choose_turn(s, play.game.turn_paths(), play.cpu.get_token(), s.active == evaluator ? nullptr : &baseline);
        CHECK(answer);
        for (auto step : answer->steps) trace << ' ' << step.from << '-' << step.to << '/' << step.die;
        CHECK(play.applyCpu(*answer));
        CHECK(play.game.history().back().steps == answer->steps);
        auto result = play.game.snapshot();
        CHECK(result.board.valid());
        if (result.winner) return result.winner == evaluator;
        CHECK(result.active == opponent(answer->side));
    }
    throw std::runtime_error("CPU game exceeded roll limit");
}
} // namespace

void cpu_tests() {
    responses();
    int wins = 0;
    for (unsigned seed = 0; seed < 16; ++seed) {
        for (Side side : {Side::positive, Side::negative}) {
            std::ostringstream trace;
            try {
                wins += match(seed, side, trace);
            } catch (...) {
                std::cerr << "Seed " << seed << " evaluator " << sign(side) << trace.str() << '\n';
                throw;
            }
        }
    }
    std::cout << "Evaluator won " << wins << "/32 against random paths\n";
    CHECK(wins > 16);
}
