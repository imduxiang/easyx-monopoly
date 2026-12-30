#include "model/player.h"
#include "model/map.h"

const char* player::name() const {
    return id == PlayerId::First ? "Alice" : "Bob";
}

int player::avatar() const {
    return id == PlayerId::First ? 2 : 1;
}

bool player::place(int tile) {
    if (tile < 0 || tile >= BoardSize) return false;
    tile_ = tile;
    return true;
}
