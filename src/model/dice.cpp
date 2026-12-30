#include "model/dice.h"
#include <cassert>

int Dice::random(int upper_bound) {
    assert(upper_bound > 0);
    return std::uniform_int_distribution<int>(1, upper_bound)(engine_);
}

int Dice::roll() {
    point_ = random(6);
    return point_;
}
