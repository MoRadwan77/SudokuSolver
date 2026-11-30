#pragma once

#include "types.h"


// random generator
struct LCG {
    u32 state;
    explicit LCG(std::uint32_t seed) : state(seed) {}

    u32 next() {
        state = 1664525u * state + 1013904223u;
        return state;
    }
};


namespace Sudoku::Engine{
    Board generateGame(Difficulty difficulty = Difficulty::Easy);
    Board generateGame(Difficulty difficulty, u32 seed);
    bool validateGame(const Board& board);
}
