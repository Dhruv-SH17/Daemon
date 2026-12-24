#pragma once
#include <cstddef>
#include <map>
#include <optional>

using HandlerFn = int (*)(int payload);

// Built on first use, so it's always ready. `inline` makes it one function, and one map, across all files.
inline std::map<char, HandlerFn>& handlers() {
    static std::map<char, HandlerFn> map;
    return map;
}

inline bool register_handler(char type, HandlerFn fn) { return handlers().insert_or_assign(type, fn).second; }

inline std::optional<int> dispatch(char type, int payload) {
    const auto it = handlers().find(type);
    if (it == handlers().end()) return std::nullopt;
    return it->second(payload);
}

inline std::size_t handler_count() { return handlers().size(); }
