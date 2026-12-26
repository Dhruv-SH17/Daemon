#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

namespace {
struct Block { unsigned char* p; std::size_t size; unsigned char mark; };

std::uintptr_t number(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

// Every block is aligned, is inside the object, shares no byte with another, and still holds what was written.
void check_blocks(const Memory& memory, const std::vector<Block>& blocks) {
    const auto start = number(&memory), end = start + sizeof memory;
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        const auto at = number(blocks[i].p);
        CHECK_MSG(at % 16 == 0, "an address isn't a multiple of 16");
        CHECK_MSG(at >= start && at + blocks[i].size <= end, "a block isn't inside the Memory object");
        for (std::size_t j = 0; j < i; ++j) {
            const auto other = number(blocks[j].p);
            CHECK_MSG(at + blocks[i].size <= other || other + blocks[j].size <= at, "two blocks share a byte");
        }
        for (std::size_t k = 0; k < blocks[i].size; ++k) CHECK_MSG(blocks[i].p[k] == blocks[i].mark, "the contents of a block changed");
    }
}

Block fill(void* p, std::size_t size, int mark) {
    CHECK_MSG(p != nullptr, "a request for " + std::to_string(size) + " bytes that fits returned nullptr");
    std::memset(p, mark, size);
    return {static_cast<unsigned char*>(p), size, static_cast<unsigned char>(mark)};
}
}

SAMPLE("two requests get separate memory") {
    Memory memory;
    void* a = memory.allocate(100);
    void* b = memory.allocate(20);
    CHECK_MSG(a != nullptr && b != nullptr, "both requests fit, but one returned nullptr");
    check_blocks(memory, {fill(a, 100, 1), fill(b, 20, 2)});
}

SAMPLE("too big returns nullptr, and changes nothing") {
    Memory memory;
    CHECK(memory.allocate(5000) == nullptr);
    CHECK(memory.allocate(4000) != nullptr);
    CHECK(memory.allocate(2000) == nullptr);
}

TEST("every address suits any ordinary type") {
    Memory memory;
    std::vector<Block> blocks;
    for (const std::size_t size : {1, 8, 3, 16, 17, 24, 5, 31, 33, 2}) {
        void* p = memory.allocate(size);
        CHECK_MSG(p != nullptr, "a small request returned nullptr");
        blocks.push_back(fill(p, size, static_cast<int>(blocks.size()) + 1));
    }
    check_blocks(memory, blocks);
}

TEST("addresses are right when the object is part of something else") {
    struct alignas(16) Holder { std::uint64_t before; Memory memory; };
    Holder holder{};
    for (int i = 0; i < 5; ++i) {
        void* p = holder.memory.allocate(20);
        CHECK_MSG(p != nullptr, "a small request returned nullptr");
        CHECK_MSG(number(p) % 16 == 0, "an address isn't a multiple of 16 when the Memory object comes after another member");
    }
}

TEST("absurd sizes") {
    Memory memory;
    const std::size_t most = std::numeric_limits<std::size_t>::max();
    for (std::size_t less = 0; less < 70; ++less) CHECK_MSG(memory.allocate(most - less) == nullptr, "an enormous request was given an address");
    CHECK(memory.allocate(most / 2 + 1) == nullptr);
    CHECK(memory.allocate(4097) == nullptr);
    CHECK_MSG(memory.allocate(4000) != nullptr, "failed requests used up space");
}

TEST("a failed request leaves room for a smaller one") {
    Memory memory;
    std::vector<Block> blocks{fill(memory.allocate(3000), 3000, 1)};
    CHECK(memory.allocate(1200) == nullptr);
    void* p = memory.allocate(1000);
    CHECK_MSG(p != nullptr, "3,000 and 1,000 bytes fit, even with 48 bytes extra for each");
    blocks.push_back(fill(p, 1000, 2));
    check_blocks(memory, blocks);
}

TEST("no more than 48 bytes are lost on each request") {
    for (const std::size_t size : {1, 15, 16, 17, 40, 100, 333, 1000}) {
        Memory memory;
        std::vector<Block> blocks;
        while (void* p = memory.allocate(size)) blocks.push_back(fill(p, size, static_cast<int>(blocks.size() % 250) + 1));
        CHECK_MSG(blocks.size() >= 4096 / (size + 48), "only " + std::to_string(blocks.size()) + " requests of " + std::to_string(size) + " bytes fitted");
        check_blocks(memory, blocks);
    }
}

TEST("random sizes") {
    std::mt19937 rng(5);
    for (int round = 0; round < 100; ++round) {
        Memory memory;
        std::vector<Block> blocks;
        std::size_t budget = 0;
        for (int i = 0; i < 60; ++i) {
            const std::size_t size = 1 + rng() % (rng() % 4 ? 60 : 900);
            void* p = memory.allocate(size);
            if (!p) {
                CHECK_MSG(budget + size + 48 > 4096, "a request that fits returned nullptr");
                continue;
            }
            budget += size + 48;
            blocks.push_back(fill(p, size, i + 1));
        }
        check_blocks(memory, blocks);
    }
}

SAMPLE("everything given back is one piece again") {
    Memory memory;
    void* a = memory.allocate(2000);
    void* b = memory.allocate(1900);
    CHECK(a != nullptr && b != nullptr);
    memory.release(a);
    memory.release(b);
    CHECK_MSG(memory.allocate(4000) != nullptr, "everything was released, but 4,000 bytes don't fit");
}

TEST("releasing nullptr does nothing") {
    Memory memory;
    memory.release(nullptr);
    std::vector<Block> blocks{fill(memory.allocate(100), 100, 1)};
    memory.release(nullptr);
    blocks.push_back(fill(memory.allocate(100), 100, 2));
    check_blocks(memory, blocks);
}

TEST("three neighbours join, whatever the order") {
    std::vector<int> order{0, 1, 2};
    do {
        Memory memory;
        std::vector<Block> blocks;
        while (void* p = memory.allocate(200)) blocks.push_back(fill(p, 200, static_cast<int>(blocks.size()) + 1));
        std::sort(blocks.begin(), blocks.end(), [](const Block& a, const Block& b) { return number(a.p) < number(b.p); });
        CHECK(blocks.size() >= 16);
        for (const int i : order) memory.release(blocks[static_cast<std::size_t>(5 + i)].p);
        blocks.erase(blocks.begin() + 5, blocks.begin() + 8);
        void* p = memory.allocate(600);  // the three were at least this long, whatever else they had
        CHECK_MSG(p != nullptr || number(blocks[5].p) - number(blocks[4].p) - 200 < 600 + 96, "three free neighbours of 200 bytes couldn't hold one block of 600");
        if (p) blocks.push_back(fill(p, 600, 99));
        check_blocks(memory, blocks);
    } while (std::next_permutation(order.begin(), order.end()));
}

TEST("runs of neighbours join, in random orders") {
    std::mt19937 rng(6);
    for (int round = 0; round < 200; ++round) {
        Memory memory;
        std::vector<Block> blocks;
        const std::size_t size = 40 + rng() % 100;
        while (void* p = memory.allocate(size)) blocks.push_back(fill(p, size, static_cast<int>(blocks.size()) + 1));
        std::shuffle(blocks.begin(), blocks.end(), rng);
        for (const Block& b : blocks) memory.release(b.p);
        void* p = memory.allocate(4000);
        CHECK_MSG(p != nullptr, "everything was released, but 4,000 bytes don't fit");
        check_blocks(memory, {fill(p, 4000, 7)});
    }
}

TEST("months of use") {
    std::mt19937 rng(7);
    Memory memory;
    std::vector<Block> blocks;
    for (int step = 0; step < 20000; ++step) {
        if (rng() % 1000 == 0) {
            while (!blocks.empty()) memory.release(blocks.back().p), blocks.pop_back();
            void* p = memory.allocate(4000);
            CHECK_MSG(p != nullptr, "everything was released, but 4,000 bytes don't fit");
            memory.release(p);
        }
        if (!blocks.empty() && rng() % 2) {
            const std::size_t i = rng() % blocks.size();
            memory.release(blocks[i].p);
            blocks[i] = blocks.back();
            blocks.pop_back();
        } else {
            const std::size_t size = 1 + rng() % (rng() % 4 ? 80 : 900);
            void* p = memory.allocate(size);
            if (p) {
                blocks.push_back(fill(p, size, step % 251 + 1));
            } else {
                std::sort(blocks.begin(), blocks.end(), [](const Block& a, const Block& b) { return number(a.p) < number(b.p); });
                for (std::size_t i = 1; i < blocks.size(); ++i) {
                    const std::size_t gap = number(blocks[i].p) - number(blocks[i - 1].p) - blocks[i - 1].size;
                    CHECK_MSG(gap < size + 96, "a request for " + std::to_string(size) + " bytes failed, with a gap of " + std::to_string(gap) + " between two blocks");
                }
            }
        }
        check_blocks(memory, blocks);
    }
}

TEST("nothing comes from the heap") {
    CHECK_MSG(sizeof(Memory) <= 4096 + 128, "the object is " + std::to_string(sizeof(Memory)) + " bytes");
    const std::size_t before = jh::alloc_count();
    Memory memory;
    for (int i = 0; i < 300; ++i) {
        void* p = memory.allocate(50);
        if (i % 3) memory.release(p);
    }
    CHECK_EQ(jh::alloc_count(), before);
}
