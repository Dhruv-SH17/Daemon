#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

struct AddOrder { std::uint64_t id; std::int64_t price; std::uint32_t qty; char side; };
struct CancelOrder { std::uint64_t id; std::uint32_t qty; };
struct Trade { std::uint64_t id; std::int64_t price; std::uint32_t qty; };
struct Heartbeat { std::uint64_t time_ns; };

using Message = std::variant<AddOrder, CancelOrder, Trade, Heartbeat>;

// TODO: require on(const AddOrder&) and on(const CancelOrder&)
template <class H>
concept FeedHandler = true;

template <FeedHandler H>
class FeedDispatcher {
public:
    explicit FeedDispatcher(H& handler) : handler_(handler) {}

    // True if the handler accepts a const M.
    template <class M>
    static constexpr bool handles = false;  // TODO

    // Calls the matching on(), if there is one. Returns whether the handler has it.
    bool dispatch(const Message& message) {
        // TODO
        (void)message;
        return false;
    }

    // Dispatches in order, then calls on_batch_end() if the handler has it. Returns the number handled.
    std::size_t dispatch_batch(std::span<const Message> messages) {
        // TODO
        (void)messages;
        return 0;
    }

private:
    H& handler_;
};
