#pragma once

#include <kumihimo/ui/runtime.hpp>
#include <kumihimo/default_fonts/font_roles.hpp>
#include <kumihimo/fonts_builtin/builtin_font_shaper.hpp>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace host {
using namespace kumihimo;
namespace ui = kumihimo::authoring;

template<class T> T checked(Result<T> r) {
    if (!r) throw std::runtime_error(r.diagnostics.front().message);
    return std::move(*r.value);
}

struct Surface {
    Size size{640, 400};
    float scale = 1;
    BuiltinFontShaper font;
    GlyphCache glyphs{font};
    Surface() { checked(default_fonts::register_default_fonts(font)); }
    ui::Runtime runtime{{.viewport = size, .text = &font}};
    enum class Owner { none, board, button };
    Owner owner = Owner::none;
    PointerId mouse{1};
    long long sequence = 0;

    void resize(unsigned w, unsigned h, float dpi, std::optional<Size> viewport = {}) {

        scale = dpi;
        // Kumihimo rounds the scaled extent up in double precision.
        auto logical = [dpi](unsigned pixels) {
            float value = pixels / dpi;
            return double(value) * dpi > pixels ? std::nextafter(value, 0.f) : value;
        };
        size = {logical(w), logical(h)};
        checked(runtime.resize(viewport.value_or(size)));
    }

    bool send(decltype(InputEvent::data) data) {
        return checked(runtime.dispatch({std::chrono::microseconds{++sequence}, data}, CommandSource::pointer)).claimed;
    }
    void cancel() {
        if (owner == Owner::button) send(PointerCancel{mouse});
        owner = Owner::none;
    }
};
} // namespace host
