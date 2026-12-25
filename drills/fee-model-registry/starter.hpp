#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

struct FeeModel {
    virtual ~FeeModel() = default;
    virtual std::int64_t fee(std::int64_t qty, std::int64_t price) const = 0;
};

class FeeRegistry {
public:
    using Maker = std::function<std::unique_ptr<FeeModel>(std::int64_t rate)>;

    bool add(std::string name, Maker maker) {
        (void)name, (void)maker;
        return false;  // TODO
    }
    std::unique_ptr<FeeModel> make(const std::string& name, std::int64_t rate) const {
        (void)name, (void)rate;
        return nullptr;  // TODO
    }
};

inline FeeRegistry standard_fees() {
    return {};  // TODO
}
