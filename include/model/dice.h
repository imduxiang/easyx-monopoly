#ifndef MONOPOLY_MODEL_DICE_H
#define MONOPOLY_MODEL_DICE_H

#include <random>

// Rolls, cards and events all consume the same match-local random sequence.
class Dice {
public:
    explicit Dice(unsigned seed) : engine_(seed) {}
    void seed(unsigned value) { engine_.seed(value); }
    int random(int upper_bound);
    int roll();
    int point() const { return point_; }

private:
    std::mt19937 engine_;
    int point_ = 1;
};

#endif
