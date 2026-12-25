#pragma once
#include <iterator>
#include <ranges>
#include <utility>

template <std::ranges::view V>
    requires std::ranges::forward_range<V>
class EveryNth : public std::ranges::view_interface<EveryNth<V>> {
    using Base = std::ranges::iterator_t<V>;
    using Last = std::ranges::sentinel_t<V>;
    using Diff = std::ranges::range_difference_t<V>;

public:
    class iterator {
    public:
        using value_type = std::ranges::range_value_t<V>;
        using difference_type = Diff;

        iterator() = default;
        iterator(Base at, Last last, Diff n) : at_(std::move(at)), last_(std::move(last)), n_(n) {}

        decltype(auto) operator*() const { return *at_; }
        iterator& operator++() {
            for (Diff i = 0; i + 1 < n_ && at_ != last_; ++i) ++at_;
            return *this;
        }
        iterator operator++(int) {
            iterator old = *this;
            ++*this;
            return old;
        }
        friend bool operator==(const iterator& a, const iterator& b) { return a.at_ == b.at_; }
        friend bool operator==(const iterator& a, std::default_sentinel_t) { return a.at_ == a.last_; }

    private:
        Base at_{};
        Last last_{};
        Diff n_ = 1;
    };

    EveryNth(V base, Diff n) : base_(std::move(base)), n_(n) {}

    iterator begin() { return {std::ranges::begin(base_), std::ranges::end(base_), n_}; }
    std::default_sentinel_t end() { return {}; }

private:
    V base_;
    Diff n_;
};

template <class R>
EveryNth(R&&, std::ranges::range_difference_t<R>) -> EveryNth<std::views::all_t<R>>;
