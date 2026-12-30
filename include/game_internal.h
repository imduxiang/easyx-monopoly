#ifndef MONOPOLY_GAME_INTERNAL_H
#define MONOPOLY_GAME_INTERNAL_H

#include "game.h"
#include "session.h"

// Only values belong here. A copy must not refer back to the original match.
struct GameState {
    explicit GameState(unsigned seed) : die(seed) {}

    player first{PlayerId::First};
    player second{PlayerId::Second};
    PlayerId active = PlayerId::First;
    Properties houses;
    Dice die;
    TurnState turn{TurnPhase::AwaitRoll, 0, TurnNotice::None, 0};
    GamePhase phase = GamePhase::Ready;
    unsigned turn_number = 1;
};

struct game {
    explicit game(unsigned seed) : state(seed) {}
    explicit game(const GameState& snapshot) : state(snapshot) {}

    GameState state;
    GameSession session{*this};
};

void begin_turn(game* g);

#endif
