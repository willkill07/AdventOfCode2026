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
    constexpr Point operator/(std::int64_t n) noexcept { return {x / n, y / n}; }
};

using Terms = std::flat_map<std::size_t, std::int64_t, std::greater<>>;
using Term = Terms::value_type;

struct Equation {
    friend struct Equations;

    template <std::same_as<Term> ... Ts>
    constexpr Equation(Point const& rhs, Ts... terms) : terms{}, rhs{rhs} {
        (..., add(terms.first, terms.second));
    }

    template <std::same_as<Term> ... Ts>
    constexpr Equation(Ts... terms) : Equation{Point{0, 0}, terms...} {}

    constexpr decltype(auto) first_id(this auto&& self) { return self.terms.begin()->first; }
    constexpr decltype(auto) first_coeff(this auto&& self) { return self.terms.begin()->second; }

    constexpr void normalize() {
        std::int64_t div{0};
        for (long coeff : std::views::values(terms)) {
            if ((div = std::gcd(div, coeff)) == 1) return;
        }
        if ((div = std::gcd(div, std::gcd(rhs.x, rhs.y))) == 1) return;
        for (long& coeff : std::views::values(terms)) {
            coeff /= div;
        }
        rhs = rhs / div;
    }

    constexpr void eliminate(Equation const& other) {
        std::int64_t a{first_coeff()};
        std::int64_t b{other.first_coeff()};
        std::int64_t const div{std::gcd(a, b)};
        a /= div;
        b /= div;
        for (long& coeff : std::views::values(terms)) {
            coeff *= b;
        }
        for (auto const& [id, coeff] : other.terms) {
            add(id, -a * coeff);
        }
        rhs = rhs * b - other.rhs * a;
    }

private:
    constexpr void add(std::size_t id, std::int64_t coeff) {
        auto const it{terms.try_emplace(id, 0).first};
        if ((it->second += coeff) == 0) {
            terms.erase(it);
        }
    }

    Terms terms;
    Point rhs{0, 0};
};

struct Equations {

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
        for (auto range : std::views::split(input, '\n')) {
            if (range.empty()) continue;
            std::string_view line{range};
            auto const is{line.find(" is ")};
            auto const id{intern(line.substr(0, is))};
            line.remove_prefix(is + 4);
            if (bool const between{line.starts_with("between ")}; between) {
                line.remove_prefix(8);
                auto const pos{line.find(" and ")};
                insert(Equation{
                    Term{id, between ? 2l : 1l},
                    Term{intern(line.substr(0, pos)), -1l},
                    Term{intern(line.substr(pos + 5)), -1l},
                });
            } else if (line.starts_with("at ")) {
                insert(Equation{
                    pair(line.substr(3)),
                    Term{id, between ? 2l : 1l}
                });
            } else {
                auto const pos{line.find(" from ")};
                insert(Equation{
                    pair(line.substr(0, pos)),
                    Term{id, between ? 2l : 1l},
                    Term{intern(line.substr(pos + 6)), -1l}
                });
            }
        }
    }

    constexpr std::size_t intern(std::string_view key) {
        auto const [it, inserted]{names.try_emplace(key, pivots.size())};
        if (inserted) pivots.emplace_back();
        return it->second;
    }

    constexpr Point resolve(std::string_view key) const {
        Equation e{Term{names.at(key), -1l}, Term{0zu, 1l}};
        reduce(e);
        return e.rhs / e.first_coeff();
    }

private:

    constexpr void reduce(Equation& e) const {
        while (not e.terms.empty()) {
            Equation const& pivot{pivots[e.first_id()]};
            if (pivot.terms.empty()) break;
            e.eliminate(pivot);
        }
    }

    constexpr void insert(Equation e) {
        reduce(e);
        if (e.terms.empty()) return;
        e.normalize();
        pivots[e.first_id()] = std::move(e);
    }

    std::flat_map<std::string_view, std::size_t> names;
    std::vector<Equation> pivots{1};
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
