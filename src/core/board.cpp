#include "board.hpp"

#include <stdexcept>

namespace bg {
std::size_t index_of(Side side, int point) {
    if (point < 1 || point > 24) throw std::out_of_range("point");
    return side == Side::positive ? point - 1 : 24 - point;
}

int point_of(Side side, int index) {
    if (index < 0 || index >= 24) throw std::out_of_range("index");
    return side == Side::positive ? index + 1 : 24 - index;
}

Board Board::opening() {
    Board board;
    for (Side side : {Side::positive, Side::negative}) {
        board.points[index_of(side, 24)] = sign(side) * 2;
        board.points[index_of(side, 13)] = sign(side) * 5;
        board.points[index_of(side, 8)] = sign(side) * 3;
        board.points[index_of(side, 6)] = sign(side) * 5;
    }
    return board;
}

int Board::pips(Side side) const {
    int total = 25 * tray(side).bar;
    for (int p = 1; p <= 24; ++p) {
        int count = points[index_of(side, p)] * sign(side);
        if (count > 0) total += p * count;
    }
    return total;
}

bool Board::valid() const {
    for (Side side : {Side::positive, Side::negative}) {
        auto [bar, off] = tray(side);
        if (bar < 0 || bar > 15 || off < 0 || off > 15) return false;
        int total = bar + off;
        for (int count : points) {
            if (count < -15 || count > 15) return false;
            if (count * sign(side) > 0) total += count * sign(side);
        }
        if (total != 15) return false;
    }
    return !(trays[0].off == 15 && trays[1].off == 15);
}
} // namespace bg
