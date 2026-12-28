#ifndef MONOPOLY_GAME_INTERNAL_H
#define MONOPOLY_GAME_INTERNAL_H

#include "game.h"
#include "session.h"

struct game {
    struct map *map;
    struct dice *dice;
    struct player *player1;
    struct player *player2;
    struct player *nowplayer;
    struct house *houses;
    TurnState turn{TurnPhase::AwaitRoll, 0, TurnNotice::None, 0};
    GameSession session{*this};
};

void begin_turn(game* g);

#endif
