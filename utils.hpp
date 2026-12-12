#pragma once

#include <algorithm>
#include <array>
#include <ranges>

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
