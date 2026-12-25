#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>

struct FeeModel {
    virtual ~FeeModel() = default;
    virtual std::int64_t fee(std::int64_t qty, std::int64_t price) const = 0;
};

class FeeRegistry {
public:
    using Maker = std::function<std::unique_ptr<FeeModel>(std::int64_t rate)>;

    bool add(std::string name, Maker maker) {
        return makers_.insert_or_assign(std::move(name), std::move(maker)).second;
    }
    std::unique_ptr<FeeModel> make(const std::string& name, std::int64_t rate) const {
        const auto it = makers_.find(name);
        return it == makers_.end() ? nullptr : it->second(rate);
    }

private:
    std::map<std::string, Maker> makers_;
};

class PerShare : public FeeModel {
public:
    explicit PerShare(std::int64_t rate) : rate_(rate) {}
    std::int64_t fee(std::int64_t qty, std::int64_t) const override { return qty * rate_; }

private:
    std::int64_t rate_;
};

class BasisPoints : public FeeModel {
public:
    explicit BasisPoints(std::int64_t rate) : rate_(rate) {}
    std::int64_t fee(std::int64_t qty, std::int64_t price) const override { return qty * price * rate_ / 10'000; }

private:
    std::int64_t rate_;
};

inline FeeRegistry standard_fees() {
    FeeRegistry fees;
    fees.add("per_share", [](std::int64_t rate) { return std::make_unique<PerShare>(rate); });
    fees.add("basis_points", [](std::int64_t rate) { return std::make_unique<BasisPoints>(rate); });
    return fees;
}
