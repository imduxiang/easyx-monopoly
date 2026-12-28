#ifndef MONOPOLY_MODEL_MAP_H
#define MONOPOLY_MODEL_MAP_H

// Values are also the column indices (plus one) in the land sprite sheet.
namespace tile {
enum Type {
    NULL_SET = 0, SPACE, POINT_10, POINT_30, POINT_50, SHOP, LOTTERY,
    NEWS, HOSPITAL, PARK, BANK, PRISON
};
}

struct map;

struct map *map_create();
void map_destroy(struct map *map);

void map_init(struct map *map);
int map_get_landtype(struct map *map,int x,int y);

int **map_get_data(struct map *map);
int map_get_row(struct map *map);
int map_get_col(struct map *map);
#endif
