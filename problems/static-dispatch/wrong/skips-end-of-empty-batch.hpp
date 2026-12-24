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

// The message is const because that's all the dispatcher can offer.
template <class H, class M>
concept Handles = requires(H& h, const M& m) { h.on(m); };

template <class H>
concept FeedHandler = Handles<H, AddOrder> && Handles<H, CancelOrder>;

template <FeedHandler H>
class FeedDispatcher {
public:
    explicit FeedDispatcher(H& handler) : handler_(handler) {}

    template <class M>
    static constexpr bool handles = Handles<H, M>;

    bool dispatch(const Message& message) {
        return std::visit(
            [this]<class M>(const M& m) {
                if constexpr (handles<M>) {
                    static_cast<void>(handler_.on(m));
                    return true;
                } else {
                    return false;
                }
            },
            message);
    }

    std::size_t dispatch_batch(std::span<const Message> messages) {
        if (messages.empty()) return 0;
        std::size_t handled = 0;
        for (const Message& m : messages) handled += dispatch(m);
        if constexpr (requires { handler_.on_batch_end(); }) static_cast<void>(handler_.on_batch_end());
        return handled;
    }

private:
    H& handler_;
};
