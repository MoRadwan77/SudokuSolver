#pragma once

#include "types.h"

#include <optional>
#include <vector>

namespace Sudoku::Solver {

struct Assignment {
    usize cell;
    u32 digit;
};

struct Reduction {
    usize source;
    usize target;
    u32 removedDigit;
    u32 remainingMask; // Bit zero represents digit 1. Zero means contradiction.
};

struct SearchNode {
    std::optional<Assignment> guess;
    std::vector<Reduction> reductions;
    std::vector<SearchNode> children;
    bool solved = false;
};

struct Record {
    double elapsedMilliseconds = 0;
    SearchNode tree;
};

struct SolveResult {
    Board solution;
    Record record;
};

std::optional<SolveResult> solve(const Board& board);

} // namespace Sudoku::Solver
