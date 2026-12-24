#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>

using S = std::string;

SAMPLE("the example") {
    StreamReassembler r(1000);
    CHECK_EQ(r.on_segment(1000, "BUY "), S("BUY "));
    CHECK_EQ(r.on_segment(1007, " AAPL"), S(""));
    CHECK_EQ(r.buffered(), 5u);
    CHECK_EQ(r.on_segment(1002, "Y 100 AA"), S("100 AAPL"));
    CHECK_EQ(r.next_seq(), 1012u);
    CHECK_EQ(r.buffered(), 0u);
}

SAMPLE("duplicates return nothing") {
    StreamReassembler r(1);
    CHECK_EQ(r.on_segment(1, "abc"), S("abc"));
    CHECK_EQ(r.on_segment(1, "abc"), S(""));
    CHECK_EQ(r.on_segment(2, "b"), S(""));
    CHECK_EQ(r.on_segment(5, "ef"), S(""));
    CHECK_EQ(r.on_segment(5, "ef"), S(""));
    CHECK_EQ(r.buffered(), 2u);
    CHECK_EQ(r.on_segment(4, "d"), S("def"));
}

TEST("an empty segment changes nothing") {
    StreamReassembler r(10);
    CHECK_EQ(r.on_segment(10, ""), S(""));
    CHECK_EQ(r.on_segment(12, ""), S(""));
    CHECK_EQ(r.buffered(), 0u);
    CHECK_EQ(r.on_segment(10, "xy"), S("xy"));
    CHECK_EQ(r.next_seq(), 12u);
}

TEST("a longer copy of a held segment") {
    StreamReassembler r(0);
    CHECK_EQ(r.on_segment(2, "cd"), S(""));
    CHECK_EQ(r.on_segment(2, "cdef"), S(""));
    CHECK_EQ(r.buffered(), 4u);
    CHECK_EQ(r.on_segment(0, "ab"), S("abcdef"));
}

TEST("one segment covers several held ones and the gaps between") {
    StreamReassembler r(0);
    r.on_segment(2, "c");
    r.on_segment(5, "fg");
    r.on_segment(9, "j");
    CHECK_EQ(r.buffered(), 4u);
    CHECK_EQ(r.on_segment(1, "bcdefghi"), S(""));
    CHECK_EQ(r.buffered(), 9u);
    CHECK_EQ(r.on_segment(0, "a"), S("abcdefghij"));
}

TEST("the numbers wrap inside a segment") {
    StreamReassembler r(0xfffffffe);
    CHECK_EQ(r.on_segment(2, "ef"), S(""));
    CHECK_EQ(r.on_segment(0xfffffffe, "abcd"), S("abcdef"));
    CHECK_EQ(r.next_seq(), 4u);
    CHECK_EQ(r.on_segment(0xffffffff, "bcdefg"), S("g"));
}

TEST("the numbers wrap between held segments") {
    StreamReassembler r(0xfffffff8);
    CHECK_EQ(r.on_segment(0, "ij"), S(""));
    CHECK_EQ(r.on_segment(0xfffffffc, "efgh"), S(""));
    CHECK_EQ(r.buffered(), 6u);
    CHECK_EQ(r.on_segment(0xfffffff8, "abcd"), S("abcdefghij"));
}

TEST("random segments of a stream that wraps") {
    std::mt19937 rng(21);
    for (int round = 0; round < 60; ++round) {
        S text;
        for (int i = 0; i < 400; ++i) text += static_cast<char>('a' + rng() % 26);
        const std::uint32_t first = 0u - static_cast<std::uint32_t>(rng() % 400);
        StreamReassembler r(first);
        S got;
        std::vector<bool> seen(text.size() + 1);
        while (got.size() < text.size()) {
            const std::size_t at = rng() % text.size(), len = rng() % 40;
            const S segment = text.substr(at, len);
            got += r.on_segment(first + static_cast<std::uint32_t>(at), segment);
            for (std::size_t i = at; i < at + segment.size(); ++i) seen[i] = true;
            std::size_t ready = 0;
            while (seen[ready]) ++ready;
            CHECK_EQ(got, text.substr(0, ready));
            CHECK_EQ(r.next_seq(), first + static_cast<std::uint32_t>(ready));
            CHECK_EQ(r.buffered(), static_cast<std::size_t>(std::count(seen.begin() + static_cast<std::ptrdiff_t>(ready), seen.end(), true)));
        }
    }
}
