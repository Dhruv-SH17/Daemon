// Shared by every stage. This file is given to you, and can't be changed.
#pragma once
#include <cstddef>
#include <cstdint>
#include <variant>

using Price = std::int64_t;  // in ticks, and may be negative
using Qty = std::int32_t;
using Instrument = std::uint16_t;  // 0, 1, 2, ...

enum class Side : std::uint8_t { buy, sell };

// ---------- Market data: what the exchange tells everyone ----------

struct AddOrder { Instrument instrument; std::uint64_t time, id; Side side; Qty qty; Price price; };
struct Execute { Instrument instrument; std::uint64_t time, id; Qty qty; };  // part or all of an order traded
struct Reduce { Instrument instrument; std::uint64_t time, id; Qty qty; };   // part or all of an order was cancelled
struct Delete { Instrument instrument; std::uint64_t time, id; };
struct RefreshBegin { Instrument instrument; std::uint64_t time; };  // forget this book: its orders are sent again next
struct RefreshEnd { Instrument instrument; std::uint64_t time; };    // the book is complete again

inline constexpr std::size_t kMaxPacket = 1400;  // bytes

// The best prices for one instrument. A side with a quantity of 0 is empty, and its price is 0.
struct Bbo {
    Price bid = 0, ask = 0;
    std::int64_t bid_qty = 0, ask_qty = 0;
    bool operator==(const Bbo&) const = default;
};

// ---------- What the strategy wants ----------

struct Quote {
    Price price = 0;
    Qty qty = 0;  // 0 means no quote
    bool operator==(const Quote&) const = default;
};
struct Quotes {
    Quote bid, ask;
    bool operator==(const Quotes&) const = default;
};

// ---------- Your own orders ----------

struct NewOrder { std::uint64_t id; Instrument instrument; Side side; Price price; Qty qty; };
struct CancelOrder { std::uint64_t id; };

struct Rejected { std::uint64_t id; };                         // the order never reached the book
struct Filled { std::uint64_t id; Price price; Qty qty; };     // there can be several for one order
struct Cancelled { std::uint64_t id; };                        // the order has gone, with any quantity it had left
using OrderEvent = std::variant<Rejected, Filled, Cancelled>;

struct Fill { Instrument instrument; Side side; Price price; Qty qty; };  // a fill, matched to what you ordered
