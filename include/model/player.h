#ifndef MONOPOLY_MODEL_PLAYER_H
#define MONOPOLY_MODEL_PLAYER_H

#include "model/card.h"

enum class PlayerId { First, Second };

struct player {
    explicit player(PlayerId id) : id(id) {}

    const PlayerId id;
    const char* name() const;
    int avatar() const;
    int position() const { return tile_; }
    bool place(int tile);

    int cash = 10000;
    int points = 100;
    int prison_days = 0;
    int hospital_days = 0;
    CardType card = NoCard;

private:
    int tile_ = 0;
};

#endif
