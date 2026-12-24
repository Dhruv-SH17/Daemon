#pragma once
#include <cstring>

// Find the bugs. Press Run and read what AddressSanitizer says.
class SymbolTable {
public:
    ~SymbolTable() { delete names_; }

    int add(const char* name) {
        int id = find(name);
        if (id >= 0) return id;
        if (count_ == capacity_) grow();
        names_[count_] = new char[std::strlen(name)];
        std::strcpy(names_[count_], name);
        return count_++;
    }

    const char* name(int id) const {
        if (id < 0 || id > count_) return nullptr;
        return names_[id];
    }

    int find(const char* name) const {
        for (int i = 0; i <= count_; ++i) {
            if (names_ && names_[i] && std::strcmp(names_[i], name) == 0) return i;
        }
        return -1;
    }

    int size() const { return count_; }

private:
    void grow() {
        int bigger = capacity_ == 0 ? 2 : capacity_ * 2;
        char** names = new char*[bigger]();
        for (int i = 0; i < count_; ++i) names[i] = names_[i];
        delete names_;
        names_ = names;
        capacity_ = bigger;
    }

    char** names_ = nullptr;
    int count_ = 0;
    int capacity_ = 0;
};
