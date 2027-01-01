#include "check.hpp"
#include "core/board.hpp"

#include <climits>

using namespace bg;

void board_tests() {
    const Board start = Board::opening();
    CHECK(start.valid());
    CHECK(start.points ==
          std::array<int, 24>{-2, 0, 0, 0, 0, 5, 0, 3, 0, 0, 0, -5, 5, 0, 0, 0, -3, 0, -5, 0, 0, 0, 0, 2});
    for (Side side : {Side::positive, Side::negative}) {
        CHECK(start.tray(side) == Trays{});
        for (int p = 1; p <= 24; ++p) {
            int i = side == Side::positive ? p - 1 : 24 - p;
            CHECK(index_of(side, p) == i);
            CHECK(point_of(side, i) == p);
        }
        for (int p : {0, 25}) rejects<std::out_of_range>([&] { index_of(side, p); });
        for (int i : {-1, 24}) rejects<std::out_of_range>([&] { point_of(side, i); });
        Board b = start;
        b.points[index_of(side, 24)] = 0;
        CHECK(!b.valid());
        b.tray(side) = {1, 1};
        CHECK(b.valid());
        for (Trays t : {Trays{-1, 3}, Trays{3, -1}, Trays{2, 1}, Trays{INT_MAX, 0}}) {
            b.tray(side) = t;
            CHECK(!b.valid());
        }
    }
    Board b = start;
    b.points[0] = INT_MIN;
    CHECK(!b.valid());
    CHECK(!Board{}.valid());
}
