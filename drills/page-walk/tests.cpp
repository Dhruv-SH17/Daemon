#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

// Builds tables in simulated memory. Tables start at 0x1000, and the first one is the root.
struct Builder {
    PhysicalMemory mem;
    std::uint64_t next = 0x1000;
    std::uint64_t root = new_table();

    std::uint64_t new_table() {
        const std::uint64_t t = next;
        next += 0x1000;
        mem.words.resize(next / 8);
        return t;
    }
    std::uint64_t& entry(std::uint64_t table, std::uint64_t va, int shift) {
        return mem.words[table / 8 + ((va >> shift) & 511)];
    }
    // Maps the page of 1 << page_shift bytes that holds va, and puts extra flags in every entry.
    void map(std::uint64_t va, std::uint64_t pa, int page_shift, std::uint64_t flags = 0) {
        std::uint64_t table = root;
        for (int shift = 39; shift > page_shift; shift -= 9) {
            if (!entry(table, va, shift)) {
                const std::uint64_t t = new_table();
                entry(table, va, shift) = t | 1 | flags;
            }
            table = entry(table, va, shift) & 0x000F'FFFF'FFFF'F000;
        }
        entry(table, va, page_shift) = pa | 1 | flags | (page_shift > 12 ? 0x80 : 0);
    }
};

static void check(const Builder& b, std::uint64_t va, std::uint64_t want, int reads) {
    b.mem.reads = 0;
    const auto got = translate(b.mem, b.root, va);
    CHECK_MSG(got.has_value(), "expected a translation, got nullopt");
    CHECK_EQ(*got, want);
    CHECK_EQ(b.mem.reads, reads);
}

SAMPLE("a 4 KiB page") {
    Builder b;
    b.map(0x7F12'3456'7000, 0x5000, 12, 2);
    check(b, 0x7F12'3456'7123, 0x5123, 4);
    CHECK(!translate(b.mem, b.root, 0x7F12'3456'8123).has_value());
}

SAMPLE("a 2 MiB page") {
    Builder b;
    b.map(0x4000'0000, 0x60'0000, 21);
    check(b, 0x4012'3456, 0x72'3456, 3);
}

TEST("a 1 GiB page") {
    Builder b;
    b.map(0x40'0000'0000, 0x1'4000'0000, 30);
    check(b, 0x40'2345'6789, 0x1'6345'6789, 2);
}

TEST("flags at both ends of an entry are ignored") {
    Builder b;
    const std::uint64_t flags = 0xFFF0'0000'0000'0F66;  // everything but present, huge and the address
    b.map(0x1234'5000, 0xABC'D000, 12, flags);
    check(b, 0x1234'5FFF, 0xABC'DFFF, 4);
}

TEST("bit 12 of a huge entry is a flag") {
    Builder b;
    b.map(0x8000'0000, 0x20'0000, 21);
    b.map(0x1'0000'0000, 0x4000'0000, 30);
    for (auto& w : b.mem.words)
        if (w & 0x80) w |= 0x1000;
    check(b, 0x8000'0042, 0x20'0042, 3);
    check(b, 0x1'0000'0042, 0x4000'0042, 2);
}

TEST("bit 7 means nothing in the last level") {
    Builder b;
    b.map(0x9000, 0x7000, 12);
    for (auto& w : b.mem.words)
        if ((w & 0x000F'FFFF'FFFF'F000) == 0x7000) w |= 0x80;
    check(b, 0x9ABC, 0x7ABC, 4);
}

TEST("an entry that isn't present stops the walk, whatever else it holds") {
    for (int level = 0; level < 4; ++level) {
        Builder b;
        b.map(0x1234'5000, 0x8000, 12, 2);
        std::uint64_t table = b.root;
        for (int i = 0; i < level; ++i) table = b.entry(table, 0x1234'5000, 39 - 9 * i) & 0x000F'FFFF'FFFF'F000;
        b.entry(table, 0x1234'5000, 39 - 9 * level) &= ~std::uint64_t{1};
        b.mem.reads = 0;
        CHECK(!translate(b.mem, b.root, 0x1234'5678).has_value());
        CHECK_EQ(b.mem.reads, level + 1);
    }
}

TEST("many random pages, in both halves of the address space") {
    std::mt19937_64 rng(1);
    Builder b;
    std::map<std::uint64_t, std::uint64_t> pages;
    for (int i = 0; i < 200; ++i) {
        std::uint64_t va = (rng() >> 17) & ~std::uint64_t{4095};
        if (i % 2) va |= 0xFFFF'8000'0000'0000;
        const std::uint64_t pa = (rng() % (std::uint64_t{1} << 40)) << 12;
        b.map(va, pa, 12);
        pages[va] = pa;
    }
    for (const auto& [va, pa] : pages) {
        const std::uint64_t offset = rng() % 4096;
        check(b, va + offset, pa + offset, 4);
    }
}
