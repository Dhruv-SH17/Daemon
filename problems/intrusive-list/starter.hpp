#pragma once
#include <cstddef>
#include <iterator>

template <class Tag = void>
class ListHook {
public:
    ListHook() noexcept = default;
    // TODO: copying, assigning and destroying

    bool is_linked() const noexcept {
        return false;  // TODO
    }

    void unlink() noexcept {
        // TODO
    }

private:
    // TODO: the links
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
        explicit iterator(Hook* hook) noexcept : hook_(hook) {}
        T& operator*() const noexcept { return static_cast<T&>(*hook_); }
        T* operator->() const noexcept { return &**this; }
        iterator& operator++() noexcept { return *this; }  // TODO
        iterator& operator--() noexcept { return *this; }  // TODO
        iterator operator++(int) noexcept { iterator old = *this; ++*this; return old; }
        iterator operator--(int) noexcept { iterator old = *this; --*this; return old; }
        bool operator==(const iterator&) const noexcept = default;

    private:
        Hook* hook_ = nullptr;
    };

    IntrusiveList() noexcept = default;
    ~IntrusiveList() {
        // TODO
    }
    IntrusiveList(const IntrusiveList&) = delete;
    IntrusiveList& operator=(const IntrusiveList&) = delete;

    void push_back(T& x) noexcept {
        (void)x;  // TODO
    }
    void push_front(T& x) noexcept {
        (void)x;  // TODO
    }
    iterator insert(iterator before, T& x) noexcept {
        (void)x;  // TODO
        return before;
    }
    iterator erase(iterator it) noexcept {
        return it;  // TODO
    }
    void pop_front() noexcept {
        // TODO
    }
    void splice_back(IntrusiveList& other) noexcept {
        (void)other;  // TODO
    }
    void clear() noexcept {
        // TODO
    }

    T& front() noexcept { return *begin(); }  // TODO
    T& back() noexcept { return *begin(); }   // TODO
    bool empty() const noexcept {
        return true;  // TODO
    }
    std::size_t count() const noexcept {
        return 0;  // TODO
    }

    iterator begin() noexcept { return iterator(); }  // TODO
    iterator end() noexcept { return iterator(); }    // TODO
    static iterator iterator_to(T& x) noexcept {
        (void)x;  // TODO
        return iterator();
    }

private:
    // TODO: storage
};
