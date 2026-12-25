#pragma once
#include <functional>
#include <string>
#include <vector>

struct Failure {
    std::string test, message;
    bool operator==(const Failure&) const = default;
};

class Checks {
public:
    void expect(bool ok, std::string message) {
        (void)ok, (void)message;  // TODO
    }
    void require(bool ok, std::string message) {
        (void)ok, (void)message;  // TODO
    }
};

class Runner {
public:
    void add(std::string name, std::function<void(Checks&)> body) {
        (void)name, (void)body;  // TODO
    }
    std::vector<Failure> run() {
        return {};  // TODO
    }
};
