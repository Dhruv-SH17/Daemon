#pragma once
#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

using Variables = std::unordered_map<std::string, std::int64_t>;

class Formula {
public:
    explicit Formula(std::string_view text) : text_(text) {
        expression();
        if (peek() != '\0') fail("unexpected text after the formula");
        text_ = {};  // the caller's text needn't outlive this constructor
    }

    std::int64_t evaluate(const Variables& vars) const {
        std::vector<std::int64_t> stack;
        for (const Step& s : steps_) {
            if (s.op == Op::Number) {
                stack.push_back(s.number);
            } else if (s.op == Op::Variable) {
                const auto it = vars.find(names_[static_cast<std::size_t>(s.number)]);
                if (it == vars.end()) throw std::out_of_range("missing variable: " + names_[static_cast<std::size_t>(s.number)]);
                stack.push_back(it->second);
            } else if (s.op == Op::Negate) {
                stack.back() = -stack.back();
            } else {
                const std::int64_t right = stack.back();
                stack.pop_back();
                stack.back() = apply(s.op, stack.back(), right);
            }
        }
        return stack.back();
    }

private:
    enum class Op { Number, Variable, Negate, Add, Subtract, Multiply, Divide, Min, Max };
    struct Step { Op op; std::int64_t number = 0; };  // number: a value, or an index into names_

    static std::int64_t apply(Op op, std::int64_t a, std::int64_t b) {
        switch (op) {
            case Op::Add: return a + b;
            case Op::Subtract: return a - b;
            case Op::Multiply: return a * b;
            case Op::Min: return std::min(a, b);
            case Op::Max: return std::max(a, b);
            default:
                if (b == 0) throw std::domain_error("division by zero");
                return a / b;
        }
    }

    // expression := term (('+' | '-') term)*
    void expression() {
        factor();
        for (char c = peek(); c == '+' || c == '-' || c == '*' || c == '/'; c = peek()) {
            ++pos_;
            factor();
            steps_.push_back({c == '+' ? Op::Add : c == '-' ? Op::Subtract : c == '*' ? Op::Multiply : Op::Divide});  // both sides are already emitted
        }
    }

    // term := factor (('*' | '/') factor)*
    void term() {
        factor();
        for (char c = peek(); c == '*' || c == '/'; c = peek()) {
            ++pos_;
            factor();
            steps_.push_back({c == '*' ? Op::Multiply : Op::Divide});
        }
    }

    // factor := '-' factor | '(' expression ')' | number | name | ('min' | 'max') '(' expression ',' expression ')'
    void factor() {
        const char c = peek();
        if (c == '-') {
            ++pos_;
            factor();
            steps_.push_back({Op::Negate});
        } else if (c == '(') {
            ++pos_;
            expression();
            expect(')');
        } else if (digit(c)) {
            std::int64_t value = 0;
            const char* const end = text_.data() + text_.size();
            const auto [after, error] = std::from_chars(text_.data() + pos_, end, value);
            if (error != std::errc{} || (after != end && letter(*after))) fail("bad number");
            pos_ = static_cast<std::size_t>(after - text_.data());
            steps_.push_back({Op::Number, value});
        } else if (letter(c)) {
            const std::size_t first = pos_;
            while (pos_ < text_.size() && (letter(text_[pos_]) || digit(text_[pos_]))) ++pos_;
            name(std::string(text_.substr(first, pos_ - first)));
        } else {
            fail("expected a value");
        }
    }

    void name(std::string s) {
        if (s == "min" || s == "max") {
            expect('(');
            expression();
            expect(',');
            expression();
            expect(')');
            steps_.push_back({s == "min" ? Op::Min : Op::Max});
            return;
        }
        const auto [it, added] = ids_.try_emplace(s, static_cast<std::int64_t>(names_.size()));
        if (added) names_.push_back(std::move(s));
        steps_.push_back({Op::Variable, it->second});
    }

    // The next character that isn't a space, or '\0' at the end.
    char peek() {
        while (pos_ < text_.size() && text_[pos_] == ' ') ++pos_;
        if (pos_ == text_.size()) return '\0';
        if (text_[pos_] == '\0') fail("bad character");
        return text_[pos_];
    }
    void expect(char c) {
        if (peek() != c) fail(std::string("expected ") + c);
        ++pos_;
    }
    [[noreturn]] void fail(const std::string& what) const { throw std::invalid_argument(what + " at position " + std::to_string(pos_)); }
    static bool digit(char c) { return c >= '0' && c <= '9'; }
    static bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

    std::string_view text_;  // only used while parsing
    std::size_t pos_ = 0;
    std::vector<Step> steps_;  // the formula in postfix order
    std::vector<std::string> names_;
    std::unordered_map<std::string, std::int64_t> ids_;
};
