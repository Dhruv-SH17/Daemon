// Keeps positions from the execution reports of the day.
// One line comes in for each fill. Positions, profit and exposure go out to the risk screen.
#pragma once
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

enum class Side : std::uint8_t { buy, sell };

struct Fill {
    std::string exec_id;  // unique for the day
    std::string account;
    std::string symbol;
    Side side = Side::buy;
    std::int64_t qty = 0;
    std::int64_t price = 0;  // in cents
    std::uint64_t time = 0;  // nanoseconds since midnight
};

struct Position {
    std::int64_t qty = 0;       // negative when short
    std::int64_t cost = 0;      // what the open quantity was bought for, or sold for when short
    std::int64_t realised = 0;  // profit from what's been closed
    std::int64_t last_price = 0;
    std::uint64_t updated = 0;

    bool operator==(const Position&) const = default;
};

enum class Result : std::uint8_t { applied, duplicate, malformed };

struct Counters {
    std::uint64_t applied = 0;
    std::uint64_t duplicates = 0;
    std::uint64_t malformed = 0;
    std::uint64_t alerts = 0;
};

// ---------- Parsing ----------

namespace detail {

// Cuts the text up to the next '|' off the front of `rest`.
inline std::string_view next_field(std::string_view& rest) {
    const std::size_t bar = rest.find('|');
    const std::string_view field = rest.substr(0, bar);
    rest = bar == std::string_view::npos ? std::string_view{} : rest.substr(bar + 1);
    return field;
}

template <class Int>
bool parse_int(std::string_view text, Int& out) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), out);
    return error == std::errc{} && end == text.data() + text.size() && !text.empty();
}

}  // namespace detail

// A line looks like "E1001|ACC1|MSFT|B|100|41250|34200000000000".
inline std::optional<Fill> parse_fill(std::string_view line) {
    if (std::count(line.begin(), line.end(), '|') != 6) return std::nullopt;
    Fill f;
    f.exec_id = detail::next_field(line);
    f.account = detail::next_field(line);
    f.symbol = detail::next_field(line);
    const std::string_view side = detail::next_field(line);
    if (f.exec_id.empty() || f.account.empty() || f.symbol.empty()) return std::nullopt;
    if (side != "B" && side != "S") return std::nullopt;
    f.side = side == "B" ? Side::buy : Side::sell;
    if (!detail::parse_int(detail::next_field(line), f.qty) || f.qty <= 0) return std::nullopt;
    if (!detail::parse_int(detail::next_field(line), f.price) || f.price <= 0) return std::nullopt;
    if (!detail::parse_int(detail::next_field(line), f.time)) return std::nullopt;
    return f;
}

// ---------- Arithmetic on one position ----------

inline std::int64_t magnitude(std::int64_t v) { return v < 0 ? -v : v; }

// What the position is worth at the last price, ignoring its sign.
inline std::int64_t exposure(const Position& p) { return magnitude(p.qty) * p.last_price; }

// Profit if the position were closed at the last price.
inline std::int64_t unrealised(const Position& p) {
    const std::int64_t value = magnitude(p.qty) * p.last_price;
    return p.qty >= 0 ? value - p.cost : p.cost - value;
}

// Uses the average cost method. A fill can close a position and open one the other way.
inline void apply(Position& p, Side side, std::int64_t qty, std::int64_t price, std::uint64_t time) {
    const std::int64_t change = side == Side::buy ? qty : -qty;
    const bool closing = (p.qty > 0 && change < 0) || (p.qty < 0 && change > 0);
    if (closing) {
        const std::int64_t held = magnitude(p.qty);
        const std::int64_t closed = std::min(held, qty);
        const std::int64_t cost = p.cost * closed / held;
        p.realised += p.qty > 0 ? closed * price - cost : cost - closed * price;
        p.cost -= cost;
        const std::int64_t left = qty - closed;
        p.qty += change;
        if (left > 0) p.cost = left * price;
    } else {
        p.qty += change;
        p.cost += qty * price;
    }
    p.last_price = price;
    p.updated = time;
}

// ---------- Position keeper ----------

class PositionKeeper {
public:
    using Key = std::pair<std::string, std::string>;  // account, symbol
    using PositionMap = std::map<Key, Position>;
    using FillListener = std::function<void(const Fill&, const Position&)>;
    using AlertListener = std::function<void(std::int64_t gross)>;

    static constexpr std::size_t kRecent = 256;

    explicit PositionKeeper(std::int64_t exposure_limit) : exposure_limit_(exposure_limit) {}

    void on_fill(FillListener listener) { fill_listeners_.push_back(std::move(listener)); }
    void on_alert(AlertListener listener) { alert_listeners_.push_back(std::move(listener)); }

    // Handles one line from the execution feed.
    Result process(std::string_view line) {
        const std::optional<Fill> fill = parse_fill(line);
        if (!fill) {
            ++counters_.malformed;
            return Result::malformed;
        }
        return process(*fill);
    }

    // Adds a position held from the night before. Call it before the first fill of the day.
    // Returns false, and changes nothing, if there's already a position there or the numbers make no sense.
    bool load_position(const std::string& account, const std::string& symbol, std::int64_t qty, std::int64_t price) {
        if (account.empty() || symbol.empty() || qty == 0 || price <= 0) return false;
        const auto [it, added] = positions_.try_emplace(Key(account, symbol));
        if (!added) return false;
        Position& p = it->second;
        p.qty = qty;
        p.last_price = price;
        p.cost = exposure(p);
        gross_ += exposure(p);
        check_exposure();
        return true;
    }

    Result process(const Fill& fill) {
        if (already_seen(fill.exec_id)) {
            ++counters_.duplicates;
            return Result::duplicate;
        }
        seen_.push_back(fill.exec_id);

        Position& position = positions_[Key(fill.account, fill.symbol)];
        gross_ -= exposure(position);
        apply(position, fill.side, fill.qty, fill.price, fill.time);
        gross_ += exposure(position);
        ++counters_.applied;

        remember(fill);
        write_audit(fill, position);
        check_exposure();
        for (const FillListener& listener : fill_listeners_) listener(fill, position);
        return Result::applied;
    }

    // ---------- Queries ----------

    const PositionMap& positions() const { return positions_; }

    // A position that was never opened is all zeros.
    Position position(const std::string& account, const std::string& symbol) const {
        const auto it = positions_.find(Key(account, symbol));
        return it == positions_.end() ? Position{} : it->second;
    }

    // The total value of every position, long or short.
    std::int64_t gross_exposure() const { return gross_; }

    // Realised and unrealised profit of one account.
    std::int64_t account_profit(const std::string& account) const {
        std::int64_t total = 0;
        for (auto it = positions_.lower_bound(Key(account, "")); it != positions_.end() && it->first.first == account; ++it) {
            total += it->second.realised + unrealised(it->second);
        }
        return total;
    }

    // Accounts with at least one fill, in order.
    std::vector<std::string> accounts() const {
        std::vector<std::string> names;
        for (const auto& [key, position] : positions_) {
            if (names.empty() || names.back() != key.first) names.push_back(key.first);
        }
        return names;
    }

    // The latest fills, oldest first. There are at most kRecent.
    std::vector<Fill> recent() const { return {recent_.begin(), recent_.end()}; }

    // One line for each fill that was applied, in the order they came.
    const std::string& audit() const { return audit_; }

    const Counters& counters() const { return counters_; }
    bool over_limit() const { return over_limit_; }

    // Changes the limit during the day. Sends an alert if the exposure is now too high.
    void set_exposure_limit(std::int64_t limit) {
        exposure_limit_ = limit;
        check_exposure();
    }

    // Writes the table that's emailed at the end of the day.
    void write_report(std::ostream& out) const {
        out << "account,symbol,qty,average,realised,unrealised\n";
        for (const auto& [key, p] : positions_) {
            const std::int64_t average = p.qty == 0 ? 0 : p.cost / magnitude(p.qty);
            out << key.first << ',' << key.second << ',' << p.qty << ',' << average << ',' << p.realised << ',' << unrealised(p) << '\n';
        }
        out << "gross exposure," << gross_exposure() << '\n';
    }

    // Starts a new day. Positions are carried over at the last price, and the limit and listeners stay.
    void roll_day() {
        for (auto it = positions_.begin(); it != positions_.end();) {
            Position& p = it->second;
            if (p.qty == 0) {
                it = positions_.erase(it);
                continue;
            }
            p.cost = exposure(p);
            p.realised = 0;
            ++it;
        }
        seen_.clear();
        recent_.clear();
        audit_.clear();
        counters_ = Counters{};
    }

private:
    // The feed sends some fills again after it reconnects.
    bool already_seen(const std::string& exec_id) const {
        return std::find(seen_.begin(), seen_.end(), exec_id) != seen_.end();
    }

    void remember(const Fill& fill) {
        if (recent_.size() == kRecent) recent_.pop_front();
        recent_.push_back(fill);
    }

    void write_audit(const Fill& fill, const Position& after) {
        std::string line = std::to_string(fill.time);
        line += ' ';
        line += fill.exec_id;
        line += ' ';
        line += fill.account;
        line += fill.side == Side::buy ? " buy " : " sell ";
        line += std::to_string(fill.qty);
        line += ' ';
        line += fill.symbol;
        line += " at ";
        line += std::to_string(fill.price);
        line += ", now ";
        line += std::to_string(after.qty);
        line += '\n';
        audit_ += line;
    }

    // Alerts once each time the exposure goes over the limit.
    void check_exposure() {
        const std::int64_t gross = gross_exposure();
        const bool over = gross > exposure_limit_;
        if (over && !over_limit_) {
            ++counters_.alerts;
            for (const AlertListener& listener : alert_listeners_) listener(gross);
        }
        over_limit_ = over;
    }

    PositionMap positions_;
    std::vector<std::string> seen_;
    std::deque<Fill> recent_;
    std::string audit_;
    std::vector<FillListener> fill_listeners_;
    std::vector<AlertListener> alert_listeners_;
    std::int64_t exposure_limit_;
    std::int64_t gross_ = 0;  // always the sum of exposure() over positions_
    Counters counters_;
    bool over_limit_ = false;
};
