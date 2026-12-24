#pragma once
#include <memory>
#include <utility>

template <class T>
class Rc {
    struct Block {
        template <class... Args>
        explicit Block(Args&&... args) : owned(new T(std::forward<Args>(args)...)), value(*owned) {}
        ~Block() { delete owned; }
        long count = 1;
        T* owned;
        T& value;
    };

public:
    Rc() noexcept = default;
    Rc(const Rc& other) noexcept : block_(other.block_) {
        if (block_) ++block_->count;
    }
    Rc(Rc&& other) noexcept : block_(std::exchange(other.block_, nullptr)) {}

    Rc& operator=(Rc other) noexcept {
        std::swap(block_, other.block_);
        return *this;
    }

    ~Rc() {
        if (block_ && --block_->count == 0) delete block_;
    }

    T* get() const noexcept { return block_ ? std::addressof(block_->value) : nullptr; }
    T& operator*() const noexcept { return block_->value; }
    T* operator->() const noexcept { return get(); }
    long use_count() const noexcept { return block_ ? block_->count : 0; }

private:
    explicit Rc(Block* block) noexcept : block_(block) {}

    template <class U, class... Args>
    friend Rc<U> make_rc(Args&&... args);

    Block* block_ = nullptr;
};

template <class T, class... Args>
Rc<T> make_rc(Args&&... args) {
    // If the constructor throws, `new` frees the block.
    return Rc<T>(new typename Rc<T>::Block(std::forward<Args>(args)...));
}
