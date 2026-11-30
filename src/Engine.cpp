#include "Engine.h"
#include "Constraints.h"

#include <bit>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>

namespace Sudoku::Engine {
namespace {

using CSP::Constraints;

u32 randomBelow(LCG& rnd, u32 bound) {
    return (static_cast<u64>(rnd.next()) * bound) >> 32;
}

int search(Board& board, Constraints& constraints, u32 limit, LCG* rnd = nullptr) {
    usize bestRow = 0;
    usize bestCol = 0;
    u32 choices = 0;
    u32 fewest = 10;

    for (usize row = 0; row < 9; ++row) {
        for (usize col = 0; col < 9; ++col) {
            if (board[row][col] != 0) continue;
            const u32 available = constraints.candidates(row, col);
            const u32 count = std::popcount(available);
            if (count == 0) return 0;
            if (count < fewest) {
                bestRow = row;
                bestCol = col;
                choices = available;
                fewest = count;
            }
        }
    }

    if (fewest == 10) return 1;

    u32 solutions = 0;
    while (choices != 0) {
        u32 selected = choices;
        if (rnd) {
            for (u32 skip = randomBelow(*rnd, std::popcount(choices)); skip > 0; --skip) {
                selected &= selected - 1;
            }
        }
        const u32 digitIndex = std::countr_zero(selected);
        const u32 bit = 1u << digitIndex;
        choices ^= bit;

        board[bestRow][bestCol] = digitIndex + 1;
        constraints.toggle(bestRow, bestCol, bit);
        solutions += search(board, constraints, limit - solutions, rnd);
        // During generation, keep the first completed board.
        if (rnd && solutions > 0) return solutions;

        constraints.toggle(bestRow, bestCol, bit);
        board[bestRow][bestCol] = 0;
        if (solutions == limit) break;
    }

    return solutions;
}

std::pair<u32, u32> clueRange(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return {36, 45};
        case Difficulty::Medium: return {30, 35};
        case Difficulty::Hard: return {25, 29};
        case Difficulty::Expert: return {17, 24};
    }
}

} // namespace


Board generateGame(Difficulty difficulty) {
    u32 seed = static_cast<u32>(std::random_device{}());
    const auto [minimum, maximum] = clueRange(difficulty);
    LCG rnd{seed};

    for (int attempt = 0; attempt < 100; ++attempt) {
        Board board{};
        Constraints constraints;
        search(board, constraints, 1, &rnd);

        std::array<usize, 81> positions{};
        std::iota(positions.begin(), positions.end(), 0);
        for (usize i = positions.size() - 1; i > 0; --i) {
            std::swap(positions[i], positions[randomBelow(rnd, i + 1)]);
        }

        const u32 target = minimum + randomBelow(rnd, maximum - minimum + 1);
        u32 clues = positions.size();
        for (const usize position : positions) {
            const usize row = position / 9;
            const usize col = position % 9;
            const u32 digit = board[row][col];
            const u32 bit = 1u << (digit - 1);

            board[row][col] = 0;
            constraints.toggle(row, col, bit);
            if (search(board, constraints, 2) == 1) {
                if (--clues == target) return board;
            } else {
                constraints.toggle(row, col, bit);
                board[row][col] = digit;
            }
        }

        if (clues <= maximum) return board;
    }

    throw std::runtime_error("Could not generate a unique Sudoku puzzle .");
}

bool validateGame(const Board& board) {
    Board working = board;
    Constraints constraints;
    for (usize row = 0; row < working.size(); ++row) {
        for (usize col = 0; col < working[row].size(); ++col) {
            u32& digit = working[row][col];
            if (digit == static_cast<u32>(-1)) digit = 0;
            if (digit == 0) continue;
            if (digit > 9) return false;

            const u32 bit = 1u << (digit - 1);
            if ((constraints.candidates(row, col) & bit) == 0) return false;
            constraints.toggle(row, col, bit);
        }
    }

    return search(working, constraints, 2) == 1;
}

} // namespace Sudoku::Engine
