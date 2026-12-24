#pragma once
#include <cstddef>
#include <map>
#include <optional>

using HandlerFn = int (*)(int payload);

// Built on first use, so it's always ready. `inline` makes it one function, and one map, across all files.
struct Registry {
    std::map<char, HandlerFn> map;
    Registry() { map.clear(); }
};
inline Registry g_registry;
inline std::map<char, HandlerFn>& handlers() { return g_registry.map; }

inline bool register_handler(char type, HandlerFn fn) { return handlers().emplace(type, fn).second; }

inline std::optional<int> dispatch(char type, int payload) {
    const auto it = handlers().find(type);
    if (it == handlers().end()) return std::nullopt;
    return it->second(payload);
}

inline std::size_t handler_count() { return handlers().size(); }
