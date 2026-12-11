#include <algorithm>
#include <charconv>
#include <concepts>
#include <functional>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

constexpr std::int64_t ITEM{2026};
using Pair = std::pair<std::int64_t, std::int64_t>;

struct Instruction {
    std::int64_t value;
    std::int64_t boundary;
    std::int64_t sign;
    int condition;

    [[nodiscard]] constexpr bool applies(std::int64_t acc) const {
        return not condition or ((acc < boundary) == (condition < 0));
    }

    [[nodiscard]] constexpr std::int64_t operator()(std::int64_t acc) const {
        return applies(acc) ? sign * acc + value : acc;
    }

    [[nodiscard]] constexpr Pair operator()(Pair e, bool force = false) const {
        if (not force and not applies(e.first)) return e;
        return {sign * e.first + value + (sign < 0), sign * e.second};
    }
};

constexpr auto parse(std::string_view input) {
    constexpr static auto number{[](std::string_view s) {
        std::int64_t n{};
        std::from_chars(s.data(), s.data() + s.size(), n);
        return n;
    }};
    return input
        | std::views::split('\n')
        | std::views::filter(std::not_fn(std::ranges::empty))
        | std::views::transform([](auto const& line) {
            constexpr std::string_view PREFIX{"acc = "}, ADD{"acc + "};
            std::string_view const s{std::string_view{line}.substr(PREFIX.size())};
            bool const reflect{not s.starts_with(ADD)};
            std::size_t const pos{s.find_first_of("<>")};
            int const condition{pos == s.npos ? 0 : s[pos] == '<' ? -1 : 1};
            return Instruction{
                .value = number(s.substr(reflect ? 0zu : ADD.size())),
                .boundary = condition ? number(s.substr(pos + 2zu)) + (condition > 0) : 0,
                .sign = reflect ? -1 : 1,
                .condition = condition
            };
        });
}

struct State {
    std::int64_t acc{ITEM};
    std::int64_t baseline{1};
    std::vector<Pair> events;

    template<std::predicate<std::int64_t> Pred = decltype([](auto) { return true; })>
    [[nodiscard]] constexpr std::int64_t sum(Pred p = {}) const {
        return std::ranges::fold_left(events, std::int64_t{0}, [&](std::int64_t total, Pair const& e) {
            return total + (p(e.first) ? e.second : 0);
        });
    }

    [[nodiscard]] constexpr std::int64_t operator()(std::int64_t value) const {
        return baseline + sum(std::bind_back(std::less_equal{}, value));
    }

    constexpr State advance(this State self, Instruction const& ins) {
        auto const& [value, boundary, sign, condition] = ins;
        self.acc = ins(self.acc);
        std::int64_t const delta{condition ? condition * self(boundary - 1) : 0};
        if (sign < 0) {
            self.baseline = condition < 0 ? 0 : self.baseline * (1 + condition) + self.sum();
        }
        std::ranges::transform(self.events, self.events.begin(), ins);
        if (delta) {
            self.events.push_back(ins(Pair{boundary, delta}, true));
            self.events.emplace_back(boundary, -delta);
        }
        return self;
    }
};

constexpr auto solve = [] {
    constexpr char data_str[]{
        #embed "inputs/day11.in"
    };
    auto const state{std::ranges::fold_left(parse({data_str, sizeof(data_str)}), State{}, &State::advance)};
    return std::pair{state.acc, state(ITEM)};
}();

constexpr auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
