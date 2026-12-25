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

// Ignores later checks after a failed require, but the test's own code still runs.
class Checks {
public:
    std::string test;
    std::vector<Failure>* failures;
    bool stopped = false;
    void expect(bool ok, std::string message) {
        if (!ok && !stopped) failures->push_back({test, std::move(message)});
    }
    void require(bool ok, std::string message) {
        expect(ok, std::move(message));
        if (!ok) stopped = true;
    }
};

class Runner {
public:
    void add(std::string name, std::function<void(Checks&)> body) { tests_.emplace_back(std::move(name), std::move(body)); }
    std::vector<Failure> run() {
        std::vector<Failure> failures;
        for (auto& [name, body] : tests_) {
            Checks c{name, &failures};
            try {
                body(c);
            } catch (const std::exception& e) {
                c.expect(false, std::string("threw: ") + e.what());
            } catch (...) {
                c.expect(false, "threw");
            }
        }
        return failures;
    }

private:
    std::vector<std::pair<std::string, std::function<void(Checks&)>>> tests_;
};
