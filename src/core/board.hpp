#pragma once

#include <array>
#include <cstddef>

namespace bg {
enum class Side { positive, negative };

constexpr Side opponent(Side side) { return side == Side::positive ? Side::negative : Side::positive; }

constexpr int sign(Side side) { return side == Side::positive ? 1 : -1; }

std::size_t index_of(Side side, int point);
int point_of(Side side, int index);

struct Trays {
    int bar = 0;
    int off = 0;
    bool operator==(const Trays&) const = default;
};

struct Board {
    std::array<int, 24> points{};
    std::array<Trays, 2> trays{};

    static Board opening();
    bool valid() const;
    int pips(Side) const;
    bool operator==(const Board&) const = default;

    Trays& tray(Side side) { return trays.at(static_cast<std::size_t>(side)); }
    const Trays& tray(Side side) const { return trays.at(static_cast<std::size_t>(side)); }
};
} // namespace bg
