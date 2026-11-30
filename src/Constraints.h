#pragma once

#include "types.h"

namespace Sudoku::CSP {

inline constexpr u32 allDigits = (1 << 9) - 1;

struct Constraints {
    std::array<u32, 9> rows{};
    std::array<u32, 9> cols{};
    std::array<u32, 9> blocks{};

    static constexpr usize block(usize row, usize col) {
        return (row / 3) * 3 + col / 3;
    }

    u32 candidates(usize row, usize col) const {
        return allDigits & ~(rows[row] | cols[col] | blocks[block(row, col)]);
    }

    // Each call places a legal digit or undoes that placement.
    void toggle(usize row, usize col, u32 bit) {
        rows[row] ^= bit;
        cols[col] ^= bit;
        blocks[block(row, col)] ^= bit;
    }
};

} // namespace Sudoku::CSP
