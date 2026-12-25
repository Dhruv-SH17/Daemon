#pragma once
#include <exception>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct Failure {
    std::string test, message;
    bool operator==(const Failure&) const = default;
};

class Checks {
public:
    void expect(bool ok, std::string message) {
        if (!ok) failures_.push_back({test_, std::move(message)});
    }
    void require(bool ok, std::string message) {
        if (ok) return;
        expect(false, std::move(message));
        throw Stop{};
    }

private:
    friend class Runner;
    struct Stop {};  // not a std::exception, so a test that catches those doesn't swallow it

    Checks(const std::string& test, std::vector<Failure>& failures) : test_(test), failures_(failures) {}

    const std::string& test_;
    std::vector<Failure>& failures_;
};

class Runner {
public:
    void add(std::string name, std::function<void(Checks&)> body) {
        tests_.emplace_back(std::move(name), std::move(body));
    }

    std::vector<Failure> run() {
        std::vector<Failure> failures;
        for (const auto& [name, body] : tests_) {
            Checks checks(name, failures);
            try {
                body(checks);
            } catch (const Checks::Stop&) {
                // Already recorded.
            } catch (const std::exception& e) {
                checks.expect(false, std::string("threw: ") + e.what());
            } catch (...) {
                checks.expect(false, "threw");
            }
        }
        return failures;
    }

private:
    std::vector<std::pair<std::string, std::function<void(Checks&)>>> tests_;
};
