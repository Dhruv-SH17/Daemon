#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

struct Instrument {
    int id;
    std::string name;
};

class InstrumentCache {
public:
    using Loader = std::function<std::shared_ptr<const Instrument>(int id)>;

    explicit InstrumentCache(Loader loader) : loader_(std::move(loader)) {}

    std::shared_ptr<const Instrument> get(int id) {
        return loader_(id);  // TODO: share the object
    }

    std::size_t purge() {
        return 0;  // TODO
    }

private:
    Loader loader_;
};
