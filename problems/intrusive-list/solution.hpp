#pragma once
#include <cstddef>
#include <iterator>

template <class T, class Tag>
class IntrusiveList;

template <class Tag = void>
class ListHook {
public:
    ListHook() noexcept = default;
    ListHook(const ListHook&) noexcept {}                         // a copy isn't in any list
    ListHook& operator=(const ListHook&) noexcept { return *this; }  // and assigning doesn't move us
    ~ListHook() { unlink(); }

    bool is_linked() const noexcept { return next_ != nullptr; }

    void unlink() noexcept {
        if (!next_) return;
        prev_->next_ = next_;
        next_->prev_ = prev_;
        prev_ = next_ = nullptr;
    }

private:
    template <class, class>
    friend class IntrusiveList;

    void insert_before(ListHook& pos) noexcept {
        prev_ = pos.prev_;
        next_ = &pos;
        prev_->next_ = this;
        pos.prev_ = this;
    }

    ListHook* prev_ = nullptr;
    ListHook* next_ = nullptr;
};

template <class T, class Tag = void>
class IntrusiveList {
    using Hook = ListHook<Tag>;

public:
    class iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        iterator() noexcept = default;
        T& operator*() const noexcept { return static_cast<T&>(*hook_); }
        T* operator->() const noexcept { return &**this; }
        iterator& operator++() noexcept { hook_ = hook_->next_; return *this; }
        iterator& operator--() noexcept { hook_ = hook_->prev_; return *this; }
        iterator operator++(int) noexcept { iterator old = *this; ++*this; return old; }
        iterator operator--(int) noexcept { iterator old = *this; --*this; return old; }
        bool operator==(const iterator&) const noexcept = default;

    private:
        friend class IntrusiveList;
        explicit iterator(Hook* hook) noexcept : hook_(hook) {}
        Hook* hook_ = nullptr;
    };

    IntrusiveList() noexcept { reset(); }
    ~IntrusiveList() { clear(); }
    IntrusiveList(const IntrusiveList&) = delete;
    IntrusiveList& operator=(const IntrusiveList&) = delete;

    void push_back(T& x) noexcept { hook(x).insert_before(root_); }
    void push_front(T& x) noexcept { hook(x).insert_before(*root_.next_); }

    iterator insert(iterator before, T& x) noexcept {
        hook(x).insert_before(*before.hook_);
        return iterator(&hook(x));
    }

    iterator erase(iterator it) noexcept {
        Hook* next = it.hook_->next_;
        it.hook_->unlink();
        return iterator(next);
    }

    void pop_front() noexcept { root_.next_->unlink(); }

    void splice_back(IntrusiveList& other) noexcept {
        if (this == &other || other.empty()) return;
        Hook *first = other.root_.next_, *last = other.root_.prev_;
        first->prev_ = root_.prev_;
        root_.prev_->next_ = first;
        last->next_ = &root_;
        root_.prev_ = last;
        other.reset();
    }

    void clear() noexcept {
        while (!empty()) pop_front();
    }

    T& front() noexcept { return static_cast<T&>(*root_.next_); }
    T& back() noexcept { return static_cast<T&>(*root_.prev_); }
    bool empty() const noexcept { return root_.next_ == &root_; }

    std::size_t count() const noexcept {
        std::size_t n = 0;
        for (const Hook* h = root_.next_; h != &root_; h = h->next_) ++n;
        return n;
    }

    iterator begin() noexcept { return iterator(root_.next_); }
    iterator end() noexcept { return iterator(&root_); }
    static iterator iterator_to(T& x) noexcept { return iterator(&hook(x)); }

private:
    static Hook& hook(T& x) noexcept { return x; }  // picks the base with this tag
    void reset() noexcept { root_.prev_ = root_.next_ = &root_; }

    Hook root_;  // a sentinel in a ring: before the first element and after the last
};
