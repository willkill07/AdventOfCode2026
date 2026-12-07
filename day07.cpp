#include <charconv>
#include <flat_map>
#include <functional>
#include <numeric>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

struct Point {
    std::int64_t x{0};
    std::int64_t y{0};

    constexpr bool operator==(Point const&) const noexcept = default;
    constexpr Point operator-(Point const& other) const noexcept { return {x - other.x, y - other.y}; }
    constexpr Point operator*(std::int64_t n) const noexcept { return {x * n, y * n}; }
    constexpr Point operator/(std::int64_t n) const noexcept { return {x / n, y / n}; }
};

struct Equation {
    std::flat_map<std::size_t, std::int64_t, std::greater<>> terms;
    Point rhs{0, 0};

    constexpr void add(std::size_t id, std::int64_t coefficient) {
        auto const it{terms.try_emplace(id, 0).first};
        if ((it->second += coefficient) == 0) {
            terms.erase(it);
        }
    }

    constexpr void normalize() {
        std::int64_t divisor{0};
        for (auto coefficient : terms | std::views::values) {
            divisor = std::gcd(divisor, coefficient);
            if (divisor == 1) return;
        }
        divisor = std::gcd(divisor, std::gcd(rhs.x, rhs.y));
        if (divisor == 1) return;
        for (auto& coefficient : terms | std::views::values) {
            coefficient /= divisor;
        }
        rhs = rhs / divisor;
    }

    constexpr void eliminate(Equation const& other) {
        std::int64_t a{terms.begin()->second};
        std::int64_t b{other.terms.begin()->second};
        std::int64_t const divisor{std::gcd(a, b)};
        a /= divisor;
        b /= divisor;
        if (b != 1) {
            for (auto& coefficient : terms | std::views::values) {
                coefficient *= b;
            }
        }
        for (auto const& [id, coefficient] : other.terms) {
            add(id, -a * coefficient);
        }
        rhs = rhs * b - other.rhs * a;
    }
};

struct Equations {
    std::flat_map<std::string_view, std::size_t> names;
    std::vector<Equation> pivots{1};

    constexpr Equations(std::string_view input) {
        constexpr static auto num = [] (std::string_view s) {
            if (s.starts_with('+')) s.remove_prefix(1);
            std::int64_t n{};
            std::from_chars(s.data(), s.data() + s.size(), n);
            return n;
        };
        constexpr static auto pair = [] (std::string_view s) {
            std::size_t const comma{s.find(',')};
            return Point{num(s.substr(0, comma)), num(s.substr(comma + 1))};
        };
        for (auto range : input | std::views::split('\n')) {
            if (range.empty()) continue;
            std::string_view line{range};
            auto const is{line.find(" is ")};
            auto const id{intern(line.substr(0, is))};
            line.remove_prefix(is + 4);
            Equation equation;
            bool const between{line.starts_with("between ")};
            equation.add(id, between ? 2 : 1);
            if (between) {
                line.remove_prefix(8);
                auto const pos{line.find(" and ")};
                equation.add(intern(line.substr(0, pos)), -1);
                equation.add(intern(line.substr(pos + 5)), -1);
            } else if (line.starts_with("at ")) {
                equation.rhs = pair(line.substr(3));
            } else {
                auto const pos{line.find(" from ")};
                equation.add(intern(line.substr(pos + 6)), -1);
                equation.rhs = pair(line.substr(0, pos));
            }
            insert(std::move(equation));
        }
    }

    constexpr std::size_t intern(std::string_view key) {
        auto const [it, inserted]{names.try_emplace(key, pivots.size())};
        if (inserted) pivots.emplace_back();
        return it->second;
    }

    constexpr void reduce(Equation& equation) const {
        while (not equation.terms.empty()) {
            auto const& pivot{pivots[equation.terms.begin()->first]};
            if (pivot.terms.empty()) break;
            equation.eliminate(pivot);
        }
    }

    constexpr void insert(Equation equation) {
        reduce(equation);
        if (equation.terms.empty()) return;
        equation.normalize();
        pivots[equation.terms.begin()->first] = std::move(equation);
    }

    constexpr Point resolve(std::string_view key) const {
        Equation equation{{{names.at(key), -1}, {0, 1}}};
        reduce(equation);
        return equation.rhs / (equation.terms.begin()->second);
    }
};

constexpr static auto solve = [] {
    constexpr static char data_str[]{
        #embed "inputs/day07.in"
    };
    Equations const equations{std::string_view{data_str, sizeof(data_str)}};
    return std::pair{equations.resolve("SHOVEL"), equations.resolve("X")};
}();

const auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {},{}", part1.x, part1.y);
    std::println("Part 2: {},{}", part2.x, part2.y);
}
