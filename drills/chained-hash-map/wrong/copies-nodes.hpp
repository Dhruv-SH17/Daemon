#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Spreads the key's bits, so that sequential ids don't matter.
inline std::uint64_t mix(std::uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return x;
}

template <class V>
class ChainedMap {
    struct Node {
        std::uint64_t key;
        V value;
        Node* next;
    };

public:
    ChainedMap() = default;
    ChainedMap(const ChainedMap&) = delete;
    ChainedMap& operator=(const ChainedMap&) = delete;
    ~ChainedMap() {
        for (Node* n : table_) {
            while (n) {
                Node* next = n->next;
                delete n;
                n = next;
            }
        }
    }

    bool insert(std::uint64_t key, V value) {
        if (find(key)) return false;
        if (size_ == table_.size()) grow();
        Node*& head = table_[index(key)];
        head = new Node{key, std::move(value), head};
        ++size_;
        return true;
    }

    V* find(std::uint64_t key) {
        for (Node* n = table_[index(key)]; n; n = n->next)
            if (n->key == key) return &n->value;
        return nullptr;
    }

    bool erase(std::uint64_t key) {
        // link is whichever pointer leads to the current node: the bucket head, or a node's next.
        for (Node** link = &table_[index(key)]; *link; link = &(*link)->next) {
            if ((*link)->key != key) continue;
            Node* dead = *link;
            *link = dead->next;
            delete dead;
            --size_;
            return true;
        }
        return false;
    }

    std::size_t size() const { return size_; }
    std::size_t buckets() const { return table_.size(); }

private:
    std::size_t index(std::uint64_t key) const { return mix(key) & (table_.size() - 1); }

    void grow() {
        std::vector<Node*> old(table_.size() * 2);
        old.swap(table_);
        for (Node* n : old) {
            while (n) {
                Node* next = n->next;  // save it: the relink below overwrites n->next
                Node*& head = table_[index(n->key)];
                head = new Node{n->key, std::move(n->value), head};
                delete n;
                n = next;
            }
        }
    }

    std::vector<Node*> table_ = std::vector<Node*>(8);
    std::size_t size_ = 0;
};
