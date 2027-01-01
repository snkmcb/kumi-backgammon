#include "game.hpp"

#include <algorithm>
#include <stdexcept>

namespace bg {
Path Game::choices() const {
    return next_steps(paths_, state_.pending);
}

// Every consecutive prefix that moves the same checker along a legal turn.
Paths Game::routes(int from) const {
    Paths result;
    for (const auto& path : paths_) {
        if (!std::equal(state_.pending.begin(), state_.pending.end(), path.begin())) continue;
        Path route;
        for (auto i = state_.pending.size(); i < path.size(); ++i) {
            if (path[i].from != (route.empty() ? from : route.back().to)) break;
            route.push_back(path[i]);
            if (std::find(result.begin(), result.end(), route) == result.end())
                result.push_back(route);
        }
    }
    return result;
}

bool Game::contest(Revision rev, Roll dice) {
    if (rev != state_.revision || state_.phase != Phase::opening_roll || !dice.valid())
        return false;
    contests_.push_back(dice);
    if (dice.first != dice.second)
        begin(dice.first > dice.second ? Side::positive : Side::negative, dice);
    ++state_.revision;
    return true;
}

bool Game::roll(Revision rev, Side side, Roll dice) {
    if (rev != state_.revision || state_.phase != Phase::await_roll ||
        state_.active != side || !dice.valid()) return false;
    begin(side, dice);
    ++state_.revision;
    return true;
}

void Game::begin(Side side, Roll dice) {
    start_ = state_.board;
    state_.active = side;
    state_.dice = dice;
    paths_ = legal_turns(start_, side, dice);
    if (paths_.front().empty()) finish();
    else update_pending();
}

bool Game::move(Revision rev, Side side, Step step) {
    if (rev != state_.revision || state_.phase != Phase::moving || state_.active != side)
        return false;
    auto legal = choices();
    if (std::find(legal.begin(), legal.end(), step) == legal.end()) return false;
    state_.pending.push_back(step);
    update_pending();
    ++state_.revision;
    return true;
}

bool Game::undo(Revision rev, Side side) {
    if (rev != state_.revision || state_.active != side || state_.pending.empty())
        return false;
    state_.pending.pop_back();
    update_pending();
    ++state_.revision;
    return true;
}

// Rebuild at most four steps so undo also restores hits and die order.
void Game::update_pending() {
    state_.board = start_;
    state_.remaining = state_.dice->expanded();
    for (Step step : state_.pending) {
        state_.board = detail::advance(state_.board, *state_.active, step);
        auto& dice = state_.remaining;
        auto it = std::find(dice.begin(), dice.end(), step.die);
        if (it == dice.end() || !state_.board.valid()) throw std::logic_error("invalid step");
        dice.erase(it);
    }
    state_.phase = state_.pending.size() == paths_.front().size()
        ? Phase::await_commit : Phase::moving;
}

bool Game::confirm(Revision rev, Side side) {
    if (rev != state_.revision || state_.phase != Phase::await_commit || state_.active != side)
        return false;
    finish();
    ++state_.revision;
    return true;
}

void Game::finish() {
    const Side side = *state_.active;
    history_.push_back({side, *state_.dice, state_.pending});
    paths_.clear();
    state_.pending.clear();
    state_.remaining.clear();
    state_.dice.reset();
    if (state_.board.tray(side).off == 15) {
        state_.phase = Phase::game_over;
        state_.winner = side;
        state_.active.reset();
    } else {
        state_.phase = Phase::await_roll;
        state_.active = opponent(side);
    }
}
} // namespace bg
