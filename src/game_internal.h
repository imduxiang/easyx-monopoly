#ifndef MONOPOLY_GAME_INTERNAL_H
#define MONOPOLY_GAME_INTERNAL_H

#include "game.h"
#include "turn.h"

struct game {
    struct map *map;
    struct dice *dice;
    struct player *player1;
    struct player *player2;
    struct player *nowplayer;
    struct house *houses;
    TurnState turn;
};

#endif
