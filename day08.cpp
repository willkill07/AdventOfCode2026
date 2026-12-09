#include <algorithm>
#include <array>
#include <charconv>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>

class Input {
    std::string_view seed{};
    std::size_t start{0};
    std::size_t length{0};

    constexpr char at(std::size_t i) const {
        constexpr static auto find_step = [](std::size_t k) {
            std::size_t n{k + 1};
            while (true) {
                std::size_t const next{(n + 2zu * k / n + 1zu) / 2zu};
                if (next >= n) return n;
                n = next;
            }
        };
        while (i >= seed.size()) {
            std::size_t const k{i - seed.size()};
            std::size_t const n{find_step(k)};
            i = (n - 1zu) * (n + 4zu) / 2zu - k;
        }
        return seed[i];
    }

public:
    constexpr Input(Input const& base, std::size_t offset) : Input{base} { start += offset; }

    constexpr Input(std::string_view input) {
        auto const next = [&] {
            input.remove_prefix(input.find(": ") + 2zu);
            return input.substr(0, input.find('\n'));
        };
        auto const num = [](std::string_view s) {
            std::size_t n{};
            std::from_chars(s.data(), s.data() + s.size(), n);
            return n;
        };
        seed = next();
        start = num(next());
        length = num(next());
    }

    template <std::size_t N>
    constexpr std::array<char, N> extract() const {
        std::array<char, N> result{};
        std::ranges::transform(std::views::iota(0zu, N), result.begin(), [this](std::size_t i) { return at(start - 1 + i); });
        return result;
    }

    constexpr std::size_t N() const noexcept { return length; }
};

constexpr static auto solve = [] {
    constexpr static char data_str[] {
        #embed "inputs/day08.in"
    };
    constexpr Input p1{std::string_view{data_str, sizeof(data_str)}};
    constexpr Input p2{p1, 100'000'000'000'000zu};
    return std::pair{p1.extract<p1.N()>(), p2.extract<p2.N()>()};
}();

constexpr auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", std::string_view{part1});
    std::println("Part 2: {}", std::string_view{part2});
}
