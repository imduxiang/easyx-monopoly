#include "model/house.h"
#include <algorithm>

const house* Properties::at(int tile) const {
    if (tile < 0 || tile >= BoardSize || slots_[tile].level == 0) return nullptr;
    return &slots_[tile];
}

int Properties::count(PlayerId owner) const {
    return static_cast<int>(std::count_if(slots_.begin(), slots_.end(), [owner](const house& h) {
        return h.level > 0 && h.owner == owner;
    }));
}

bool Properties::buy(int tile, PlayerId buyer) {
    if (map_land(tile) != LandSpace || at(tile)) return false;
    slots_[tile].owner = buyer;
    slots_[tile].level = 1;
    return true;
}

bool Properties::upgrade(int tile, PlayerId owner) {
    const house* h = at(tile);
    if (!h || h->owner != owner || h->level >= MaxHouseLevel) return false;
    ++slots_[tile].level;
    return true;
}

void Properties::transfer_all(PlayerId owner) {
    for (house& h : slots_) {
        if (h.level > 0) h.owner = owner;
    }
}

void Properties::upgrade_all(PlayerId owner) {
    for (int tile = 0; tile < BoardSize; ++tile) upgrade(tile, owner);
}
