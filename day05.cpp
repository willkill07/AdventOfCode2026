#include <algorithm>
#include <array>
#include <charconv>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using ButtonFn = void(*)(std::string&);

constexpr std::size_t to_number(std::string_view s, int base = 10) {
    std::size_t amount{};
    const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), amount, base);
    if (ec != std::errc{} or ptr != s.data() + s.size()) throw "Invalid number";
    return amount;
}

constexpr std::string to_string(std::size_t n, int base = 10) {
    char buf[64]{};
    const auto [end, ec] = std::to_chars(buf, buf + sizeof(buf), n, base);
    if (ec != std::errc{}) throw "Conversion failed";
    return std::string{buf, end};
}

template <auto& Data, std::size_t Start, std::size_t Length>
consteval ButtonFn make_button() {
    constexpr std::string_view btn_str{Data + Start, Length};
    if constexpr (btn_str[1] == '*') {
        constexpr auto n = to_number(btn_str.substr(2, btn_str.size() - 3));
        return [](std::string& s) {
            s = to_string(to_number(s) * n);
        };
    } else if constexpr (btn_str[1] == '/') {
        constexpr auto n = to_number(btn_str.substr(2, btn_str.size() - 3));
        return [](std::string& s) {
            s = to_string(to_number(s) / n);
        };
    } else if constexpr (btn_str == "[oct]") {
        return [](std::string& s) {
            s = to_string(to_number(s), 8);
        };
    } else if constexpr (btn_str == "[bksp]") {
        return [](std::string& s) {
            if (s.size() == 1) {
                s[0] = '0';
            } else {
                s.pop_back();
            }
        };
    } else if constexpr (btn_str.contains('>')) {
        constexpr auto arrow{btn_str.find("->")};
        constexpr auto from{to_number(btn_str.substr(1, arrow - 1))};
        constexpr auto to{to_number(btn_str.substr(arrow + 2, btn_str.size() - arrow - 3))};
        return [](std::string& s) {
            char const a{'0' + from};
            char const b{'0' + to};
            std::ranges::replace(s, a, b);
        };
    } else {
        constexpr auto n = to_number(btn_str.substr(1, btn_str.size() - 2));
        return [](std::string& s) {
            if (s == "0") s.clear();
            s += to_string(n);
        };
    }
}

template <auto& Data>
consteval auto make_buttons() {
    constexpr auto spans = [] {
        constexpr std::string_view input{Data, sizeof(Data)};
        constexpr auto count = std::ranges::count(input, '[');
        std::array<std::pair<std::size_t, std::size_t>, count> result{};
        std::size_t pos{0};
        for (auto& [start, length] : result) {
            start = input.find('[', pos);
            std::size_t const end{input.find(']', start)};
            length = end - start + 1;
            pos = end + 1;
        }
        return result;
    }();

    return [&]<std::size_t... I>(std::index_sequence<I...>) {
        return std::array<ButtonFn, sizeof...(I)>{make_button<Data, spans[I].first, spans[I].second>()...};
    }(std::make_index_sequence<spans.size()>{});
}

template <std::size_t N>
constexpr std::size_t solve_part1(const std::array<ButtonFn, N>& buttons) {
    std::vector<std::size_t> reached;
    auto visit = [&](auto&& self, const std::string& s, int depth) {
        reached.push_back(to_number(s));
        if (depth == 3) return;
        for (auto button : buttons) {
            std::string next{s};
            button(next);
            self(self, next, depth + 1);
        }
    };
    visit(visit, "0", 0);
    std::ranges::sort(reached);
    auto const duplicates{std::ranges::unique(reached)};
    reached.erase(duplicates.begin(), duplicates.end());
    return std::ranges::fold_left(reached, 0zu, std::plus{});
}

template <std::size_t N>
constexpr std::size_t solve_part2(const std::array<ButtonFn, N>& buttons) {
    enum class State : unsigned char {
        Unreachable,
        Discovered,
        Processed
    };
    std::array<State, 10'000> seen{};
    seen.fill(State::Unreachable);
    std::size_t sum{};
    seen[0] = State::Discovered;
    bool changed{false};
    do {
        changed = false;
        for (std::size_t n = 0; n < seen.size(); ++n) {
            if (seen[n] != State::Discovered) continue;
            seen[n] = State::Processed;
            auto const s{to_string(n)};
            for (auto button : buttons) {
                auto next{s};
                button(next);
                if (next.size() > 4) continue;
                if (std::size_t const value{to_number(next)}; seen[value] == State::Unreachable) {
                    seen[value] = State::Discovered;
                    sum += value;
                    changed = true;
                }
            }
        }
    } while (changed);
    return sum;
}

constexpr static auto solve = [] {
    constexpr static char data_str[]{
        #embed "inputs/day05.in"
    };
    constexpr auto buttons = make_buttons<data_str>();
    return std::pair{solve_part1(buttons), solve_part2(buttons)};
}();

const auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
