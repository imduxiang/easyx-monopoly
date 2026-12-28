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
	int data[8][13] = {
            // 模仿大富翁其中一个地图设置
            {LandBank, LandSpace, LandNews, LandSpace, LandNews, LandSpace, LandLottery, LandPrison, LandSpace, LandSpace, LandNews, LandSpace, LandNews},
            {LandPark, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandPoint30},
            {LandPark, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandPoint50},
            {LandPoint10, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandPoint10},
            {LandPoint50, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandPoint50},
            {LandBank, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandShop},
            {LandPoint50, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandEmpty, LandPoint50},
            {LandBank, LandNews, LandSpace, LandNews, LandSpace, LandNews, LandSpace, LandNews, LandHospital, LandNews, LandSpace,LandSpace, LandSpace}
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
