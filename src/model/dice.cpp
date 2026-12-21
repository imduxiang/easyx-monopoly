#include <stdio.h>
#include <stdlib.h>
#include <random>
#include <cassert>

#include "model/dice.h"

struct dice{
	int point;
};

struct dice *dice_create(int point){
	struct dice *dice = NULL;
	dice = (struct dice *)malloc(sizeof(struct dice));
	if(dice == NULL) return NULL;
	
	dice->point = point;
	return dice;
}
void dice_destroy(struct dice *dice){
	if(dice == NULL) return ;
	
	free(dice);
}

static std::mt19937& engine() {
    static std::mt19937 rng(std::random_device{}());
    return rng;
}

void dice_seed(unsigned int seed) {
    engine().seed(seed);
}

int dice_random(int upper_bound) {
    assert(upper_bound > 0);
    return std::uniform_int_distribution<int>(1, upper_bound)(engine());
}

void dice_roll(struct dice *dice, int upper_bound) {
    dice->point = dice_random(upper_bound);
}

int dice_get_point(struct dice *dice){
	return dice->point;
}
