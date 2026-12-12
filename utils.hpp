#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <ranges>
#include <string_view>
#include <system_error>
#include <utility>

inline constexpr auto make_indexer = [] (auto&& r) {
    return [r] (auto i) {
        return r[i];
    };
};

template<std::size_t N>
struct ToArray : std::ranges::range_adaptor_closure<ToArray<N>> {
    template<std::ranges::input_range R>
    constexpr auto operator()(R&& range) const {
        std::array<std::ranges::range_value_t<R>, N> result{};
        std::ranges::copy_n(std::ranges::begin(range), N, result.begin());
        return result;
    }
};

template<std::size_t N>
constexpr ToArray<N> to_array{};

inline constexpr auto to_string_view = [](auto&& r) {
    return std::string_view{r};
};

constexpr auto split_nonempty(std::string_view input, auto delimiter) {
    return std::views::split(input, std::move(delimiter))
        | std::views::filter([](auto const& field) { return not field.empty(); })
        | std::views::transform(to_string_view);
}

enum class IntegerParsing { prefix, whole };

template<typename T, IntegerParsing Parsing>
constexpr T parse_integer(std::string_view token) {
    T value{};
    auto const end{token.data() + token.size()};
    auto const [ptr, error]{std::from_chars(token.data(), end, value)};
    if constexpr (Parsing == IntegerParsing::whole) {
        if (error != std::errc{} or ptr != end) throw "Invalid number";
    }
    return value;
}
