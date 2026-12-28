#include <stdio.h>
#include <stdlib.h>

#include "model/map.h"

struct map{
	int row;
	int col;
	int cells[8][13];
	int *data[8];
};

struct map *map_create(){
	struct map *map = NULL;
	map = (struct map *)malloc(sizeof(struct map));
	if(map == NULL) return NULL;
	
	map->row = 8;
	map->col = 13;
	
    for (int i = 0; i < map->row; ++i) {
        map->data[i] = map->cells[i];
    }
	return map;
}

void map_destroy(struct map *map) {
    free(map);
}

void map_init(struct map *map){
    using namespace tile;
	int data[8][13] = {
            // 模仿大富翁其中一个地图设置
            {BANK, SPACE, NEWS, SPACE, NEWS, SPACE, LOTTERY, PRISON, SPACE, SPACE, NEWS, SPACE, NEWS},
            {PARK, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, POINT_30},
            {PARK, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, POINT_50},
            {POINT_10, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, POINT_10},
            {POINT_50, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, POINT_50},
            {BANK, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, SHOP},
            {POINT_50, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, NULL_SET, POINT_50},
            {BANK, NEWS, SPACE, NEWS, SPACE, NEWS, SPACE, NEWS, HOSPITAL, NEWS, SPACE,SPACE, SPACE}
		};
		
	for(int i = 0;i < 8;i++){
		for(int j = 0;j < 13;j++){
			if(data[i][j] != 0) map->data[i][j] = data[i][j];
			else map->data[i][j] = 0;
		}
	}
	
	return ;
}

int map_get_landtype(struct map *map,int x,int y){
	int row = y / 60;
	int col = x / 60;
	
	return map->data[row][col];
}

int **map_get_data(struct map *map){
	return map->data;
}

int map_get_row(struct map *map){
	return map->row;
}

int map_get_col(struct map *map){
	return map->col;
}
