#include "solution.hpp"
#include "harness.hpp"

using Side_ = std::vector<Level>;

SAMPLE("the standard check value") {
    CHECK_EQ(crc32("123456789"), 0xCBF43926u);
    CHECK_EQ(crc32(""), 0u);
}

SAMPLE("two levels on each side") {
    const Side_ bids{{100, 5}, {99, 3}}, asks{{101, 7}, {102, 1}};
    CHECK_EQ(book_checksum(bids, asks), 0x5FD07C58u);
}

TEST("bytes above 127") {
    CHECK_EQ(crc32("\xff\x80\xfe"), 0x205FAAAFu);
}

TEST("sides of different lengths") {
    const Side_ bids{{100, 5}}, asks{{101, 7}, {102, 1}};
    CHECK_EQ(book_checksum(bids, asks), 0x8C2ADFC0u);
    CHECK_EQ(book_checksum({}, asks), crc32("101:7:102:1"));
    CHECK_EQ(book_checksum(bids, {}), crc32("100:5"));
    CHECK_EQ(book_checksum({}, {}), 0u);
}

TEST("only the best ten levels count") {
    Side_ bids, asks;
    for (int i = 0; i < 25; ++i) {
        bids.push_back({1000 - i, static_cast<std::uint64_t>(i + 1)});
        asks.push_back({1001 + i, static_cast<std::uint64_t>(i + 11)});
    }
    CHECK_EQ(book_checksum(bids, asks), 0xBD2DA28Au);
}

TEST("negative prices and the largest quantity") {
    const Side_ bids{{-5, UINT64_MAX}}, asks{{-4, 1}};
    CHECK_EQ(book_checksum(bids, asks), 0x70618339u);
}
