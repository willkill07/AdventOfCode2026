#include <print>
#include <string_view>
#include <utility>

constexpr static std::string_view ORDER{"roygbv"};
constexpr static std::size_t N{ORDER.size()};

constexpr std::size_t count_steps(std::string_view input) {
    std::size_t last{0};
    std::size_t wraps{0};
    for (char curr : input) {
        std::size_t const next{ORDER.find(curr)};
        wraps += next <= last;
        last = next;
    }
    return N * wraps + last;
}

constexpr std::size_t count_max_steps(std::string_view input) {
    auto const last{ORDER.find_first_of(input, 1)};
    return N * input.size() - (last == std::string_view::npos ? 0 : N - last);
}

constexpr static auto solve = [] {
    constexpr static char data_str[] {
        #embed "inputs/day02.in"
    };
    constexpr static std::string_view input{data_str, data_str + sizeof(data_str)};
    return std::pair{count_steps(input), count_max_steps(input)};
}();

constexpr auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
