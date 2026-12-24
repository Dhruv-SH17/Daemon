#pragma once
#include <cstddef>
#include <map>
#include <optional>

using HandlerFn = int (*)(int payload);

// TODO: this may not be constructed yet when another file's globals use it.
inline std::map<char, HandlerFn> g_handlers;

inline bool register_handler(char type, HandlerFn fn) { return g_handlers.emplace(type, fn).second; }

inline std::optional<int> dispatch(char type, int payload) {
    const auto it = g_handlers.find(type);
    if (it == g_handlers.end()) return std::nullopt;
    return it->second(payload);
}

inline std::size_t handler_count() { return g_handlers.size(); }
