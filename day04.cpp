#include <algorithm>
#include <array>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

constexpr std::size_t cost_to_print(std::string_view barcode) {
    // trim unnecessary information
    while (not barcode.empty() and barcode.front() == '?') {
        barcode.remove_prefix(1);
    }
    while (not barcode.empty() and barcode.back() == '?') {
        barcode.remove_suffix(1);
    }

    // early exit
    std::size_t const n{barcode.size()};
    if (n <= 1) return 1;

    // runtime "sieve-like" validation
    for (std::size_t p{1}; p < n; ++p) {
        bool valid{true};
        for (std::size_t r{0}; r < std::min(p, n - p); ++r) {
            char color{'?'};
            for (std::size_t i{r}; i < n; i += p) {
                char const curr{barcode[i]};
                // skip over indeterminate color
                if (curr == '?') continue;
                if (color != '?') valid = (color == curr);
                if (not valid) break;
                // realized color -- assign
                color = curr;
            }
            // important: bail out early
            if (not valid) break;
        }
        if (valid) return p;
    }
    return n;
}

constexpr static auto solve = [] {
    constexpr static char data_str[] {
        #embed "inputs/day04.in"
    };

    constexpr static std::string_view input{data_str, sizeof(data_str)};
    constexpr static std::size_t N{std::ranges::count(input, '\n')};
    constexpr static std::array<std::string_view, N>  barcodes = [] {
        std::array<std::string_view, N> mapped;
        std::string_view all{input};
        for (std::size_t i{0}; i < N; ++i) {
            std::size_t const end{all.find('\n')};
            mapped[i] = all.subview(0, end);
            all = all.subview(end + 1);
        }
        return mapped;
    }();

    std::size_t const part1{std::ranges::fold_left(barcodes | std::views::transform(cost_to_print), 0zu, std::plus{})};

    std::string barcode{input};
    std::erase(barcode, '\n');
    std::size_t const part2{cost_to_print(barcode)};

    return std::pair{part1, part2};
}();

int main() {
    auto [part1, part2] = solve;
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
