#pragma once
#include <fstream>
#include <string>
#include <string_view>

inline void replace_file(const std::string& path, std::string_view contents) {
    // TODO: this empties the file first, and a crash then loses both versions
    std::ofstream(path, std::ios::binary) << contents;
}
