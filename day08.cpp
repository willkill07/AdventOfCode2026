#include <algorithm>
#include <array>
#include <charconv>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>

struct Input {
    std::string_view seed;
    std::size_t start;
    std::size_t length;

    template <std::size_t N>
    constexpr std::array<char, N> extract() const {
        std::array<char, N> result{};
        std::ranges::transform(std::views::iota(0zu, N), result.begin(), [this](std::size_t i) { return at(start - 1 + i); });
        return result;
    }

private:
    constexpr static std::size_t triangular(std::size_t n) {
        if (n & 1zu) {
            return n * ((n + 1zu) / 2zu);
        } else {
            return (n / 2zu) * (n + 1zu);
        }
    }

    constexpr static std::size_t find_step(std::size_t k) {
        std::size_t lo{1};
        std::size_t hi{1};
        while (triangular(hi) <= k) hi *= 2zu;
        while (lo < hi) {
            std::size_t const mid{lo + (hi - lo) / 2zu};
            if (triangular(mid) <= k) {
                lo = mid + 1zu;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    constexpr char at(std::size_t i) const {
        while (i >= seed.size()) {
            std::size_t const k{i - seed.size()};
            std::size_t const n{find_step(k)};
            std::size_t const offset{k - triangular(n - 1zu)};
            i = 2zu * n - 2zu - offset;
        }
        return seed[i];
    }
};

constexpr Input parse(std::string_view input) {
    constexpr static auto num = [](std::string_view s) {
        std::size_t n{};
        std::from_chars(s.data(), s.data() + s.size(), n);
        return n;
    };
    std::size_t const space1{input.find(": ")};
    std::size_t const end1{input.find('\n', space1)};
    std::size_t const space2{input.find(": ", end1)};
    std::size_t const end2{input.find('\n', space2)};
    std::size_t const space3{input.find(": ", end2)};
    std::size_t const end3{input.find('\n', space3)};
    std::string_view const seed{input.substr(space1 + 2, end1 - (space1 + 2))};
    std::size_t const start{num(input.substr(space2 + 2, end2 - (space2 + 2)))};
    std::size_t const length{num(input.substr(space3 + 2, end3 - (space3 + 2)))};
    return Input{seed, start, length};
}

constexpr static auto solve = [] {
    constexpr static char data_str[] {
        #embed "inputs/day08.in"
    };
    constexpr Input p1{parse(std::string_view{data_str, sizeof(data_str)})};
    Input p2{p1};
    p2.start += 100'000'000'000'000zu;
    return std::pair{p1.extract<p1.length>(), p2.extract<p1.length>()};
}();

constexpr auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", std::string_view{part1});
    std::println("Part 2: {}", std::string_view{part2});
}
