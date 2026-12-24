#include "solution.hpp"
#include "harness.hpp"

static std::string text(const std::vector<IrqRise>& v) {
    std::string s;
    for (const auto& r : v) s += r.irq + "+" + std::to_string(r.rise) + "[" + r.description + "] ";
    return s;
}

static const char* kBefore =
    "           CPU0       CPU2\n"
    " 24:         10          5  PCI-MSI 1-edge  eth0-rx-0\n"
    "LOC:       1000       2000  Local timer interrupts\n"
    "ERR:          3\n";
static const char* kAfter =
    "           CPU0       CPU2\n"
    " 24:         90          6  PCI-MSI 1-edge  eth0-rx-0\n"
    "LOC:       1000       2250  Local timer interrupts\n"
    "ERR:          9\n";

SAMPLE("largest rise first, by CPU name and not by column") {
    CHECK_EQ(text(interrupts_on(kBefore, kAfter, 2)),
             std::string("LOC+250[Local timer interrupts] 24+1[PCI-MSI 1-edge  eth0-rx-0] "));
}

SAMPLE("rows that didn't change are left out") {
    CHECK_EQ(text(interrupts_on(kBefore, kAfter, 0)), std::string("24+80[PCI-MSI 1-edge  eth0-rx-0] "));
}

TEST("an offline CPU gives nothing") {
    CHECK_EQ(interrupts_on(kBefore, kAfter, 1).size(), 0u);
    CHECK_EQ(interrupts_on(kBefore, kAfter, 22).size(), 0u);
}

TEST("machine-wide totals are ignored, even with one CPU's worth missing") {
    CHECK_EQ(text(interrupts_on("  CPU0 CPU1\nERR: 1\nNMI: 0 0 Non-maskable\n", "  CPU0 CPU1\nERR: 5\nNMI: 1 0 Non-maskable\n", 0)),
             std::string("NMI+1[Non-maskable] "));
}

TEST("a new row starts from zero, and ties go by label") {
    CHECK_EQ(text(interrupts_on("CPU0\n9: 4 acpi\n", "CPU0\n9: 7 acpi\n10: 3 nvme0q1  \n100: 3\n", 0)),
             std::string("10+3[nvme0q1] 100+3[] 9+3[acpi] "));
}

TEST("counts above 32 bits, and a description that starts with a digit") {
    CHECK_EQ(text(interrupts_on("CPU0 CPU1\nLOC: 1 5000000000 2nd timer\n", "CPU0 CPU1\nLOC: 1 10000000001 2nd timer\n", 1)),
             std::string("LOC+5000000001[2nd timer] "));
}

TEST("CPU1 isn't CPU10") {
    CHECK_EQ(text(interrupts_on("CPU10 CPU1\nA: 0 0 x\n", "CPU10 CPU1\nA: 5 2 x\n", 1)), std::string("A+2[x] "));
}
