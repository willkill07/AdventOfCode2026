#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "utils.hpp"

constexpr std::size_t EXPANSIONS{8}, ALPHABET{128}, DIRECTIONS{4}, MASKS{1zu << DIRECTIONS}, SIZE{ALPHABET * MASKS};
constexpr std::int64_t INF{std::numeric_limits<std::int64_t>::max() / 2};
constexpr auto DIRS{std::views::iota(0zu, DIRECTIONS)};
enum Direction : std::size_t { NORTH, EAST, SOUTH, WEST };

using Path = std::vector<std::size_t>;
using Paths = std::array<Path, SIZE>;
using Costs = std::array<std::int64_t, SIZE>;
using Rooms = std::array<std::array<std::string, 2>, ALPHABET>;

// Unordered doorway pairs are indexed by their two-bit direction mask.
constexpr std::size_t index(std::size_t room, std::size_t from, std::size_t to) {
    return room * MASKS + ((1zu << from) | (1zu << to));
}

// Discover shortest paths as sequences of child-room distance indices.
constexpr Paths deploy(Rooms const& rooms, std::size_t n, Costs const& costs, bool mundane) {
    Paths paths{};
    paths[0] = {0};
    std::size_t const stride{mundane ? 1zu : DIRECTIONS}, size{n * n * stride};
    std::array const cells{n / 2, n * (n / 2 + 1) - 1, n * (n - 1) + n / 2, n * (n / 2)};
    auto const ports{DIRS | std::views::transform([&](std::size_t d) {
        return cells[d] * stride + (mundane ? 0zu : d);
    }) | to_array<DIRECTIONS>};
    auto const adjacent{std::views::iota(0zu, size) | std::views::transform([&](std::size_t v) {
        std::size_t const c{v / stride}, dir{v % stride};
        std::array const neighbors{c < n ? c : c - n, c % n == n - 1 ? c : c + 1, c / n == n - 1 ? c : c + n, c % n == 0 ? c : c - 1};
        return DIRS | std::views::transform([&](std::size_t d) {
            if (not mundane and d != dir) return c * stride + d;
            return neighbors[d] == c ? v : neighbors[d] * stride + (mundane ? 0zu : d ^ 2zu);
        }) | to_array<DIRECTIONS>;
    }) | std::ranges::to<std::vector>()};
    std::vector dist(size, INF);
    std::vector<std::size_t> prev(size), queue;
    for (auto [id, room] : rooms | std::views::enumerate) {
        std::string_view const grid{room[mundane]};
        if (grid.empty()) continue;
        auto const weight = [&](auto a, auto b) {
            return a / stride == b / stride ? index(static_cast<std::size_t>(grid[a / stride]), a % stride, b % stride) : 0zu;
        };
        for (std::size_t from : DIRS | std::views::take(DIRECTIONS - 1)) {
            std::ranges::fill(dist, INF);
            queue.assign(1, ports[from]);
            dist[ports[from]] = 0;
            for (std::size_t i{}; i < queue.size(); ++i) {
                std::size_t const v{queue[i]};
                for (std::size_t target : adjacent[v]) {
                    if (target == v or grid[target / stride] == '#') continue;
                    if (std::int64_t const candidate{dist[v] + costs[weight(v, target)]}; candidate < dist[target]) {
                        dist[target] = candidate;
                        prev[target] = v;
                        queue.push_back(target);
                    }
                }
            }
            for (std::size_t to : DIRS | std::views::drop(from + 1)) {
                if (dist[ports[to]] == INF) continue;
                auto& path{paths[index(static_cast<std::size_t>(id), from, to)]};
                for (auto v{ports[to]}; v != ports[from]; v = prev[v]) {
                    path.push_back(weight(prev[v], v));
                }
            }
        }
    }
    return paths;
}

constexpr Costs expand(Paths const& paths, Costs const& costs) {
    auto const cost_at{make_indexer(std::span{costs})};
    return paths | std::views::transform([&](Path const& path) {
        return path.empty() ? INF : std::ranges::fold_left(path | std::views::transform(cost_at), std::int64_t{}, std::plus{});
    }) | to_array<SIZE>;
}

constexpr auto solve = [] {
    constexpr static char data_str[]{
        #embed "inputs/day12.in"
    };
    std::string_view const input{data_str, sizeof(data_str)};
    Rooms rooms{};
    std::size_t name{0};
    std::size_t n{0};
    for (auto line : split_nonempty(input, '\n')) {
        if (line.starts_with("Room")) {
            name = static_cast<std::size_t>(line[6]);
            continue;
        }
        n = line.size();
        rooms[name][line.front() == '#' or line.front() == '.'].append(line);
    }
    Costs costs{};
    costs[0] = 1;
    costs = expand(deploy(rooms, n, costs, true), costs);
    // For this input, optimal paths remain stable across recursive expansions.
    auto const paths{deploy(rooms, n, costs, false)};
    return std::ranges::fold_left(std::views::repeat(0, EXPANSIONS + 1), costs, [&](auto const& acc, auto) { return expand(paths, acc); })[index('T', WEST, EAST)];
}();

int main() {
    std::println("Part 1: {}", solve);
}
