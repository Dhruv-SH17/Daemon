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
    std::string test;
    std::vector<Failure> failures;
    struct Stop {};
    void expect(bool ok, std::string message) {
        if (!ok) failures.push_back({test, std::move(message)});
    }
    void require(bool ok, std::string message) {
        expect(ok, std::move(message));
        if (!ok) throw Stop{};
    }
};

class Runner {
public:
    void add(std::string name, std::function<void(Checks&)> body) { tests_.emplace_back(std::move(name), std::move(body)); }
    std::vector<Failure> run() {
        Checks c;
        try {
            for (auto& [name, body] : tests_) {
                c.test = name;
                body(c);
            }
        } catch (const Checks::Stop&) {
        } catch (const std::exception& e) {
            c.expect(false, std::string("threw: ") + e.what());
        } catch (...) {
            c.expect(false, "threw");
        }
        return c.failures;
    }

private:
    std::vector<std::pair<std::string, std::function<void(Checks&)>>> tests_;
};
