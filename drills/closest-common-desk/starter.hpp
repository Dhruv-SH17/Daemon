#pragma once
struct Desk {
    int id;
    Desk* left = nullptr;
    Desk* right = nullptr;
};

inline const Desk* common_desk(const Desk* root, const Desk* a, const Desk* b) {
    (void)root, (void)a, (void)b;  // TODO
    return nullptr;
}
