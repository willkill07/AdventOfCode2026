#include <algorithm>
#include <array>
#include <flat_map>
#include <functional>
#include <limits>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

#include "utils.hpp"

constexpr std::size_t NONE{std::numeric_limits<std::size_t>::max()};
constexpr auto DIRS{std::views::iota(0zu, 4zu)};

struct Node {
    std::array<std::size_t, 4> moves;
    std::array<std::array<std::size_t, 2>, 4> reverse;
};

struct Maze {
    std::vector<Node> nodes;
    std::size_t goal{NONE}, distance{};

    [[nodiscard]] constexpr std::size_t size() const { return nodes.size(); }
};

[[nodiscard]] constexpr std::vector<Maze> parse(std::string_view grid) {
    std::vector<std::size_t> ids(grid.size(), NONE);
    std::size_t const stride{grid.find('\n') + 1};
    std::array const offsets{0zu - stride, 0zu - 1, stride, 1zu};
    return std::views::iota(0zu, grid.size()) |
        std::views::filter([&](std::size_t i) { return grid[i] == '@'; }) |
        std::views::transform([&](std::size_t start) {
            Maze maze;
            std::vector<std::pair<std::size_t, std::size_t>> pending{{start, 0}};
            ids[start] = 0;
            for (std::size_t i{0zu}; i < pending.size(); ++i) {
                auto const [pos, distance] = pending[i];
                if (grid[pos] == 'S') {
                    maze.goal = i;
                    maze.distance = distance;
                }
                auto& [moves, reverse] = maze.nodes.emplace_back();
                moves = offsets | std::views::transform([&](std::size_t offset) {
                    std::size_t const next{pos + offset};
                    if (grid[next] == '#') return i;
                    if (ids[next] == NONE) {
                        ids[next] = pending.size();
                        pending.emplace_back(next, distance + 1);
                    }
                    return ids[next];
                }) | to_array<offsets.size()>;
                reverse = DIRS | std::views::transform([&](std::size_t dir) {
                    std::size_t const prev{moves[dir ^ 2zu]};
                    return std::array{prev == i ? NONE : prev, moves[dir] == i ? i : NONE};
                }) | to_array<DIRS.size()>;
            }
            return maze;
        }) |
        std::ranges::to<std::vector>();
}

struct Pair {
    Maze const& a;
    Maze const& b;

    [[nodiscard]] constexpr std::size_t size() const { return a.size() * b.size(); }
    [[nodiscard]] constexpr std::size_t goal() const { return a.goal * b.size() + b.goal; }

    template <bool REVERSE>
    [[nodiscard]] constexpr bool neighbors(std::size_t state, auto const& visit) const {
        auto const width{b.size()};
        auto const& left{a.nodes[state / width]};
        auto const& right{b.nodes[state % width]};
        for (auto dir : DIRS) {
            if constexpr (REVERSE) {
                for (auto x : left.reverse[dir]) {
                    if (x == NONE) continue;
                    for (auto y : right.reverse[dir]) {
                        if (y != NONE and visit(x * width + y)) return true;
                    }
                }
            } else {
                if (visit(left.moves[dir] * width + right.moves[dir])) return true;
            }
        }
        return false;
    }
};

[[nodiscard]] constexpr std::vector<std::size_t> project(Pair pair) {
    std::vector<std::size_t> distance(pair.size(), NONE);
    std::vector<std::size_t> pending{pair.goal()};
    distance[pair.goal()] = 0;
    for (std::size_t i{0zu}; i < pending.size(); ++i) {
        std::size_t const state{pending[i]};
        (void)pair.neighbors<true>(state, [&](std::size_t next) {
            if (distance[next] != NONE) return false;
            distance[next] = distance[state] + 1;
            pending.push_back(next);
            return false;
        });
    }
    return distance;
}

[[nodiscard]] constexpr std::size_t bidirectional(Pair pair) {
    if (pair.goal() == 0) return 0;
    std::vector<unsigned char> visited(pair.size());
    std::array frontiers{std::vector<std::size_t>{0}, std::vector<std::size_t>{pair.goal()}};
    std::vector<std::size_t> pending;
    visited[0] = 1;
    visited[pair.goal()] = 2;
    for (std::size_t depth{1zu}; not frontiers[0].empty() and not frontiers[1].empty(); ++depth) {
        bool const reverse{frontiers[1].size() < frontiers[0].size()};
        auto visit = [&, side = static_cast<unsigned char>(reverse + 1)](std::size_t next) {
            if (visited[next] == side) return false;
            if (visited[next]) return true;
            visited[next] = side;
            pending.push_back(next);
            return false;
        };
        auto& frontier{frontiers[reverse]};
        if (reverse
            ? std::ranges::any_of(frontier, [&](std::size_t state) { return pair.neighbors<true>(state, visit); })
            : std::ranges::any_of(frontier, [&](std::size_t state) { return pair.neighbors<false>(state, visit); })) {
            return depth;
        }
        frontier.swap(pending);
        pending.clear();
    }
    throw "No broadcast solution";
}

[[nodiscard]] constexpr std::size_t broadcast(std::vector<Maze> const& mazes) {
    std::size_t const count{mazes.size()};
    if (count == 0) return 0;
    if (count == 1) return mazes.front().distance;
    if (count == 2) return bidirectional({mazes[0], mazes[1]});
    struct Bound {
        std::size_t a;
        std::size_t b;
        std::size_t width;
        std::vector<std::size_t> distance;
    };
    std::vector<Bound> const bounds{std::views::iota(0zu, count) | std::views::transform([&](std::size_t a) {
        return std::views::iota(a + 1, count) | std::views::transform([&, a](std::size_t b) {
            return Bound{a, b, mazes[b].size(), project({mazes[a], mazes[b]})};
        });
    }) | std::views::join | std::ranges::to<std::vector>()};
    std::flat_map<std::size_t, std::size_t> best;
    std::vector<std::vector<std::pair<std::size_t, std::size_t>>> pending;
    std::vector<std::size_t> positions(count);
    std::vector<std::size_t> next(count);
    auto add = [&](std::size_t state, std::size_t steps) {
        auto& cost{best[state]};
        if (cost and cost <= steps + 1) return;
        cost = steps + 1;
        std::size_t const remaining{std::ranges::max(bounds | std::views::transform([&](Bound const& bound) {
            return bound.distance[next[bound.a] * bound.width + next[bound.b]];
        }))};
        if (remaining == NONE) return;
        std::size_t const total{steps + remaining};
        if (total >= pending.size()) {
            pending.resize(total + 1);
        }
        pending[total].emplace_back(state, steps);
    };
    add(0, 0);
    for (std::size_t total{0zu}; total < pending.size();) {
        if (pending[total].empty()) {
            ++total;
            continue;
        }
        auto [state, steps] = pending[total].back();
        pending[total].pop_back();
        if (best[state] != steps + 1) continue;
        if (total == steps) return steps;
        for (auto&& [pos, maze] : std::views::zip(positions, mazes)) {
            pos = state % maze.size();
            state /= maze.size();
        }
        for (std::size_t dir : DIRS) {
            std::size_t const successor{std::ranges::fold_left(std::views::zip(mazes, positions, next) | std::views::reverse, 0zu, [&](std::size_t succ, auto&& entry) {
                auto&& [maze, pos, dest] = entry;
                dest = maze.nodes[pos].moves[dir];
                return succ * maze.size() + dest;
            })};
            add(successor, steps + 1);
        }
    }
    throw "No broadcast solution";
}

constexpr auto solve{[] {
    constexpr char data_str[]{
        #embed "inputs/day10.in"
    };
    std::string_view input{data_str, sizeof(data_str)};
    return std::ranges::fold_left(std::views::split(input, std::string_view{"\n\n"}) | std::views::filter([](auto const& region) { return not region.empty(); }), std::pair{1zu, 1zu}, [](auto answer, auto region) {
        std::vector const mazes{parse(std::string_view{region})};
        answer.first *= std::ranges::fold_left(std::views::transform(mazes, &Maze::distance), 0zu, std::plus{});
        answer.second *= broadcast(mazes);
        return answer;
    });
}()};

constexpr auto [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
