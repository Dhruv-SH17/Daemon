// Minimal test harness. tests.cpp includes "solution.hpp" first, then this file.
// The judge starts one process per test, so a crash or hang only affects that test.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <unistd.h>
#include <vector>

namespace jh {

struct Test { const char* kind; const char* name; void (*fn)(); };
inline std::vector<Test>& registry() { static std::vector<Test> r; return r; }
struct Registrar {
    Registrar(const char* kind, const char* name, void (*fn)()) { registry().push_back({kind, name, fn}); }
};

inline void emit(const std::string& line) {
    std::string s = line;
    for (char& c : s) if (c == '\n') c = ' ';
    s += '\n';
    [[maybe_unused]] auto n = ::write(2, s.data(), s.size());
}

// Ends the process at once, so checks are safe to use from any thread.
[[noreturn]] inline void fail(int line, const std::string& msg) {
    std::cout.flush();
    std::fflush(stdout);
    emit("@@FAIL " + std::to_string(line) + " " + msg);
    ::_exit(42);
}

// Reports a number (latency, throughput, ...) that the site shows beside the test.
inline void metric(std::string_view name, double value, std::string_view unit) {
    std::ostringstream os;
    os << "@@METRIC " << value << '\t' << unit << '\t' << name;
    emit(os.str());
}

template <class T> std::string show(const T& v) {
    if constexpr (std::is_same_v<T, bool>) return v ? "true" : "false";
    else if constexpr (std::is_same_v<T, std::nullptr_t>) return "nullptr";
    else if constexpr (std::is_enum_v<T>) return std::to_string(static_cast<long long>(v));
    else if constexpr (std::is_same_v<T, signed char> || std::is_same_v<T, unsigned char>) return std::to_string(+v);
    else if constexpr (requires(std::ostream& o) { o << v; }) {
        std::ostringstream os; os.precision(15); os << v; return os.str();
    } else if constexpr (requires { v.begin(); v.end(); }) {
        std::string s = "{"; bool first = true; int n = 0;
        for (const auto& e : v) {
            if (!first) s += ", ";
            first = false;
            if (++n > 20) { s += "..."; break; }
            s += show(e);
        }
        return s + "}";
    } else return "<unprintable>";
}

template <class T> inline constexpr bool is_plain_int =
    std::is_integral_v<T> && !std::is_same_v<T, bool>;

template <class A, class B> bool equal(const A& a, const B& b) {
    if constexpr (is_plain_int<A> && is_plain_int<B>) {
        using C = std::common_type_t<A, B>;
        return static_cast<C>(a) == static_cast<C>(b) && ((a < A{}) == (b < B{}));  // -1 never equals 0xffffffff
    } else return a == b;
}

template <class T> inline void do_not_optimize(T const& v) { asm volatile("" : : "r,m"(v) : "memory"); }
inline void clobber() { asm volatile("" : : : "memory"); }

// Fastest wall time in nanoseconds over `reps` calls of f. The minimum is the least noisy figure.
template <class F> double best_ns(int reps, F&& f) {
    double best = 1e300;
    for (int i = 0; i < reps; ++i) {
        auto a = std::chrono::steady_clock::now();
        f();
        auto b = std::chrono::steady_clock::now();
        best = std::min(best, std::chrono::duration<double, std::nano>(b - a).count());
    }
    return best;
}

#ifdef JH_COUNT_ALLOCS
inline std::atomic<std::size_t> g_allocs{0}, g_frees{0};
inline std::size_t alloc_count() { return g_allocs.load(); }
inline std::size_t free_count() { return g_frees.load(); }
#endif

} // namespace jh

#ifdef JH_COUNT_ALLOCS
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
// Every form is replaced, because the sanitizer runtimes supply their own version of any that isn't.
void* operator new(std::size_t n) {
    jh::g_allocs.fetch_add(1);
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc{};
}
void* operator new(std::size_t n, std::align_val_t a) {
    jh::g_allocs.fetch_add(1);
    std::size_t al = static_cast<std::size_t>(a);
    if (void* p = std::aligned_alloc(al, (n + al - 1) / al * al)) return p;
    throw std::bad_alloc{};
}
void operator delete(void* p) noexcept { if (p) jh::g_frees.fetch_add(1); std::free(p); }
void operator delete(void* p, std::size_t) noexcept { ::operator delete(p); }
void operator delete(void* p, std::align_val_t) noexcept { ::operator delete(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { ::operator delete(p); }

void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
    try { return ::operator new(n); } catch (...) { return nullptr; }
}
void* operator new(std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept {
    try { return ::operator new(n, a); } catch (...) { return nullptr; }
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void* operator new[](std::size_t n, std::align_val_t a) { return ::operator new(n, a); }
void* operator new[](std::size_t n, const std::nothrow_t& t) noexcept { return ::operator new(n, t); }
void* operator new[](std::size_t n, std::align_val_t a, const std::nothrow_t& t) noexcept { return ::operator new(n, a, t); }
void operator delete(void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { ::operator delete(p); }
void operator delete[](void* p) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::align_val_t) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { ::operator delete(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { ::operator delete(p); }
#endif

#define JH_CAT2(a, b) a##b
#define JH_CAT(a, b) JH_CAT2(a, b)
#define JH_TEST(kind, name, id) JH_TEST2(kind, name, id)
#define JH_TEST2(kind, name, id)                                                 \
    static void JH_CAT(jh_fn_, id)();                                            \
    static ::jh::Registrar JH_CAT(jh_reg_, id){kind, name, &JH_CAT(jh_fn_, id)}; \
    static void JH_CAT(jh_fn_, id)()

#define SAMPLE(name)      JH_TEST("sample", name, __COUNTER__)  // ASan+UBSan; runs on Run and Submit
#define TEST(name)        JH_TEST("test", name, __COUNTER__)    // ASan+UBSan; Submit only
#define THREAD_TEST(name) JH_TEST("thread", name, __COUNTER__)  // TSan; Submit only
#define PERF_TEST(name)   JH_TEST("perf", name, __COUNTER__)    // -O2, no sanitizers; Submit only

#define CHECK(...) \
    do { if (!(__VA_ARGS__)) ::jh::fail(__LINE__, "expected true: " #__VA_ARGS__); } while (0)
#define CHECK_MSG(cond, msg) \
    do { if (!(cond)) ::jh::fail(__LINE__, std::string(msg)); } while (0)
#define CHECK_EQ(actual, expected)                                                            \
    do {                                                                                      \
        const auto& jh_a = (actual); const auto& jh_e = (expected);                           \
        if (!::jh::equal(jh_a, jh_e))                                                         \
            ::jh::fail(__LINE__, std::string(#actual) + " | expected " + ::jh::show(jh_e) +   \
                                     ", got " + ::jh::show(jh_a));                            \
    } while (0)
#define CHECK_NEAR(actual, expected, tol)                                                     \
    do {                                                                                      \
        const double jh_a = (actual), jh_e = (expected), jh_t = (tol);                        \
        if (!(jh_a - jh_e <= jh_t && jh_e - jh_a <= jh_t))                                    \
            ::jh::fail(__LINE__, std::string(#actual) + " | expected " + ::jh::show(jh_e) +   \
                                     " +/- " + ::jh::show(jh_t) + ", got " + ::jh::show(jh_a)); \
    } while (0)
#define CHECK_THROWS_AS(expr, Ex)                                                             \
    do {                                                                                      \
        bool jh_ok = false;                                                                   \
        try { (void)(expr); } catch (const Ex&) { jh_ok = true; } catch (...) {}              \
        if (!jh_ok) ::jh::fail(__LINE__, "expected " #expr " to throw " #Ex);                 \
    } while (0)

int main(int argc, char** argv) {
    auto& r = jh::registry();
    if (argc == 2 && std::string_view(argv[1]) == "--list") {
        for (std::size_t i = 0; i < r.size(); ++i) std::printf("%zu\t%s\t%s\n", i, r[i].kind, r[i].name);
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--run") {
        try {
            r.at(std::strtoul(argv[2], nullptr, 10)).fn();
        } catch (const std::exception& e) {
            jh::fail(0, std::string("uncaught exception: ") + e.what());
        } catch (...) {
            jh::fail(0, "uncaught exception of unknown type");
        }
        jh::emit("@@PASS");
        return 0;
    }
    return 2;
}
