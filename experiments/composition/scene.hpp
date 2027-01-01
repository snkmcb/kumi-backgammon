#pragma once

#include <kumihimo/ui/runtime.hpp>
#include <cmath>
#include <stdexcept>

namespace probe {
using namespace kumihimo;
namespace ui = kumihimo::authoring;

template<class T>
T checked(Result<T> r) {
    if (!r) throw std::runtime_error(r.diagnostics.front().message);
    return std::move(*r.value);
}

struct Scene {
    Size size{640, 400};
    float scale = 1;
    PlaceholderTextShaper font;
    ui::Runtime runtime{{.viewport = size, .text = &font}};
    enum class Owner { none, board, button };
    Owner owner = Owner::none;
    PointerId mouse{1};
    int clicks = 0, drops = 0;
    long long sequence = 0;

    Scene() {
        checked(runtime.command(std::move(ui::Command("point.flip", "Flip").run(
            [this](ui::Change&) { ++clicks; }))));
        auto view = checked(ui::Runtime::load_view(R"(
            style Action {
                background: #183542CC
                color: #FFFFFF
            }
            view Probe {
                command point.flip
                Column {
                    id: screen
                    width: 100%
                    height: 100%
                    pointer_through: true
                    align: center
                    justify: center
                    Button { id: flip label: "Flip point" style: Action width: 152 height: 48 on activate: point.flip }
                }
            }
        )", "probe.kumihimo"));
        checked(runtime.mount(view));
    }

    void resize(unsigned w, unsigned h, float dpi) {
        cancel();
        scale = dpi;
        // Kumihimo rounds the scaled extent up in double precision.
        auto logical = [dpi](unsigned pixels) {
            float value = pixels / dpi;
            return double(value) * dpi > pixels ? std::nextafter(value, 0.f) : value;
        };
        size = {logical(w), logical(h)};
        checked(runtime.resize(size));
    }

    struct Triangle {
        float x, y, half, height;
        bool contains(Point p) const {
            float t = (p.y - y) / height;
            return t >= 0 && t <= 1 && std::abs(p.x - x) <= half * (1 - t);
        }
    };

    Triangle triangle() const {
        const float h = size.height * .8f;
        return {size.width / 2, size.height / 2 + (clicks % 2 ? h : -h) / 2,
                std::min(size.width * .28f, size.height * .31f), clicks % 2 ? -h : h};
    }

    UiDrawList frame() const {
        auto [x, y, half, height] = triangle();
        DrawPath point;
        point.path.move_to({x - half, y});
        point.path.line_to({x + half, y});
        point.path.line_to({x, y + height});
        point.path.close();
        point.fill = PathFill{drops % 2 ? Color{.33f,.83f,.74f,1} : Color{1,.63f,.34f,1}};
        auto list = runtime.frame();
        list.commands.insert(list.commands.begin(), std::move(point));
        return list;
    }

    bool send(decltype(InputEvent::data) data) {
        return checked(runtime.dispatch({std::chrono::microseconds{++sequence}, data},
                                        CommandSource::pointer)).claimed;
    }
    void cancel() {
        if (owner == Owner::button) send(PointerCancel{mouse});
        owner = Owner::none;
    }
    void down(Point p) {
        cancel();
        if (send(PointerDown{mouse, p})) owner = Owner::button;
        else {
            send(PointerCancel{mouse});
            if (triangle().contains(p)) owner = Owner::board;
        }
    }
    void move(Point p) {
        if (owner != Owner::board) send(PointerMove{mouse, p});
    }
    void up(Point p) {
        if (owner == Owner::button) send(PointerUp{mouse, p});
        if (owner == Owner::board && triangle().contains(p)) {
            for (const auto& node : runtime.inspection().elements) {
                if (node.id != "flip" || !node.geometry) continue;
                auto [o, s] = node.geometry->border_box;
                if (p.x < o.x || p.x >= o.x + s.width || p.y < o.y || p.y >= o.y + s.height)
                    ++drops;
            }
        }
        owner = Owner::none;
    }
};
} // namespace probe
