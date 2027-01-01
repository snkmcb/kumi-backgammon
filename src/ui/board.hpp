#pragma once
#include "classic.hpp"

namespace bg {
inline std::string name(Side side) { return side == Side::positive ? "Ivory" : "Ink"; }
inline std::string label(int p) { return p == 25 ? "Bar" : p == 0 ? "Off" : std::to_string(p); }
inline std::string notation(const bg::Path& path) {
    std::string line;
    for (auto step : path) line += label(step.from) + "/" + label(step.to) + " ";
    return line;
}

inline UiDrawList Classic::frame(const Snapshot& s) {
    using std::to_string;
    auto grid = layout();
    auto side = grid.mover;
    auto& history = play.game.history();
    constexpr Color paper{1, .94f, .8f, 1}, ink{.07f, .12f, .2f, 1}, gold{1, .76f, .35f, 1}, mint{.36f, 1, .81f, 1},
        muted{.69f, .8f, .82f, 1}, felt{.12f, .32f, .35f, 1};
    UiDrawList list;
    auto& out = list.commands;
    out.emplace_back(PushTransform{{.tx = offset.x, .ty = offset.y}});
    auto box = [&](Rect rect, Color c, float r = 0) {
        out.emplace_back(DrawRect{.rect = rect, .color = c, .corner_radius = r, .antialias = true});
    };
    auto text = [&](float x, float y, const std::string& str, float em, Color c, bool center = false,
                    float width = 188) {
        TextStyle style{.size = em, .weight = static_cast<uint16_t>(em >= 19 ? 600 : 400)};
        auto run = checked(font.shape(str, style));
        if (!center && run.metrics.size.width > width) {
            style.size *= width / run.metrics.size.width;
            run = checked(font.shape(str, style));
        }
        if (center) x -= run.metrics.size.width / 2;
        out.emplace_back(DrawGlyphRun{{x, y}, std::move(run), c});
    };
    auto disc = [&](float x, float y, float r, Color c) { box({{x - r, y - r}, {2 * r, 2 * r}}, c, r); };
    auto shade = [&](Rect r, float radius, Color light, Color dark) {
        out.emplace_back(DrawRect{.rect = r,
                                  .corner_radius = radius,
                                  .gradient = LinearGradient{{.18f, 0}, {.82f, 1}, light, dark},
                                  .antialias = true});
    };
    constexpr Color brass{.93f, .69f, .34f, 1}, walnut{.24f, .105f, .065f, 1}, caramel{.57f, .29f, .14f, 1};
    auto checker = [&](float x, float y, Side owner) {
        bool ivory = owner == Side::positive;
        if (material) {
            Color high = ivory ? Color{1, .99f, .9f, 1} : Color{.34f, .44f, .5f, 1};
            Color low = ivory ? Color{.76f, .56f, .36f, 1} : Color{.025f, .055f, .095f, 1};
            auto ring = [&](float r, Color a, Color b) { shade({{x - r, y - r}, {2 * r, 2 * r}}, r, a, b); };
            out.emplace_back(DrawShadow{{{x - 20, y - 18}, {42, 42}}, {0, 0, 0, .6f}, 21, 5});
            disc(x, y + 1, 21, ivory ? caramel : ink);
            ring(21, ivory ? paper : muted, low);
            ring(20, high, low);
            ring(15, low, high);
            ring(13.5f, ivory ? paper : ink, ivory ? high : Color{.14f, .22f, .28f, 1});
            return;
        }
        disc(x, y, 21, ivory ? ink : muted);
        disc(x, y, 19.5f, ivory ? paper : ink);
        disc(x, y, 15, ivory ? Color{.85f, .73f, .55f, 1} : Color{.25f, .34f, .43f, 1});
        disc(x, y, 13.5f, ivory ? paper : ink);
    };
    if (material) {
        shade({{12, 50}, {752, 540}}, 14, caramel, walnut);
        out.emplace_back(DrawStroke{{{17, 53}, {742, 534}}, brass, 1.5f, 10});
        // Irregular grain along the rails, beneath the felt and numbering.
        for (int i = 0; i < 160; ++i) {
            float x = 22.f + (i * 197) % 585;
            float y = (i % 2 ? 58.f : 559.f) + (i * 13) % 25;
            box({{x, y}, {float(32 + (i * 67) % 112), 1}}, {1, .74f, .51f, .05f}, .5f);
        }
        for (float x : {24.f, 388.f}) {
            shade({{x, 82}, {312, 476}}, 4, {.16f, .37f, .34f, 1}, {.045f, .2f, .21f, 1});
            out.emplace_back(DrawShadow{{{x, 82}, {312, 476}}, {0, 0, 0, .52f}, 4, 9, true});
        }
        for (float x : {336.f, 700.f}) {
            shade({{x + 3, 82}, {46, 476}}, 6, walnut, {.14f, .06f, .045f, 1});
            for (float y : {316.f, 322.f}) box({{x + 5, y}, {42, 2}}, brass, 1);
        }
    } else {
        box({{12, 50}, {752, 540}}, ink, 14);
        box({{24, 82}, {728, 476}}, felt, 6);
        box({{336, 82}, {52, 476}}, ink);
        box({{700, 82}, {52, 476}}, ink);
    }
    bool preview = dragging && play.source(pressed);
    auto paths = preview ? play.game.routes(pressed) : play.routes;
    if (paths.empty() && play.source(25)) paths = play.game.routes(25);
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
        if (material) point.fill = PathFill{p % 2 ? Color{.77f, .37f, .21f, 1} : Color{.89f, .77f, .56f, 1}};
        out.emplace_back(std::move(point));
        int count = s.board.points[index_of(side, p)];
        text(x + 26, top ? 54 : 561, label(p), 18, material ? paper : muted, true);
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
        int pips = s.board.pips(player);
        for (int p : {0, 25}) {
            auto [x, y] = grid.slot(player, p).origin;
            int count = p ? tray.bar : tray.off;
            text(x + 26, y + 44, label(p), 18, material ? paper : muted, true);
            if (count) checker(x + 26, y + 96, player);
            text(x + 26, y + 126, to_string(count), 22, paper, true);
        }
        float y = grid.slot(player, 0).origin.y < 320 ? 9 : 598;
        checker(38, y + 16, player);
        auto label = cpuInk && player == Side::negative ? "Ink CPU" : name(player);
        text(70, y, label + "   " + to_string(pips) + " pips", 24, paper, false, 210);
    }
    for (int p = 0; p <= 25; ++p) {
        auto r = grid.slot(side, p);
        auto [x, y] = r.origin;
        bool target = std::any_of(paths.begin(), paths.end(), [p](const auto& path) { return path.back().to == p; });
        if (s.phase == Phase::moving && (preview ? pressed : play.selected) == p)
            out.emplace_back(DrawStroke{r, gold, 4, 9});
        if (target || (paths.empty() && play.source(p)))
            disc(x + 26, y < 320 ? 301 : 339, target ? 8 : 5, target ? mint : gold);
        if (s.phase == Phase::moving && p == (preview ? grid.hit(cursor) : play.focus))
            out.emplace_back(DrawStroke{r, mint, 2, 6, 7, 3});
    }
    // Match the small Windows icon in logical units so the emblem scales with the HUD.
    out.emplace_back(PushTransform{{.tx = 788, .ty = 14}});
    box({{0, 0}, {32, 32}}, gold, 7);
    box({{2, 2}, {28, 28}}, {.06f, .24f, .26f, 1}, 5);
    auto point = [&](float x, float base, float tip, Color color) {
        DrawPath triangle;
        triangle.path.move_to({x - 6, base});
        triangle.path.line_to({x, tip});
        triangle.path.line_to({x + 6, base});
        triangle.path.close();
        triangle.fill = PathFill{color};
        out.emplace_back(std::move(triangle));
    };
    point(9, 27, 3, {1, .46f, .26f, 1});
    point(23, 5, 29, gold);
    disc(9, 22, 6, paper);
    disc(23, 10, 6, muted);
    disc(23, 10, 4, ink);
    out.emplace_back(PopTransform{});
    text(826, 19, "Kumi Backgammon", 20, paper, false, 150);
    text(788, 53, material ? "Material / Single game" : "Classic / Single game", 16, muted);
    text(788, 90, s.winner ? name(side) + " wins!" : s.active ? name(side) + " to move" : "Opening roll", 25, gold);
    const auto& contests = play.game.contests();
    std::string hint;
    if (s.phase == Phase::opening_roll) hint = contests.empty() ? "Space to roll" : "Tie! Space to reroll";
    if (s.phase == Phase::await_roll) hint = "Space to roll";
    if (cpuInk && s.phase == Phase::await_roll && history.size() >= 2 && history[history.size() - 2].steps.empty())
        hint = "Ivory passed. Space to roll";
    if (s.phase == Phase::opening_roll)
        text(788, 255, cpuInk ? "C: Switch to two players" : "C: Play against CPU", 16, paper);
    if (s.phase == Phase::await_commit) hint = "Enter to confirm   U to undo";
    if (s.phase == Phase::game_over) hint = "N for new game";
    if (s.phase == Phase::moving) hint = play.selected < 0 ? "Select source" : "Select destination";
    if (!contests.empty() && history.empty()) {
        auto [a, b] = contests.back();
        text(788, 128, "Ivory " + to_string(a) + "   Ink " + to_string(b), 18, paper);
    } else if (!history.empty()) {
        auto& last = history.back();
        auto [a, b] = last.dice;
        text(788, 128, name(last.side) + "   " + to_string(a) + " " + to_string(b), 18, muted);
        text(788, 154, last.steps.empty() ? "Blocked - passed" : notation(last.steps), 15, paper);
    }
    float t = spin(Clock::now());
    spinning = t > 0 && s.dice.has_value();
    if (s.dice) {
        auto left = s.remaining;
        int i = 0;
        for (int die : s.dice->expanded()) {
            float x = 790 + 47 * i++;
            auto it = std::find(left.begin(), left.end(), die);
            bool live = it != left.end();
            if (live) left.erase(it);
            if (material) {
                float angle = (i % 2 ? 1 : -1) * 6.2831853f * t * t;
                float a = std::cos(angle), b = std::sin(angle);
                // Keep the corners within the die's lane as it turns.
                float fit = std::min(1.f, 1.16f / (std::abs(a) + std::abs(b)));
                a *= fit;
                b *= fit;
                float cx = x + 19.5f, cy = 217.5f;
                float lift = 56 * t * (1 - t);
                out.emplace_back(DrawShadow{{{x + 1, 201}, {39, 39}}, {0, 0, 0, .55f}, 7, 4 + lift});
                out.emplace_back(PushTransform{{a, b, -b, a, cx - a * cx + b * cy, cy - b * cx - a * cy - lift}});
                box({{x, 200}, {39, 39}}, live ? caramel : ink, 7);
                shade({{x, 198}, {39, 39}}, 7, live ? Color{1, 1, .97f, 1} : felt, live ? paper : ink);
            } else
                box({{x, 198}, {39, 39}}, live ? paper : felt, 6);
            auto pip = [&](int a, int b) { disc(x + 19.5f + 10 * a, 217.5f + 10 * b, 3, live ? ink : muted); };
            if (die % 2) pip(0, 0);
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
            if (material) out.emplace_back(PopTransform{});
        }
        text(788, 250, notation(s.pending), 15, paper);
    }
    if (!play.alternatives.empty()) {
        hint = "Next route or Enter to apply";
        auto& path = play.alternatives[play.route];
        std::string line = label(path.front().from), dice = "Dice";
        for (auto step : path) {
            line += " / " + label(step.to);
            dice += "  " + to_string(step.die);
        }
        text(788, 278, "Route " + to_string(play.route + 1) + " of " + to_string(play.alternatives.size()), 17, gold);
        text(788, 299, line, 18, mint);
        text(788, 320, dice, 16, paper);
    }
    text(285, 10,
         reducedMotion ? "F1 Help   F Flip   M Board   R Motion off   Esc Cancel"
                       : "F1 Help   F Flip   M Board   R Motion on    Esc Cancel",
         17, muted, false, 465);
    text(380, 598, hint, 22, mint, false, 360);
    auto hud = runtime.frame();
    out.insert(out.end(), hud.commands.begin(), hud.commands.end());
    for (auto& node : runtime.inspection().elements) {
        if (!node.geometry) continue;
        bool roll = s.phase == Phase::await_roll || s.phase == Phase::opening_roll;
        bool choice = !play.alternatives.empty();
        bool accept = choice || s.phase == Phase::await_commit;
        auto r = node.geometry->border_box;
        if ((node.id == "roll" && !roll) || (node.id == "next" && !choice) || (node.id == "accept" && !accept) ||
            (node.id == "undo" && s.pending.empty()))
            box(r, {.06f, .13f, .19f, .62f}, 6);
        else if ((node.id == "roll" && roll) || (node.id == "accept" && accept) || (node.id == "again" && s.winner))
            out.emplace_back(DrawStroke{r, gold, 2, 6});
    }
    if (preview) checker(cursor.x, cursor.y, side);
    out.emplace_back(PopTransform{});
    return list;
}
} // namespace bg
