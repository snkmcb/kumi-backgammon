#pragma once
#include "classic.kumihimo.hpp"
#include "app/local.hpp"
#include "platform/surface.hpp"
#include "presentation/layout.hpp"
#include <chrono>
#include <random>
#include <windows.h>

namespace bg {
using namespace host;

struct Classic : Surface {
    using Clock = std::chrono::steady_clock;
    bool material = true, reducedMotion = false;
    const char* captureFile = "classic.bmp";
    Clock::time_point land{};
    bool spinning = false;

    float spin(Clock::time_point now) const {
        if (!material || reducedMotion || !spinning) return 0;
        return std::clamp(std::chrono::duration<float>(land - now).count() / .32f, 0.f, 1.f);
    }
    Local play;
    bool cpuInk = false;
    std::mt19937 rng{std::random_device{}()};
    Roll dice() {
        std::uniform_int_distribution<int> die(1, 6);
        return {die(rng), die(rng)};
    }
    void reply() {
        if (!cpuInk || play.game.snapshot().active != Side::negative) return;
        if (play.game.snapshot().phase == Phase::await_roll) play.roll(dice());
        auto s = play.game.snapshot();
        if (s.phase != Phase::moving) return; // Automatic pass.
        auto turn = choose_turn(s, play.game.turn_paths(), play.cpu.get_token());
        if (!turn || !play.applyCpu(*turn)) throw std::logic_error("CPU turn rejected");
    }
    bool flipped = false, dragging = false;
    int pressed = -1;
    Point cursor{}, start{}, offset{};

    Classic() {
        auto bind = [&](std::string name, unsigned code) {
            checked(runtime.command(std::move(ui::Command(name, name).run([this, code](ui::Change&) {
                if (code == VK_RIGHT && play.alternatives.empty()) return;
                if (code == VK_RETURN && play.alternatives.empty() && play.game.snapshot().phase != Phase::await_commit)
                    return;
                key(code);
            }))));
        };
        bind("game.roll", VK_SPACE);
        bind("game.next", VK_RIGHT);
        bind("game.accept", VK_RETURN);
        bind("game.undo", 'U');
        bind("game.flip", 'F');
        bind("game.new", 'N');
        checked(runtime.mount(checked(ui::Runtime::load_view(classicView, "classic.kumihimo"))));
    }
    float deviceScale(float, unsigned w, unsigned h) const { return std::min(w / 1000.f, h / 640.f); }
    void resize(unsigned w, unsigned h, float dpi) {
        cancel();
        Surface::resize(w, h, dpi, Size{1000, 640});
        offset = {(size.width - 1000) / 2, (size.height - 640) / 2};
    }
    Layout layout() const {
        auto s = play.game.snapshot();
        return {s.active.value_or(s.winner.value_or(Side::positive)), flipped, 24, 0};
    }
    bool key(unsigned code) {
        auto phase = play.game.snapshot().phase;
        if (code == VK_RETURN || code == 'U' || code == VK_ESCAPE) spinning = false;
        switch (code) {
            case VK_ESCAPE:
                play.refresh();
                break;
            case 'U':
                play.undo();
                break;
            case 'M':
                material = !material;
                spinning = false;
                break;
            case 'R':
                reducedMotion = !reducedMotion;
                spinning = false;
                break;
            case 'N':
                spinning = false;
                play.cpu.request_stop();
                play = Local{};
                break;
            case 'C':
                if (phase == Phase::opening_roll) cpuInk = !cpuInk;
                break;
            case 'F':
                flipped = !flipped;
                break;
            case VK_SPACE:
                if (phase == Phase::opening_roll || phase == Phase::await_roll) {
                    play.roll(dice());
                    reply();
                    spinning = material && !reducedMotion && play.game.snapshot().dice.has_value();
                    land = Clock::now() + std::chrono::milliseconds(320);
                }
                break;
            case VK_RETURN:
                if (phase == Phase::await_commit) {
                    play.confirm();
                    reply();
                } else if (!play.alternatives.empty())
                    play.applyRoute();
                else if (phase == Phase::moving)
                    play.choose(play.focus);
                break;
            case VK_LEFT:
            case VK_UP:
                play.cycle(-1);
                break;
            case VK_TAB:
            case VK_DOWN:
            case VK_RIGHT:
                play.cycle(1);
                break;
        }
        return false;
    }
    Point local(Point p) const { return {p.x - offset.x, p.y - offset.y}; }
    void cancel() {
        Surface::cancel();
        dragging = false;
        pressed = -1;
    }
    void down(Point q) {
        cancel();
        spinning = false;
        start = cursor = local(q);
        if (send(PointerDown{mouse, start}))
            owner = Owner::button;
        else {
            send(PointerCancel{mouse});
            pressed = layout().hit(start);
            if (pressed >= 0) owner = Owner::board;
        }
    }
    void move(Point q) {
        cursor = local(q);
        if (owner != Owner::board)
            send(PointerMove{mouse, cursor});
        else if (std::hypot(cursor.x - start.x, cursor.y - start.y) > 5)
            dragging = true;
    }
    void up(Point q) {
        Point p = local(q);
        if (owner == Owner::button) send(PointerUp{mouse, p});
        if (owner == Owner::board) {
            int dest = layout().hit(p);
            if (!play.alternatives.empty()) {
                if (!dragging && dest == pressed) play.refresh();
            } else if (!dragging && dest == pressed)
                play.choose(dest);
            else if (dest >= 0 && play.source(pressed)) {
                auto routes = play.game.routes(pressed);
                for (const auto& path : routes) {
                    if (path.back().to != dest) continue;
                    play.select(pressed);
                    play.choose(dest);
                    break;
                }
            }
        }
        owner = Owner::none;
        cancel();
    }
    UiDrawList frame(const Snapshot&);
    UiDrawList frame() { return frame(play.game.snapshot()); }
};
} // namespace bg
