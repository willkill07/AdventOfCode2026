#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <initializer_list>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

// Invariant: directions are implicitly ordered clockwise so XOR with 2 reverses a direction.
constexpr auto DIRS{std::views::iota(0u, 4u)};
constexpr unsigned DIR_MASK{(1u << DIRS.size()) - 1};
constexpr std::array PREVIOUS_DIRS{0u, 3u}; // North and west

// Both lookup tables are indexed by the four-bit connection mask.
constexpr std::string_view SHAPES{"#  L |F  J- 7  ."};
constexpr std::array COSTS{0u, 0u, 0u, 11u, 0u, 2u, 5u, 0u, 0u, 13u, 3u, 0u, 7u, 0u, 0u, 0u};

// Solve by propagating degree constraints and preventing premature cycles.
// Since every trace has degree two, connected paths can be tracked solely by
// their endpoints, allowing constant-time merges without graph traversal.
// Assumes consistent input and that deterministic deductions suffice to
// reconstruct the complete circuit. Contradictions are not checked.
class Board {
    std::size_t const stride;                           // Padded row width
    std::array<std::size_t, DIRS.size()> const offsets; // Relative neighbor indices
    std::vector<unsigned> grid;                         // High nibble: required; low nibble: undecided
    std::vector<std::size_t> endpoints;                 // Opposite endpoints of active paths
    std::vector<std::size_t> pending;                   // Work stack of actionable tiles
    std::size_t components{0};                          // Number of connected components
    std::size_t score{0};                               // Accumulated printing cost
    bool prevent_cycles{false};                         // Part Two cycle constraint

    constexpr void schedule(std::size_t i) {
        if (unsigned const tile{grid[i]}; (tile & DIR_MASK) and (std::popcount(tile) == 2 or std::popcount(tile >> 4) == 2)) {
            pending.push_back(i);
        }
    }

    constexpr void forbid_cycle(std::size_t first, std::size_t last) {
        if (not prevent_cycles or components <= 1) return;
        if (auto const it{std::ranges::find(offsets, last - first)}; it != offsets.end()) {
            set_edge(first, static_cast<unsigned>(it - offsets.begin()), false);
        }
    }

    constexpr void set_edge(std::size_t i, unsigned dir, bool connect) {
        unsigned const bit{1u << dir};
        if (not (grid[i] & bit)) return;
        std::size_t const j{i + offsets[dir]};
        for (auto const& [pos, mask] : {std::pair{i, bit}, std::pair{j, 1u << (dir ^ 2u)}}) {
            unsigned& tile{grid[pos]};
            tile ^= connect ? mask | (mask << 4) : mask;
            if (unsigned const cost{connect ? COSTS[tile >> 4] : 0u}; cost) {
                score += cost * (pos / stride + 1'000zu * (pos % stride - 1));
            }
            schedule(pos);
        }
        if (not connect) return;
        std::size_t const first{endpoints[i]};
        std::size_t const last{endpoints[j]};
        if (first == j) return;
        endpoints[first] = last;
        endpoints[last] = first;
        --components;
        forbid_cycle(first, last);
    }

public:
    constexpr explicit Board(std::string_view input)
    : stride{input.find('\n') + 2zu}
    , offsets{0zu - stride, 1zu, stride, 0zu - 1zu}
    , grid(((input.size() + 1zu) / (stride - 1zu) + 2zu) * stride)
    , endpoints(grid.size()) {
        pending.reserve(grid.size());
        auto const for_each_tile{[&](auto const& fn) {
            for (auto const [idx, c] : input | std::views::enumerate) {
                if (c == '#' or c == '\n') continue;
                std::size_t const i{static_cast<std::size_t>(idx)};
                // Account for the extra padding column per row and the initial border.
                fn(i + i / (stride - 1zu) + stride + 1zu, c);
            }
        }};
        for_each_tile([&](std::size_t i, char) {
            endpoints[i] = i;
            ++components;
            for (unsigned const dir : PREVIOUS_DIRS) {
                std::size_t const j{i + offsets[dir]};
                if (endpoints[j]) {
                    grid[i] |= 1u << dir;
                    grid[j] |= 1u << (dir ^ 2u);
                }
            }
        });
        for_each_tile([&](std::size_t i, char c) {
            if (unsigned const shape{static_cast<unsigned>(SHAPES.find(c))}; shape != DIR_MASK) {
                for (unsigned const dir : DIRS) {
                    set_edge(i, dir, (shape & (1u << dir)) != 0);
                }
            }
            schedule(i);
        });
    }

    [[nodiscard]] constexpr std::size_t solve(bool repair = false) {
        if (repair and not std::exchange(prevent_cycles, true)) {
            for (std::size_t const i : std::views::iota(0zu, endpoints.size())) {
                if (std::size_t const other{endpoints[i]}; other > i and std::has_single_bit(grid[i] >> 4)) {
                    forbid_cycle(i, other);
                }
            }
        }
        while (not pending.empty()) {
            std::size_t const i{pending.back()};
            pending.pop_back();
            unsigned const tile{grid[i]};
            if (not (tile & DIR_MASK)) continue;
            for (bool const force{std::popcount(tile) == 2}; unsigned const dir : DIRS) {
                set_edge(i, dir, force);
            }
        }
        return score;
    }
};

constexpr auto solve = [] {
    constexpr char data_str[]{
        #embed "inputs/day09.in"
    };
    Board board{{data_str, sizeof(data_str)}};
    return std::pair{board.solve(), board.solve(true)};
}();

constexpr auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
