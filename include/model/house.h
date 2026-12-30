#ifndef MONOPOLY_MODEL_HOUSE_H
#define MONOPOLY_MODEL_HOUSE_H

#include "model/map.h"
#include "model/player.h"
#include <array>

constexpr int MaxHouseLevel = 5;

struct house {
    PlayerId owner = PlayerId::First;
    int level = 0; // A vacant slot has no owner until it is bought.
};

class Properties {
public:
    const house* at(int tile) const;
    int count(PlayerId owner) const;
    bool buy(int tile, PlayerId buyer);
    bool upgrade(int tile, PlayerId owner);
    void transfer_all(PlayerId owner);
    void upgrade_all(PlayerId owner);

private:
    std::array<house, BoardSize> slots_{};
};

#endif
