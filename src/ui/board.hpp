#pragma once
#include "classic.hpp"

namespace bg {
inline std::string name(Side side) {
    return side == Side::positive ? "Ivory" : "Ink";
}
inline std::string label(int p) {
    return p == 25 ? "Bar" : p == 0 ? "Off" : std::to_string(p);
}
inline std::string notation(const bg::Path &path) {
    std::string line;
    for (auto step : path)
        line += label(step.from) + "/" + label(step.to) + " ";
    return line;
}

inline UiDrawList Classic::frame() {
    using std::to_string;
    auto s = play.game.snapshot();
    auto grid = layout();
    auto side = grid.mover;
    auto &history = play.game.history();
    constexpr Color paper{1, .94f, .8f, 1}, ink{.07f, .12f, .2f, 1}, gold{1, .76f, .35f, 1},
        mint{.36f, 1, .81f, 1}, muted{.69f, .8f, .82f, 1}, felt{.12f, .32f, .35f, 1};
    UiDrawList list;
    auto &out = list.commands;
    out.emplace_back(PushTransform{{.tx = offset.x, .ty = offset.y}});
    auto box = [&](Rect rect, Color c, float r = 0) {
        out.emplace_back(DrawRect{.rect = rect, .color = c, .corner_radius = r, .antialias = true});
    };
    auto text = [&](float x, float y, const std::string &str, float em, Color c, bool center = false) {
        if (center)
            x -= em * str.size() / 4;
        out.emplace_back(DrawGlyphRun{{x, y}, checked(font.shape(str, {.size = em})), c});
    };
    auto disc = [&](float x, float y, float r, Color c) { box({{x - r, y - r}, {2 * r, 2 * r}}, c, r); };
    auto checker = [&](float x, float y, Side owner) {
        bool ivory = owner == Side::positive;
        disc(x, y, 21, ivory ? ink : muted);
        disc(x, y, 19.5f, ivory ? paper : ink);
        disc(x, y, 15, ivory ? Color{.85f, .73f, .55f, 1} : Color{.25f, .34f, .43f, 1});
        disc(x, y, 13.5f, ivory ? paper : ink);
    };
    box({{12, 50}, {752, 540}}, ink, 14);
    box({{24, 82}, {728, 476}}, felt, 6);
    box({{336, 82}, {52, 476}}, ink);
    box({{700, 82}, {52, 476}}, ink);
    bool preview = dragging && play.source(pressed);
    auto paths = preview ? play.game.routes(pressed) : play.routes;
    if (paths.empty() && play.source(25))
        paths = play.game.routes(25);
    for (int p = 1; p <= 24; ++p) {
        auto r = grid.slot(side, p);
        auto [x, y] = r.origin;
        bool top = y < 320;
        float base = top ? y : y + 206;
        DrawPath point;
        point.path.move_to({x + 1, base});
        point.path.line_to({x + 51, base});
        point.path.line_to({x + 26, top ? 281.f : 359.f});
        point.path.close();
        point.fill = PathFill{p % 2 ? Color{.86f, .47f, .29f, 1} : Color{.85f, .77f, .6f, 1}};
        out.emplace_back(std::move(point));
        int count = s.board.points[index_of(side, p)];
        text(x + 26, top ? 54 : 561, label(p), 18, muted, true);
        float gap = std::min(40.f, 160.f / std::max(1, std::abs(count) - 1));
        for (int i = 0; i < std::abs(count); ++i) {
            float cy = base + (top ? 1 : -1) * (23 + i * gap);
            checker(x + 26, cy, count > 0 ? Side::positive : Side::negative);
            if (std::abs(count) > 5 && i + 1 == std::abs(count))
                text(x + 26, cy - 12, to_string(i + 1), 19, count > 0 ? ink : paper, true);
        }
    }
    for (Side player : {Side::positive, Side::negative}) {
        auto tray = s.board.tray(player);
        int pips = 25 * tray.bar;
        for (int i = 1; i <= 24; ++i)
            pips += i * std::max(0, s.board.points[index_of(player, i)] * sign(player));
        for (int p : {0, 25}) {
            auto [x, y] = grid.slot(player, p).origin;
            int count = p ? tray.bar : tray.off;
            text(x + 26, y + 44, label(p), 18, muted, true);
            if (count)
                checker(x + 26, y + 96, player);
            text(x + 26, y + 126, to_string(count), 22, paper, true);
        }
        float y = grid.slot(player, 0).origin.y < 320 ? 9 : 598;
        checker(38, y + 16, player);
        text(70, y, name(player) + "   " + to_string(pips) + " pips", 24, paper);
    }
    for (int p = 0; p <= 25; ++p) {
        auto r = grid.slot(side, p);
        auto [x, y] = r.origin;
        bool target = std::any_of(paths.begin(), paths.end(),
                                  [p](const auto &path) { return path.back().to == p; });
        if (s.phase == Phase::moving && (preview ? pressed : play.selected) == p)
            out.emplace_back(DrawStroke{r, gold, 4, 9});
        if (target || (paths.empty() && play.source(p)))
            disc(x + 26, y < 320 ? 301 : 339, target ? 8 : 5, target ? mint : gold);
        if (s.phase == Phase::moving && p == (preview ? grid.hit(cursor) : play.focus))
            out.emplace_back(DrawStroke{r, mint, 2, 6, 7, 3});
    }
    text(788, 18, "Kumi Backgammon", 25, paper);
    text(788, 53, "Classic / Single game", 16, muted);
    text(788, 90,
         s.winner   ? name(side) + " wins!"
         : s.active ? name(side) + " to move"
                    : "Opening roll",
         25, gold);
    const auto &contests = play.game.contests();
    std::string hint;
    if (s.phase == Phase::opening_roll)
        hint = contests.empty() ? "Space to roll" : "Tie! Space to reroll";
    if (s.phase == Phase::await_roll)
        hint = "Space to roll";
    if (s.phase == Phase::await_commit)
        hint = "Enter to confirm   U to undo";
    if (s.phase == Phase::game_over)
        hint = "N for new game";
    if (s.phase == Phase::moving)
        hint = play.selected < 0 ? "Select source" : "Select destination";
    if (!contests.empty() && history.empty()) {
        auto [a, b] = contests.back();
        text(788, 128, "Ivory " + to_string(a) + "   Ink " + to_string(b), 18, paper);
    } else if (!history.empty()) {
        auto &last = history.back();
        auto [a, b] = last.dice;
        text(788, 128, name(last.side) + "   " + to_string(a) + " " + to_string(b), 18, muted);
        text(788, 154, last.steps.empty() ? "Blocked - passed" : notation(last.steps), 15, paper);
    }
    if (s.dice) {
        auto left = s.remaining;
        int i = 0;
        for (int die : s.dice->expanded()) {
            float x = 790 + 47 * i++;
            auto it = std::find(left.begin(), left.end(), die);
            bool live = it != left.end();
            if (live)
                left.erase(it);
            box({{x, 198}, {39, 39}}, live ? paper : felt, 6);
            auto pip = [&](int a, int b) {
                disc(x + 19.5f + 10 * a, 217.5f + 10 * b, 3, live ? ink : muted);
            };
            if (die % 2)
                pip(0, 0);
            if (die >= 2) {
                pip(-1, -1);
                pip(1, 1);
            }
            if (die >= 4) {
                pip(-1, 1);
                pip(1, -1);
            }
            if (die == 6) {
                pip(-1, 0);
                pip(1, 0);
            }
        }
        text(788, 250, notation(s.pending), 15, paper);
    }
    if (!play.alternatives.empty()) {
        hint = "Next route or Enter to apply";
        auto &path = play.alternatives[play.route];
        std::string line = label(path.front().from), dice = "Dice";
        for (auto step : path) {
            line += " / " + label(step.to);
            dice += "  " + to_string(step.die);
        }
        text(788, 278,
             "Route " + to_string(play.route + 1) + " of " + to_string(play.alternatives.size()), 17,
             gold);
        text(788, 299, line, 18, mint);
        text(788, 320, dice, 16, paper);
    }
    text(380, 9, "F1 Controls    F Flip    Esc Cancel", 19, muted);
    text(380, 598, hint, 22, mint);
    auto hud = runtime.frame();
    out.insert(out.end(), hud.commands.begin(), hud.commands.end());
    for (auto &node : runtime.inspection().elements) {
        if (!node.geometry)
            continue;
        bool roll = s.phase == Phase::await_roll || s.phase == Phase::opening_roll;
        bool choice = !play.alternatives.empty();
        bool accept = choice || s.phase == Phase::await_commit;
        auto r = node.geometry->border_box;
        if ((node.id == "roll" && !roll) || (node.id == "next" && !choice) ||
            (node.id == "accept" && !accept) || (node.id == "undo" && s.pending.empty()))
            box(r, {.06f, .13f, .19f, .62f}, 6);
        else if ((node.id == "roll" && roll) || (node.id == "accept" && accept) ||
                 (node.id == "again" && s.winner))
            out.emplace_back(DrawStroke{r, gold, 2, 6});
    }
    if (preview)
        checker(cursor.x, cursor.y, side);
    out.emplace_back(PopTransform{});
    return list;
}
} // namespace bg
