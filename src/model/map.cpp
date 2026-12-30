#include "model/map.h"
#include <cassert>

namespace {
constexpr LandType route[] = {
    // Top edge, including both corners.
    LandBank, LandSpace, LandNews, LandSpace, LandNews, LandSpace, LandLottery,
    LandPrison, LandSpace, LandSpace, LandNews, LandSpace, LandNews,
    // Right edge.
    LandPoint30, LandPoint50, LandPoint10, LandPoint50, LandShop, LandPoint50,
    // Bottom edge, including both corners, from right to left.
    LandSpace, LandSpace, LandSpace, LandNews, LandHospital, LandNews, LandSpace,
    LandNews, LandSpace, LandNews, LandSpace, LandNews, LandBank,
    // Left edge.
    LandPoint50, LandBank, LandPoint50, LandPoint10, LandPark, LandPark
};
static_assert(sizeof(route) / sizeof(route[0]) == BoardSize, "Incomplete board");
}

LandType map_land(int tile) {
    return tile >= 0 && tile < BoardSize ? route[tile] : LandEmpty;
}

Cell map_cell(int tile) {
    assert(tile >= 0 && tile < BoardSize);
    constexpr int right = BoardColumns - 1;
    constexpr int bottom = BoardRows - 1;
    if (tile <= right) return {tile, 0};
    if (tile <= right + bottom) return {right, tile - right};
    if (tile <= 2 * right + bottom) return {2 * right + bottom - tile, bottom};
    return {0, BoardSize - tile};
}
