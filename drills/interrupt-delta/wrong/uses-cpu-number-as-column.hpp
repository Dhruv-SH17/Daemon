#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

struct IrqRise {
    std::string irq;
    std::uint64_t rise;
    std::string description;
};

namespace irq_detail {
struct Row {
    std::uint64_t count = 0;
    std::string description;
};

inline std::map<std::string, Row> parse(std::string_view text, int cpu) {
    std::map<std::string, Row> rows;
    std::istringstream in{std::string(text)};
    std::string line;
    std::getline(in, line);
    std::istringstream header(line);
    std::size_t columns = 0, wanted = 0;
    bool found = false;
    for (std::string name; header >> name; ++columns) {
        if (name == "CPU" + std::to_string(cpu)) {
            wanted = columns;
            found = true;
        }
    }
    wanted = static_cast<std::size_t>(cpu);
    found = wanted < columns;
    if (!found) return rows;

    while (std::getline(in, line)) {
        const std::size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        const std::size_t start = line.find_first_not_of(' ');
        Row row;
        std::size_t pos = colon + 1, seen = 0;
        for (; seen < columns; ++seen) {
            while (pos < line.size() && line[pos] == ' ') ++pos;
            if (pos == line.size() || !std::isdigit(static_cast<unsigned char>(line[pos]))) break;
            std::uint64_t n = 0;
            while (pos < line.size() && std::isdigit(static_cast<unsigned char>(line[pos]))) n = n * 10 + static_cast<std::uint64_t>(line[pos++] - '0');
            if (seen == wanted) row.count = n;
        }
        if (seen < columns) continue;  // a total for the machine, such as ERR
        const std::size_t first = line.find_first_not_of(' ', pos);
        if (first != std::string::npos) row.description = line.substr(first, line.find_last_not_of(' ') - first + 1);
        rows[line.substr(start, colon - start)] = std::move(row);
    }
    return rows;
}
}  // namespace irq_detail

inline std::vector<IrqRise> interrupts_on(std::string_view before, std::string_view after, int cpu) {
    const auto old = irq_detail::parse(before, cpu);
    std::vector<IrqRise> out;
    for (auto& [irq, row] : irq_detail::parse(after, cpu)) {
        const auto it = old.find(irq);
        const std::uint64_t was = it == old.end() ? 0 : it->second.count;
        if (row.count > was) out.push_back({irq, row.count - was, row.description});
    }
    // The map is already in label order, so a stable sort settles ties.
    std::stable_sort(out.begin(), out.end(), [](const IrqRise& a, const IrqRise& b) { return a.rise > b.rise; });
    return out;
}
