#include <algorithm>
#include <array>
#include <charconv>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

enum class ButtonKind : unsigned char {
    Append,
    Multiply,
    Divide,
    Octal,
    Replace,
};

struct Button {

    static constexpr Button from_append(std::size_t n) {
        return Button{ButtonKind::Append, n};
    }

    static constexpr Button from_multiply(std::size_t n) {
        return Button{ButtonKind::Multiply, n};
    }

    static constexpr Button from_divide(std::size_t n = 10) {
        return Button{ButtonKind::Divide, n};
    }

    static constexpr Button from_octal() {
        return Button{ButtonKind::Octal};
    }

    static constexpr Button from_replace(std::size_t a, std::size_t b) {
        return Button{ButtonKind::Replace, a, b};
    }

    constexpr std::size_t operator()(std::size_t n) const {
        switch (kind) {
            case ButtonKind::Append: return n * 10 + a;
            case ButtonKind::Multiply: return n * a;
            case ButtonKind::Divide: return n / a;
            case ButtonKind::Octal: {
                std::size_t result{0};
                std::size_t place{1};
                do {
                    auto const digit{n % 8};
                    n /= 8;
                    result += digit * place;
                    place *= 10;
                } while (n != 0);
                return result;
            }
            case ButtonKind::Replace: {
                std::size_t result{0};
                std::size_t place{1};
                do {
                    auto const digit{n % 10};
                    n /= 10;
                    result += (digit == a ? b : digit) * place;
                    place *= 10;
                } while (n != 0);
                return result;
            }
        }
    }

private:
    constexpr Button(ButtonKind kind) : kind{kind} {}
    constexpr Button(ButtonKind kind, std::size_t a) : kind{kind}, a{a} {}
    constexpr Button(ButtonKind kind, std::size_t a, std::size_t b) : kind{kind}, a{a}, b{b} {}

    ButtonKind kind;
    std::size_t a{0};
    std::size_t b{0};
};

constexpr auto make_buttons(std::string_view input) {
    constexpr auto num = [] (std::string_view s) {
        std::size_t n{};
        auto const [end, ec] = std::from_chars(s.data(), s.data() + s.size(), n);
        if (ec != std::errc{} or end != s.data() + s.size()) throw "Invalid number";
        return n;
    };
    std::vector<Button> buttons;
    for (std::size_t pos{input.find('[')}; pos != input.npos; pos = input.find('[')) {
        input.remove_prefix(pos + 1);
        std::size_t const end{input.find(']')};
        std::string_view const text{input.substr(0, end)};
        input.remove_prefix(end + 1);
        if (text == "oct") {
            buttons.push_back(Button::from_octal());
        } else if (text == "bksp") {
            buttons.push_back(Button::from_divide());
        } else if (text.front() == '*') {
            buttons.push_back(Button::from_multiply(num(text.substr(1))));
        } else if (text.front() == '/') {
            buttons.push_back(Button::from_divide(num(text.substr(1))));
        } else if (auto const arrow{text.find("->")}; arrow != text.npos) {
            buttons.push_back(Button::from_replace(num(text.substr(0, arrow)), num(text.substr(arrow + 2))));
        } else {
            buttons.push_back(Button::from_append(num(text)));
        }
    }
    return buttons;
}

constexpr std::size_t solve_part1(std::ranges::random_access_range auto&& buttons) {
    std::vector<std::size_t> reached;
    auto visit = [&](this auto&& self, std::size_t n = 0, int depth = 0) {
        reached.push_back(n);
        if (depth == 3) return;
        for (Button const& button : buttons) {
            self(button(n), depth + 1);
        }
    };
    visit();
    std::ranges::sort(reached);
    auto const duplicates{std::ranges::unique(reached)};
    reached.erase(duplicates.begin(), duplicates.end());
    return std::ranges::fold_left(reached, std::size_t{}, std::plus{});
}

constexpr std::size_t solve_part2(std::ranges::random_access_range auto&& buttons) {
    std::array<bool, 10'000> seen{};
    std::vector<std::size_t> pending;
    pending.push_back(0);
    seen[0] = true;
    std::size_t sum{0};
    for (std::size_t head{0}; head < pending.size(); ++head) {
        for (Button const& button : buttons) {
            auto const next{button(pending[head])};
            if (next >= seen.size() or seen[next]) continue;
            seen[next] = true;
            pending.push_back(next);
            sum += next;
        }
    }
    return sum;
}

constexpr static auto solve = [] {
    constexpr static char data_str[]{
        #embed "inputs/day05.in"
    };
    std::vector const buttons{make_buttons({data_str, sizeof(data_str)})};
    return std::pair{solve_part1(buttons), solve_part2(buttons)};
}();

const auto& [part1, part2] = solve;

int main() {
    std::println("Part 1: {}", part1);
    std::println("Part 2: {}", part2);
}
