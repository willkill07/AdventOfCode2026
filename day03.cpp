#include <print>
#include <string_view>
#include <utility>

constexpr static auto solve = [] {
    constexpr static char data_str[] {
        #embed "inputs/day03.in"
    };
    constexpr static std::string_view input { data_str, data_str + sizeof (data_str) };
    constexpr static std::size_t WIDTH { input.find ('\n') };
    constexpr static std::size_t HEIGHT { input.size () / (WIDTH + 1) };

    constexpr auto tree = [] (std::size_t r, std::size_t c) {
        return input[r * (WIDTH + 1) + c] == '#';
    };

    std::size_t part1{0};
    std::size_t part2{0};

    for (std::size_t r{0}; r + 1 < HEIGHT; ++r) {
        for (std::size_t c{0}; c + 1 < WIDTH; ++c) {
            if (not tree (r, c)) continue;
            for (std::size_t b{0}; b <= c and r + b + 1 < HEIGHT; ++b) {
                std::size_t const limit{std::min (WIDTH - c - 1, HEIGHT - r - b - 1)};
                for (std::size_t a{1}; a <= limit; ++a) {
                    if (tree (r + b, c + a) and tree (r + a, c - b) and tree (r + a + b, c + a - b)) {
                        if (b == 0) ++part1;
                        ++part2;
                    }
                }
            }
        }
    }
    return std::pair{part1, part2};
}();

int main() {
  auto [part1, part2] = solve;
  std::println ("Part 1: {}", part1);
  std::println ("Part 2: {}", part2);
}
