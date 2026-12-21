#ifndef MONOPOLY_MODEL_DICE_H
#define MONOPOLY_MODEL_DICE_H

struct dice;

struct dice *dice_create(int point);
void dice_destroy(struct dice *dice);

// Seed once for a reproducible game or test. Normal games use random_device.
void dice_seed(unsigned int seed);
int dice_random(int upper_bound);
void dice_roll(struct dice *dice,int max);
int dice_get_point(struct dice *dice);
#endif
