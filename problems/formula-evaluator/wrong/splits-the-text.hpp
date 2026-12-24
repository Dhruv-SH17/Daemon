#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

using Variables = std::unordered_map<std::string, std::int64_t>;

class Formula {
public:
    explicit Formula(std::string_view text) : text_(text) {
        try {
            run(text_, nullptr);
        } catch (const std::domain_error&) {
        }
    }
    std::int64_t evaluate(const Variables& vars) const { return run(text_, &vars); }

private:
    static std::string trim(std::string s) {
        while (!s.empty() && s.front() == ' ') s.erase(0, 1);
        while (!s.empty() && s.back() == ' ') s.pop_back();
        return s;
    }
    static bool wordy(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
    // Splits at the last operator of the lowest precedence, copying each side.
    static std::int64_t run(std::string s, const Variables* vars) {
        s = trim(std::move(s));
        if (s.empty()) throw std::invalid_argument("expected a value");
        for (const std::string ops : {"+-", "*/"}) {
            int depth = 0;
            for (std::size_t i = s.size(); i-- > 0;) {
                if (s[i] == ')') ++depth;
                if (s[i] == '(') --depth;
                if (depth != 0 || ops.find(s[i]) == std::string::npos) continue;
                std::size_t p = i;
                while (p > 0 && s[p - 1] == ' ') --p;
                if (p == 0 || !(wordy(s[p - 1]) || s[p - 1] == ')')) continue;  // unary
                const auto a = run(s.substr(0, i), vars), b = run(s.substr(i + 1), vars);
                if (s[i] == '+') return a + b;
                if (s[i] == '-') return a - b;
                if (s[i] == '*') return a * b;
                if (b == 0) throw std::domain_error("division by zero");
                return a / b;
            }
        }
        if (s[0] == '-') return -run(s.substr(1), vars);
        if (s[0] == '(' && s.back() == ')') return run(s.substr(1, s.size() - 2), vars);
        if (std::isdigit(static_cast<unsigned char>(s[0]))) {
            if (s.find_first_not_of("0123456789") != std::string::npos) throw std::invalid_argument("bad number");
            return std::stoll(s);
        }
        std::size_t n = 0;
        while (n < s.size() && wordy(s[n])) ++n;
        const std::string word = s.substr(0, n);
        if (word == "min" || word == "max") {
            const std::string rest = trim(s.substr(n));
            if (rest.size() < 2 || rest[0] != '(' || rest.back() != ')') throw std::invalid_argument("expected (");
            int depth = 0;
            for (std::size_t i = 1; i + 1 < rest.size(); ++i) {
                if (rest[i] == '(') ++depth;
                if (rest[i] == ')') --depth;
                if (rest[i] != ',' || depth != 0) continue;
                const auto a = run(rest.substr(1, i - 1), vars), b = run(rest.substr(i + 1, rest.size() - i - 2), vars);
                return word == "min" ? std::min(a, b) : std::max(a, b);
            }
            throw std::invalid_argument("expected two arguments");
        }
        if (n == 0 || n != s.size()) throw std::invalid_argument("bad name");
        if (!vars) return 1;
        const auto it = vars->find(word);
        if (it == vars->end()) throw std::out_of_range("missing variable");
        return it->second;
    }

    std::string text_;
};
