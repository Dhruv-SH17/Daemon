#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

namespace {
using Handle = Memory::Handle;
struct Block { Handle h; std::size_t size; unsigned char mark; };

std::uintptr_t number(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

// Asks where every block is, then checks that it's aligned, is inside the object, shares no byte with another
// and still holds what was written.
void check_blocks(Memory& memory, const std::vector<Block>& blocks) {
    const auto start = number(&memory), end = start + sizeof memory;
    std::vector<std::uintptr_t> at;
    for (const Block& b : blocks) {
        const auto* p = static_cast<const unsigned char*>(memory.get(b.h));
        CHECK_MSG(p != nullptr, "get returned nullptr for a block that's still held");
        at.push_back(number(p));
    }
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        CHECK_MSG(at[i] % 16 == 0, "an address isn't a multiple of 16");
        CHECK_MSG(at[i] >= start && at[i] + blocks[i].size <= end, "a block isn't inside the Memory object");
        for (std::size_t j = 0; j < i; ++j)
            CHECK_MSG(at[i] + blocks[i].size <= at[j] || at[j] + blocks[j].size <= at[i], "two blocks share a byte");
        const auto* p = static_cast<const unsigned char*>(memory.get(blocks[i].h));
        CHECK_MSG(number(p) == at[i], "get gave two addresses, with no allocate or release in between");
        for (std::size_t k = 0; k < blocks[i].size; ++k) CHECK_MSG(p[k] == blocks[i].mark, "the contents of a block changed");
    }
}

Block fill(Memory& memory, Handle h, std::size_t size, int mark) {
    CHECK_MSG(h != 0, "a request for " + std::to_string(size) + " bytes that fits returned 0");
    void* p = memory.get(h);
    CHECK_MSG(p != nullptr, "get returned nullptr for a new block");
    std::memset(p, mark, size);
    return {h, size, static_cast<unsigned char>(mark)};
}
}

SAMPLE("a block is found through its handle") {
    Memory memory;
    const Handle h = memory.allocate(sizeof(int));
    CHECK(h != 0);
    *static_cast<int*>(memory.get(h)) = 42;
    const Handle other = memory.allocate(100);
    CHECK(other != 0 && other != h);
    CHECK_EQ(*static_cast<int*>(memory.get(h)), 42);
    CHECK(memory.release(h));
    CHECK(memory.get(h) == nullptr);
    CHECK(!memory.release(h));
}

SAMPLE("free space in pieces can still be used") {
    Memory memory;
    std::vector<Block> all, kept;
    for (int i = 0; i < 27; ++i) all.push_back(fill(memory, memory.allocate(100), 100, i + 1));
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (i % 2) kept.push_back(all[i]);
        else CHECK(memory.release(all[i].h));
    }
    // 13 blocks at 148 bytes leaves 2,172, and the new one may cost 48.
    kept.push_back(fill(memory, memory.allocate(2100), 2100, 200));
    check_blocks(memory, kept);
}

SAMPLE("too big returns 0, and changes nothing") {
    Memory memory;
    std::vector<Block> blocks{fill(memory, memory.allocate(1000), 1000, 1)};
    CHECK_EQ(memory.allocate(5000), 0);
    CHECK_EQ(memory.allocate(3500), 0);
    check_blocks(memory, blocks);
    blocks.push_back(fill(memory, memory.allocate(2900), 2900, 2));
    check_blocks(memory, blocks);
}

TEST("0 is never a block") {
    Memory memory;
    CHECK(memory.get(0) == nullptr);
    CHECK(!memory.release(0));
    std::vector<Block> blocks{fill(memory, memory.allocate(10), 10, 1)};
    CHECK(memory.get(0) == nullptr);
    CHECK(!memory.release(0));
    check_blocks(memory, blocks);
}

TEST("addresses are right when the object is part of something else") {
    struct alignas(16) Holder { std::uint64_t before; Memory memory; };
    Holder holder{};
    for (int i = 0; i < 5; ++i) {
        const Handle h = holder.memory.allocate(20);
        CHECK(h != 0);
        void* p = holder.memory.get(h);
        CHECK_MSG(p != nullptr, "a small request returned nullptr");
        CHECK_MSG(number(p) % 16 == 0, "an address isn't a multiple of 16 when the Memory object comes after another member");
    }
}

TEST("absurd sizes") {
    Memory memory;
    std::vector<Block> blocks{fill(memory, memory.allocate(10), 10, 1)};
    const std::size_t most = std::numeric_limits<std::size_t>::max();
    for (std::size_t less = 0; less < 70; ++less) CHECK_MSG(memory.allocate(most - less) == 0, "an enormous request was given a handle");
    CHECK_EQ(memory.allocate(most / 2 + 1), 0);
    CHECK_EQ(memory.allocate((std::size_t{1} << 32) + 16), 0);
    CHECK_EQ(memory.allocate(4097), 0);
    check_blocks(memory, blocks);
}

TEST("every address suits any ordinary type, before and after other calls") {
    struct Wide { long double a; double b; char c; };
    Memory memory;
    const Handle first = memory.allocate(5);
    const Handle h = memory.allocate(sizeof(Wide));
    CHECK(first != 0 && h != 0);
    new (memory.get(h)) Wide{1.5L, 2.5, 'x'};
    CHECK(memory.release(first));
    for (int i = 0; i < 100; ++i) {
        const Handle big = memory.allocate(3900);
        CHECK(big != 0);
        const Wide& w = *static_cast<const Wide*>(memory.get(h));
        CHECK(w.a == 1.5L && w.b == 2.5 && w.c == 'x');
        CHECK(memory.release(big));
    }
}

TEST("a released handle stays dead when its space is used again") {
    Memory memory;
    std::vector<Handle> dead;
    for (int i = 0; i < 300; ++i) {
        const Handle h = memory.allocate(3000);  // only one fits, so the space must be used again
        CHECK(h != 0);
        for (const Handle old : dead) {
            CHECK_MSG(h != old, "a new block got the handle of an old one");
            CHECK_MSG(memory.get(old) == nullptr, "get found a block for a released handle");
            CHECK_MSG(!memory.release(old), "release accepted a handle that was already released");
        }
        CHECK_MSG(memory.get(h) != nullptr, "releasing an old handle released the new block");
        CHECK(memory.release(h));
        dead.push_back(h);
    }
}

TEST("handles don't come round again") {
    Memory memory;
    const Handle first = memory.allocate(64);
    CHECK(first != 0 && memory.release(first));
    for (int i = 0; i < 300000; ++i) {
        const Handle h = memory.allocate(64);
        CHECK_MSG(h != 0 && h != first, "the first handle was given out again");
        CHECK_MSG(memory.get(first) == nullptr, "get found a block for a released handle");
        CHECK(memory.release(h));
    }
}

TEST("as many small blocks as the rule allows") {
    Memory memory;
    std::vector<Block> blocks;
    for (int round = 0; round < 20; ++round) {
        while (blocks.size() < 83) blocks.push_back(fill(memory, memory.allocate(1), 1, static_cast<int>(blocks.size()) + 1));
        check_blocks(memory, blocks);
        std::vector<Block> kept;
        for (std::size_t i = 0; i < blocks.size(); ++i) {
            if ((i + static_cast<std::size_t>(round)) % 3) kept.push_back(blocks[i]);
            else CHECK(memory.release(blocks[i].h));
        }
        blocks = kept;
        check_blocks(memory, blocks);
    }
}

TEST("one large block, after everything has been released") {
    std::mt19937 rng(8);
    Memory memory;
    for (int round = 0; round < 100; ++round) {
        std::vector<Block> blocks;
        for (int i = 0; i < 20; ++i) blocks.push_back(fill(memory, memory.allocate(150), 150, i + 1));
        std::shuffle(blocks.begin(), blocks.end(), rng);
        for (const Block& b : blocks) CHECK(memory.release(b.h));
        const Block big = fill(memory, memory.allocate(4000), 4000, 9);
        check_blocks(memory, {big});
        CHECK(memory.release(big.h));
    }
}

TEST("weeks of use") {
    std::mt19937 rng(9);
    Memory memory;
    std::vector<Block> blocks;
    std::vector<Handle> dead;
    std::size_t budget = 0;
    for (int step = 0; step < 20000; ++step) {
        if (!blocks.empty() && rng() % 2) {
            const std::size_t i = rng() % blocks.size();
            CHECK(memory.release(blocks[i].h));
            budget -= blocks[i].size + 48;
            dead.push_back(blocks[i].h);
            blocks[i] = blocks.back();
            blocks.pop_back();
        } else {
            std::size_t size = 1 + rng() % (rng() % 4 ? 80 : 900);
            if (rng() % 5 == 0 && budget + 49 <= 4096) size = 4096 - 48 - budget;  // exactly what the rule allows
            const Handle h = memory.allocate(size);
            if (budget + size + 48 <= 4096) CHECK_MSG(h != 0, "a request for " + std::to_string(size) + " bytes failed, with room for it in total");
            if (h) {
                blocks.push_back(fill(memory, h, size, step % 251 + 1));
                budget += size + 48;
            }
        }
        if (!dead.empty()) CHECK_MSG(memory.get(dead[rng() % dead.size()]) == nullptr, "get found a block for a released handle");
        check_blocks(memory, blocks);
    }
}

TEST("nothing comes from the heap") {
    CHECK_MSG(sizeof(Memory) <= 4096 + 128 + 2048, "the object is " + std::to_string(sizeof(Memory)) + " bytes");
    const std::size_t before = jh::alloc_count();
    Memory memory;
    for (int i = 0; i < 300; ++i) {
        const Handle h = memory.allocate(50);
        if (i % 3) memory.release(h);
    }
    CHECK_EQ(jh::alloc_count(), before);
}
