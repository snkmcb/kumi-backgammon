#pragma once
#include "core/board.hpp"
#include <kumihimo/layout/geometry.hpp>

namespace bg {
using kumihimo::Point;
using kumihimo::Rect;

// Coordinates are mover-relative. The two trays stay on their owner's row.
struct Layout {
    Side mover;
    bool flipped;
    float left, top;
    Rect slot(Side side, int p) const {
        bool reverse = (side == Side::negative) != flipped;
        bool upper = (p > 12 && p != 25) != reverse;
        int n = reverse ? 25 - p : p;
        int col = p == 25 ? 6 : p == 0 ? 13 : n <= 12 ? 12 - n : n - 13;
        if (p > 0 && p < 25 && col >= 6)
            ++col;
        return {{left + col * 52, top + (upper ? 82 : 352)}, {52, 206}};
    }
    int hit(Point q) const {
        for (int p = 0; p <= 25; ++p) {
            auto [o, s] = slot(mover, p);
            if (q.x >= o.x && q.x < o.x + s.width && q.y >= o.y && q.y < o.y + s.height)
                return p;
        }
        return -1;
    }
};
} // namespace bg
