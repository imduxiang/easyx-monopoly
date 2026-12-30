#ifndef MONOPOLY_MODEL_MAP_H
#define MONOPOLY_MODEL_MAP_H

// Values also select tiles in the board image.
enum LandType {
    LandEmpty = 0, LandSpace, LandPoint10, LandPoint30, LandPoint50,
    LandShop, LandLottery, LandNews, LandHospital, LandPark, LandBank, LandPrison
};

constexpr int BoardColumns = 13;
constexpr int BoardRows = 8;
constexpr int BoardSize = 2 * (BoardColumns + BoardRows) - 4;

struct Cell {
    int column;
    int row;
};

// Tile 0 is the top-left bank. The route runs clockwise.
LandType map_land(int tile);
Cell map_cell(int tile);

#endif
