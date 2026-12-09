#include <array>
#include <bit>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

// Directions are ordered clockwise so XOR with OPPOSITES reverses a direction.
constexpr unsigned DIRECTIONS{4};
constexpr unsigned NORTH{1u << 0}, EAST{1u << 1}, SOUTH{1u << 2}, WEST{1u << 3};
constexpr unsigned DIR_MASK{(1u << DIRECTIONS) - 1};
constexpr unsigned OPPOSITES{DIRECTIONS / 2};
constexpr int TRACE_DEGREE{2};
constexpr std::size_t COLUMN_FACTOR{1000};
constexpr std::size_t PADDING{2};

// Both lookup tables are indexed by the four-bit connection mask.
constexpr std::string_view SHAPES{"#  L |F  J- 7  ."};
constexpr std::array COSTS{0u, 0u, 0u, 11u, 0u, 2u, 5u, 0u, 0u, 13u, 3u, 0u, 7u, 0u, 0u, 0u};

// Solve by propagating degree constraints and preventing premature cycles.
// Since every trace has degree two, connected paths can be tracked solely by
// their endpoints, allowing constant-time merges without graph traversal.
// Assumes consistent input and that deterministic deductions suffice to
// reconstruct the complete circuit. Contradictions are not checked.
class Board {
    std::size_t const stride;                          // Padded row width
    std::array<std::size_t, DIRECTIONS> const offsets; // Relative neighbor indices
    // Upper nibble: required edges; lower nibble: undecided edges.
    // Invariant: A direction absent from both masks is forbidden.
    std::vector<unsigned> grid;                        // Packed required and undecided connections
    std::vector<std::size_t> endpoints;                // Opposite endpoints of active paths
    std::vector<std::size_t> pending{};                // Tiles awaiting constraint propagation
    std::size_t components{0};                         // Number of disconnected paths
    std::size_t score{0};                              // Accumulated printing cost
    bool prevent_cycles{false};                        // Enforce a single circuit

    constexpr void schedule(std::size_t i) {
        unsigned const tile{grid[i]};
        if ((tile & DIR_MASK) and (std::popcount(tile) == TRACE_DEGREE or std::popcount(tile >> 4) == TRACE_DEGREE)) {
            pending.push_back(i);
        }
    }

    constexpr void forbid_cycle(std::size_t first, std::size_t last) {
        if (not prevent_cycles or components <= 1) return;
        for (unsigned d{0}; d < DIRECTIONS; ++d) {
            if (first + offsets[d] == last) {
                set_edge(first, d, false);
                return;
            }
        }
    }

    constexpr void set_edge(std::size_t i, unsigned d, bool connect) {
        unsigned const bit{1u << d};
        if (not (grid[i] & bit)) return;
        std::size_t const j{i + offsets[d]};
        auto const update{[&](std::size_t pos, unsigned mask) {
            grid[pos] ^= connect ? mask | (mask << 4) : mask;
            if (unsigned const cost{connect ? COSTS[grid[pos] >> 4] : 0u}; cost) {
                score += cost * (pos / stride + COLUMN_FACTOR * (pos % stride - 1));
            }
            schedule(pos);
        }};
        update(i, bit);
        update(j, 1u << (d ^ OPPOSITES));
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
    : stride{input.find('\n') + PADDING}
    , offsets{0zu - stride, 1zu, stride, 0zu - 1zu}
    , grid(((input.size() + 1) / (stride - 1) + PADDING) * stride)
    , endpoints(grid.size()) {
        pending.reserve(grid.size());
        auto const for_each_tile{[&](auto const& fn) {
            for (auto const [y, row] : input | std::views::split('\n') | std::views::enumerate) {
                std::size_t const base{(static_cast<std::size_t>(y) + 1) * stride + 1};
                for (auto const [x, c] : row | std::views::enumerate) {
                    if (c != '#') {
                        fn(base + static_cast<std::size_t>(x), c);
                    }
                }
            }
        }};
        for_each_tile([&](std::size_t i, char) {
            endpoints[i] = i;
            ++components;
            if (endpoints[i - 1]) {
                grid[i] |= WEST;
                grid[i - 1] |= EAST;
            }
            if (endpoints[i - stride]) {
                grid[i] |= NORTH;
                grid[i - stride] |= SOUTH;
            }
        });
        for_each_tile([&](std::size_t i, char c) {
            unsigned const shape{static_cast<unsigned>(SHAPES.find(c))};
            if (shape != DIR_MASK) {
                for (unsigned d{0}; d < DIRECTIONS; ++d) {
                    set_edge(i, d, (shape & (1u << d)) != 0);
                }
            }
            schedule(i);
        });
    }

    constexpr std::size_t propagate(bool repair = false) {
        if (repair) {
            prevent_cycles = true;
            for (std::size_t i{stride}; i < grid.size() - stride; ++i) {
                if (endpoints[i] > i and std::has_single_bit(grid[i] >> 4)) {
                    forbid_cycle(i, endpoints[i]);
                }
            }
        }
        while (not pending.empty()) {
            std::size_t const i{pending.back()};
            pending.pop_back();
            unsigned const tile{grid[i]};
            if (not (tile & DIR_MASK)) continue;
            bool const force{std::popcount(tile) == TRACE_DEGREE};
            for (unsigned d{0}; d < DIRECTIONS; ++d) {
                set_edge(i, d, force);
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
    return std::pair{board.propagate(), board.propagate(true)};
}();

constexpr auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
