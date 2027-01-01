#pragma once
#include "ai/cpu.hpp"
#include <algorithm>
#include <stdexcept>

namespace bg {
struct Local {
    Game game;
    int focus = 24, selected = -1;
    Paths routes, alternatives;
    int route = 0;
    std::stop_source cpu;

    bool applyCpu(const CpuTurn& turn) {
        auto s = game.snapshot();
        if (turn.cancellation != cpu.get_token() || turn.cancellation.stop_requested() || s.revision != turn.revision ||
            s.active != turn.side || s.phase != Phase::moving || !s.pending.empty())
            return false;
        const auto& paths = game.turn_paths();
        if (std::find(paths.begin(), paths.end(), turn.steps) == paths.end()) return false;
        for (auto step : turn.steps)
            if (!game.move(s.revision++, turn.side, step)) throw std::logic_error("invalid CPU move");
        if (!game.confirm(s.revision, turn.side)) throw std::logic_error("incomplete CPU turn");
        refresh();
        return true;
    }

    void clear() {
        routes.clear();
        alternatives.clear();
        selected = -1;
        route = 0;
    }
    void refresh() {
        clear();
        auto steps = game.choices();
        if (!steps.empty()) focus = steps.front().from;
    }
    void roll(Roll dice) {
        auto s = game.snapshot();
        if (s.phase == Phase::opening_roll)
            game.contest(s.revision, dice);
        else if (s.phase == Phase::await_roll)
            game.roll(s.revision, *s.active, dice);
        else
            return;
        refresh();
    }
    void undo() {
        auto s = game.snapshot();
        if (s.active && game.undo(s.revision, *s.active)) refresh();
    }
    void confirm() {
        auto s = game.snapshot();
        if (s.active && game.confirm(s.revision, *s.active)) refresh();
    }
    bool source(int p) const {
        auto steps = game.choices();
        return std::any_of(steps.begin(), steps.end(), [p](Step step) { return step.from == p; });
    }
    bool target(int p) const {
        return std::any_of(routes.begin(), routes.end(), [p](const auto& path) { return path.back().to == p; });
    }
    void applyRoute() {
        for (Step step : alternatives.at(route)) {
            auto s = game.snapshot();
            if (!game.move(s.revision, *s.active, step)) throw std::logic_error("stale route");
        }
        refresh();
    }
    void select(int p) {
        clear();
        if (source(p)) {
            selected = p;
            routes = game.routes(p);
            focus = routes.front().back().to;
        }
    }
    void choose(int p) {
        if (!target(p)) return select(p);
        for (const auto& path : routes)
            if (path.back().to == p) alternatives.push_back(path);
        focus = p;
        if (alternatives.size() == 1) applyRoute();
    }
    void cycle(int delta) {
        if (game.snapshot().phase != Phase::moving) return;
        if (!alternatives.empty()) {
            int n = int(alternatives.size());
            route = (route + delta + n) % n;
            return;
        }
        for (int i = 0; i < 26; ++i) {
            focus = (focus + delta + 26) % 26;
            if (selected < 0 ? source(focus) : target(focus)) return;
        }
    }
};
} // namespace bg
