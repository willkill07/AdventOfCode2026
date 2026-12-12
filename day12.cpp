#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "utils.hpp"

constexpr std::size_t EXPANSIONS{8}, ALPHABET{128}, DIRECTIONS{4};
constexpr std::size_t MASKS{1zu << DIRECTIONS}, SIZE{ALPHABET * MASKS};
constexpr std::int64_t INF{std::numeric_limits<std::int64_t>::max() / 2};
constexpr auto DIRS{std::views::iota(0zu, DIRECTIONS)};
enum Direction : std::size_t { NORTH, EAST, SOUTH, WEST };

using Path = std::vector<std::size_t>;
using Paths = std::array<Path, SIZE>;
using Costs = std::array<std::int64_t, SIZE>;
using Rooms = std::array<std::array<std::string, 2>, ALPHABET>;

constexpr auto index(std::size_t room, std::size_t from, std::size_t to) {
    return room * MASKS + ((1zu << from) | (1zu << to));
}

constexpr Paths deploy(Rooms const& rooms, std::size_t n, Costs const& costs, bool mundane) {
    Paths paths{};
    paths[0] = {0};
    std::size_t const stride{mundane ? 1zu : DIRECTIONS}, size{n * n * stride};
    auto const ports{std::array{n / 2, n * (n / 2 + 1) - 1, n * (n - 1) + n / 2, n * (n / 2)} | std::views::enumerate | std::views::transform([&](auto p) {
        auto const [dir, cell] = p;
        return cell * stride + (mundane ? 0zu : static_cast<std::size_t>(dir));
    }) | to_array<DIRECTIONS>};
    auto const adjacent{std::views::iota(0zu, size) | std::views::transform([&](auto v) {
        auto const c{v / stride}, dir{v % stride};
        std::array const cells{c < n ? c : c - n, c % n == n - 1 ? c : c + 1, c / n == n - 1 ? c : c + n, c % n == 0 ? c : c - 1};
        return DIRS | std::views::transform([&](auto d) {
            if (not mundane and d != dir) return c * stride + d;
            return cells[d] == c ? v : cells[d] * stride + (mundane ? 0zu : d ^ 2zu);
        }) | to_array<DIRECTIONS>;
    }) | std::ranges::to<std::vector>()};
    for (auto [id, room] : rooms | std::views::enumerate) {
        auto const& grid{room[mundane]};
        if (grid.empty()) continue;
        auto const weight = [&](auto a, auto b) {
            return not mundane and a / stride == b / stride ? index(static_cast<std::size_t>(grid[a / stride]), a % stride, b % stride) : 0zu;
        };
        for (auto from : DIRS | std::views::take(DIRECTIONS - 1)) {
            std::vector dist(size, INF);
            std::vector<std::size_t> prev(size), queue{ports[from]};
            dist[ports[from]] = 0;
            for (std::size_t i{}; i < queue.size(); ++i) {
                auto const v{queue[i]};
                for (auto target : adjacent[v]) {
                    if (target == v or grid[target / stride] == '#') continue;
                    auto const candidate{dist[v] + costs[weight(v, target)]};
                    if (candidate >= dist[target]) continue;
                    dist[target] = candidate;
                    prev[target] = v;
                    queue.push_back(target);
                }
            }
            for (auto to : DIRS | std::views::drop(from + 1)) {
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
    return paths | std::views::transform([&](Path const& path) {
        return path.empty() ? INF : std::ranges::fold_left(path, std::int64_t{}, [&](auto sum, auto i) { return sum + costs[i]; });
    }) | to_array<SIZE>;
}

constexpr auto solve = [] {
    constexpr static char data_str[]{
        #embed "inputs/day12.in"
    };
    std::string_view input{data_str, sizeof(data_str)};
    Rooms rooms{};
    std::size_t name{};
    std::size_t n{};
    for (auto line : input | std::views::split('\n') | std::views::transform([](auto r) { return std::string_view{r}; }) | std::views::filter([](auto s) { return not s.empty(); })) {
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
    auto const paths{deploy(rooms, n, costs, false)};
    return std::ranges::fold_left(std::views::iota(0zu, EXPANSIONS + 1), costs, [&](auto const& acc, auto) { return expand(paths, acc); })[index('T', WEST, EAST)];
}();

int main() {
    std::println("Part 1: {}", solve);
}
