#include "solution.hpp"
#include "harness.hpp"

using Id = std::expected<long, Reject>;

struct Outcome {
    std::expected<std::string, Reject> result;
    std::string calls;  // one letter for each step that ran
};

// Runs submit with steps that give fixed results. `sends` are the results of each call to send.
static Outcome run(std::expected<Order, Reject> parsed, std::expected<void, Reject> checked, std::vector<Id> sends) {
    std::string calls;
    std::size_t sent = 0;
    auto result = submit(
        "raw text",
        [&](std::string_view text) { CHECK_EQ(text, "raw text"); calls += 'p'; return parsed; },
        [&](const Order& o) { CHECK_EQ(o.symbol, parsed->symbol); calls += 'c'; return checked; },
        [&](const Order& o) {
            CHECK_EQ(o.symbol, parsed->symbol);
            CHECK_EQ(o.quantity, parsed->quantity);
            calls += 's';
            CHECK_MSG(sent < sends.size(), "send was called too many times");
            return sends[sent++];
        });
    return {result, calls};
}
static const Order kOrder{"a symbol too long for the small buffer", 100};

static void check_ok(const Outcome& o, const std::string& text, const std::string& calls) {
    CHECK_MSG(o.result.has_value(), "expected success, got an error");
    CHECK_EQ(*o.result, text);
    CHECK_EQ(o.calls, calls);
}
static void check_reject(const Outcome& o, Reject why, const std::string& calls) {
    CHECK_MSG(!o.result.has_value(), "expected an error, got a value");
    CHECK_EQ(o.result.error(), why);
    CHECK_EQ(o.calls, calls);
}

SAMPLE("every step succeeds") { check_ok(run(kOrder, {}, {42}), "ACK 42", "pcs"); }
SAMPLE("the check fails") { check_reject(run(kOrder, std::unexpected(Reject::too_large), {42}), Reject::too_large, "pc"); }
TEST("the parse fails") { check_reject(run(std::unexpected(Reject::malformed), {}, {42}), Reject::malformed, "p"); }
TEST("busy, then accepted") { check_ok(run(kOrder, {}, {std::unexpected(Reject::venue_busy), 7}), "ACK 7", "pcss"); }
TEST("busy twice") {
    check_reject(run(kOrder, {}, {std::unexpected(Reject::venue_busy), std::unexpected(Reject::venue_busy), 7}), Reject::venue_busy, "pcss");
}
TEST("busy, then another error") {
    check_reject(run(kOrder, {}, {std::unexpected(Reject::venue_busy), std::unexpected(Reject::venue_closed), 7}), Reject::venue_closed, "pcss");
}
TEST("a closed venue isn't tried again") { check_reject(run(kOrder, {}, {std::unexpected(Reject::venue_closed), 7}), Reject::venue_closed, "pcs"); }
TEST("a check that returns busy doesn't cause a send") {
    check_reject(run(kOrder, std::unexpected(Reject::venue_busy), {7}), Reject::venue_busy, "pc");
}
