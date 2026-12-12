#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <flat_map>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <tuple>
#include <utility>

#include "utils.hpp"

struct Light {
    std::array<std::size_t, 4> neighbors{};
    std::size_t degree{};

    constexpr void connect(std::size_t id) noexcept {
        neighbors[degree++] = id;
    }

    constexpr auto connections() const noexcept {
        return std::span{neighbors}.first(degree);
    }
};

using Lights = std::flat_map<std::size_t, Light>;

struct Point {
    int x{0};
    int y{0};

    constexpr Point operator+(Point const& p) const noexcept { return {x + p.x, y + p.y}; }
    constexpr Point operator-(Point const& p) const noexcept { return {x - p.x, y - p.y}; }
    constexpr Point operator*(Point const& p) const noexcept { return {x * p.x, y * p.y}; }
    constexpr Point transpose() const noexcept { return {y, x}; }
};

constexpr auto make_lights(std::string_view input) {
    constexpr auto num = [](std::string_view s) {
        std::size_t n{};
        std::from_chars(s.data(), s.data() + s.size(), n);
        return n;
    };
    auto edges{input
        | std::views::split('\n')
        | std::views::filter([](auto const& line) { return not line.empty(); })
        | std::views::transform([=](auto const& token) {
            std::string_view const line{token};
            std::size_t const dash{line.find('-')};
            std::size_t const from{num(line.substr(0, dash))};
            return line.substr(dash + 1)
                | std::views::split(',')
                | std::views::transform([=](auto const& neighbor) {
                    return std::pair{from, num(std::string_view{neighbor})};
                });
        })
        | std::views::join};
    Lights lights;
    for (auto const [from, to] : edges) {
        lights[from].connect(to);
        lights[to].connect(from);
    }
    return lights;
}

constexpr std::size_t corner(Lights const& lights) {
    for (auto const& [id, light] : lights) {
        if (light.degree == 2zu) return id;
    }
    throw "Missing corner";
}

constexpr std::size_t side_length(Lights const& lights) {
    return 2zu + static_cast<std::size_t>(std::ranges::count(lights.values(), 3zu, &Light::degree)) / 4zu;
}

constexpr std::size_t diagonal(Lights const& lights, std::size_t curr, std::size_t a, std::size_t b) {
    std::span const neighbors{lights.at(a).connections()};
    std::span const opposite{lights.at(b).connections()};
    auto const it{std::ranges::find_if(neighbors, [&](std::size_t id) {
        return id != curr and std::ranges::contains(opposite, id);
    })};
    return it == neighbors.end() ? 0zu : *it;
}

constexpr std::size_t straight(Lights const& lights, std::size_t prev, std::size_t curr) {
    for (std::size_t const next : lights.at(curr).connections()) {
        if (next != prev and diagonal(lights, curr, prev, next) == 0zu) return next;
    }
    return 0zu;
}

constexpr std::size_t solve_part1(Lights const& lights) {
    std::size_t const side{side_length(lights)};
    std::size_t curr{corner(lights)};
    std::array<std::size_t, 2> prev{};
    // walk the diagonal (side / 2) steps
    for (std::size_t step{0}; step < side / 2; ++step) {
        // The corner and each diagonal step have two forward neighbors.
        std::array const next{lights.at(curr).connections() | std::views::filter([&](std::size_t id) { return not std::ranges::contains(prev, id); }) | to_array<2>};
        curr = diagonal(lights, curr, next[0], next[1]);
        prev = next;
    }
    return curr;
}

constexpr Point solve_part2(Lights const& lights) {
    constexpr std::array ids{1zu, 2zu, 2026zu};
    constexpr std::array anchors{Point{47, 30}, Point{29, 59}};
    std::array<Point, ids.size()> positions{};
    std::size_t found{0};
    std::size_t row{corner(lights)};
    std::size_t right{lights.at(row).connections()[0]};
    std::size_t down{lights.at(row).connections()[1]};
    // determine the relative positions of the lights of interest
    for (int y{0}; true ; ++y) {
        std::size_t curr{row};
        std::size_t next{right};
        for (int x{0}; curr != 0zu; ++x) {
            for (auto&& [id, position] : std::views::zip(ids, positions)) {
                if (id != curr) continue;
                position = {x, y};
                ++found;
                break;
            }
            if (found == ids.size()) break;
            std::tie(curr, next) = std::tuple{next, next == 0zu ? 0zu : straight(lights, curr, next)};
        }
        if (down == 0zu or found == ids.size()) break;
        std::tie(row, right, down) = std::tuple{down, diagonal(lights, row, right, down), straight(lights, row, down)};
    }
    auto const [p1, p2, target] = positions;
    // determine the orientation from the displacement between the anchors
    Point const relative{p2 - p1};
    Point const absolute{anchors[1] - anchors[0]};
    bool const swap{relative.x != absolute.x and relative.x != -absolute.x};
    Point const aligned{swap ? relative.transpose() : relative};
    Point const signs{absolute.x / aligned.x, absolute.y / aligned.y};
    Point const p{target - p1};
    return anchors[0] + (swap ? p.transpose() : p) * (signs);
}

constexpr static auto solve = [] {
    constexpr static char data_str[]{
        #embed "inputs/day06.in"
    };
    auto const lights{make_lights({data_str, sizeof(data_str)})};
    return std::pair{solve_part1(lights), solve_part2(lights)};
}();

const auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {},{}", part2.x, part2.y);
}
