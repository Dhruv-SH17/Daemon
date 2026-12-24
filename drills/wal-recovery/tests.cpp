#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Records = std::vector<std::string>;

SAMPLE("two records, then a torn one") {
    std::string log;
    append_record(log, "put a 1");
    CHECK_EQ(log.size(), 15u);
    append_record(log, "put b 2");
    Recovered r = recover(log);
    CHECK_EQ(r.records, (Records{"put a 1", "put b 2"}));
    CHECK_EQ(r.valid_bytes, 30u);
    log.pop_back();
    r = recover(log);
    CHECK_EQ(r.records, (Records{"put a 1"}));
    CHECK_EQ(r.valid_bytes, 15u);
}

TEST("the exact bytes of a record") {
    std::string log;
    append_record(log, "AB");
    const std::string covered("\x02\0\0\0AB", 6);
    const std::uint32_t c = checksum(covered);
    CHECK_EQ(log.size(), 10u);
    CHECK_EQ(log.substr(0, 4), covered.substr(0, 4));
    for (std::size_t i = 0; i < 4; ++i) CHECK_EQ(+static_cast<unsigned char>(log[4 + i]), static_cast<int>(c >> (8 * i) & 0xFF));
    CHECK_EQ(log.substr(8), std::string("AB"));
}

TEST("an empty log, an empty payload and binary data") {
    CHECK_EQ(recover("").records.size(), 0u);
    std::string log;
    append_record(log, "");
    append_record(log, std::string("\0\xff\0\n", 4));
    const Recovered r = recover(log);
    CHECK_EQ(r.records.size(), 2u);
    CHECK_EQ(r.records[0], std::string());
    CHECK_EQ(r.records[1], std::string("\0\xff\0\n", 4));
    CHECK_EQ(r.valid_bytes, 20u);
}

namespace {
const Records kPayloads{"first", "", "the third record is longer", "4"};
// Builds the log in a block of exactly the right size, so that ASan sees any read past the end.
Recovered recover_exact(const std::string& log) {
    std::vector<char> bytes(log.begin(), log.end());
    return recover({bytes.data(), bytes.size()});
}
}  // namespace

TEST("cut at every byte") {
    std::string log;
    std::vector<std::size_t> ends{0};
    for (const auto& p : kPayloads) {
        append_record(log, p);
        ends.push_back(log.size());
    }
    for (std::size_t cut = 0; cut <= log.size(); ++cut) {
        std::size_t whole = 0;
        while (whole + 1 < ends.size() && ends[whole + 1] <= cut) ++whole;
        const Recovered r = recover_exact(log.substr(0, cut));
        CHECK_EQ(r.records, Records(kPayloads.begin(), kPayloads.begin() + static_cast<std::ptrdiff_t>(whole)));
        CHECK_EQ(r.valid_bytes, ends[whole]);
    }
}

TEST("one damaged byte ends the log there") {
    std::string log;
    std::vector<std::size_t> ends;
    for (const auto& p : kPayloads) {
        append_record(log, p);
        ends.push_back(log.size());
    }
    for (std::size_t at = 0; at < log.size(); ++at) {
        for (int flip : {0x01, 0x80, 0xFF}) {
            std::string bad = log;
            bad[at] = static_cast<char>(bad[at] ^ flip);
            std::size_t whole = 0;
            while (ends[whole] <= at) ++whole;
            const Recovered r = recover_exact(bad);
            CHECK_MSG(r.records.size() == whole, "byte " + std::to_string(at) + " is damaged, in record " + std::to_string(whole + 1) + ", but recover returned " + std::to_string(r.records.size()) + " records");
        }
    }
}

TEST("zeros and random bytes after the end") {
    std::string log;
    append_record(log, "good");
    CHECK_EQ(recover_exact(log + std::string(64, '\0')).records, (Records{"good"}));
    CHECK_EQ(recover_exact(log + std::string(64, '\xff')).records, (Records{"good"}));
    std::mt19937 rng(13);
    for (int i = 0; i < 2000; ++i) {
        std::string junk(rng() % 40, '\0');
        for (char& c : junk) c = static_cast<char>(rng());
        const Recovered r = recover_exact(log + junk);
        CHECK_EQ(r.records, (Records{"good"}));
        CHECK_EQ(r.valid_bytes, log.size());
    }
}
