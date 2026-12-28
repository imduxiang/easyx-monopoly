#ifndef MONOPOLY_MODEL_MAP_H
#define MONOPOLY_MODEL_MAP_H

struct map;

// Values also select tiles in the board image.
enum LandType {
    LandEmpty = 0, LandSpace, LandPoint10, LandPoint30, LandPoint50,
    LandShop, LandLottery, LandNews, LandHospital, LandPark, LandBank, LandPrison
};

struct map *map_create();
void map_destroy(struct map *map);

void map_init(struct map *map);
int map_get_landtype(struct map *map,int x,int y);

int **map_get_data(struct map *map);
int map_get_row(struct map *map);
int map_get_col(struct map *map);
#endif
