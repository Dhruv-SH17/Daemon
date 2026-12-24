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
        std::lock_guard lock(mutex_);
        if (auto it = entries_.find(id); it != entries_.end()) return it->second.lock();
        std::weak_ptr<const Instrument>& entry = entries_[id];
        auto loaded = loader_(id);
        entry = loaded;
        return loaded;
    }

    std::size_t purge() {
        std::lock_guard lock(mutex_);
        return std::erase_if(entries_, [](const auto& kv) { return kv.second.expired(); });
    }

private:
    Loader loader_;
    std::mutex mutex_;
    std::unordered_map<int, std::weak_ptr<const Instrument>> entries_;
};
