#include "Solver.h"

#include "Constraints.h"

#include <bit>
#include <chrono>

namespace Sudoku::Solver {
namespace {

using Domains = std::array<u32, 81>;

constexpr auto makePeers() {
    std::array<std::array<usize, 20>, 81> peers{};
    for (usize cell = 0; cell < peers.size(); ++cell) {
        const usize row = cell / 9;
        const usize col = cell % 9;
        usize next = 0;
        for (usize other = 0; other < peers.size(); ++other) {
            if (cell == other) continue;
            if (row == other / 9 || col == other % 9 ||
                CSP::Constraints::block(row, col) ==
                    CSP::Constraints::block(other / 9, other % 9)) {
                peers[cell][next++] = other;
            }
        }
    }
    return peers;
}

constexpr auto peers = makePeers();

bool enforceArcConsistency(Domains& domains, SearchNode& node) {
    std::array<usize, 81> pending{};
    usize tail = 0;
    for (usize cell = 0; cell < domains.size(); ++cell) {
        if (std::has_single_bit(domains[cell])) pending[tail++] = cell;
    }

    // For Xi != Xj, every value of Xi has support when Xj has two or more
    // values. Only singleton Xj domains require revising their incoming arcs.
    for (usize head = 0; head < tail; ++head) {
        const usize cell = pending[head];
        const u32 excluded = domains[cell];
        for (const usize peer : peers[cell]) {
            u32& domain = domains[peer];
            if ((domain & excluded) == 0) continue;
            domain &= ~excluded;
            node.reductions.push_back({cell, peer,
                                       static_cast<u32>(std::countr_zero(excluded) + 1),
                                       domain});
            if (domain == 0) return false;
            if (std::has_single_bit(domain)) pending[tail++] = peer;
        }
    }
    return true;
}

bool complete(Domains& domains, SearchNode& node) {
    if (!enforceArcConsistency(domains, node)) return false;

    usize next = domains.size();
    int fewest = 10;
    for (usize cell = 0; cell < domains.size(); ++cell) {
        const int count = std::popcount(domains[cell]);
        if (count > 1 && count < fewest) {
            next = cell;
            fewest = count;
        }
    }
    if (next == domains.size()) {
        node.solved = true;
        return true;
    }

    for (u32 choices = domains[next]; choices != 0; choices &= choices - 1) {
        Domains branch = domains;
        const int digitIndex = std::countr_zero(choices);
        branch[next] = 1u << digitIndex;
        auto& child = node.children.emplace_back();
        child.guess = Assignment{next, static_cast<u32>(digitIndex + 1)};
        if (complete(branch, child)) {
            node.solved = true;
            domains = branch;
            return true;
        }
    }
    return false;
}

} // namespace

std::optional<SolveResult> solve(const Board& board) {
    const auto start = std::chrono::steady_clock::now();
    Domains domains{};
    for (usize cell = 0; cell < domains.size(); ++cell) {
        const u32 digit = board[cell / 9][cell % 9];
        if (digit == 0 || digit == static_cast<u32>(-1)) {
            domains[cell] = CSP::allDigits;
        } else {
            if (digit > 9) return std::nullopt;
            domains[cell] = 1u << (digit - 1);
        }
    }

    SolveResult result{};
    if (!complete(domains, result.record.tree)) return std::nullopt;

    for (usize cell = 0; cell < domains.size(); ++cell) {
        result.solution[cell / 9][cell % 9] = std::countr_zero(domains[cell]) + 1;
    }
    result.record.elapsedMilliseconds =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    return result;
}

} // namespace Sudoku::Solver
