#pragma once
#include <string>
#include <utility>
#include <vector>

class Note {
public:
    explicit Note(std::string text) : text_(std::move(text)) {}

    // No destructor, copies or moves declared: the compiler's versions are right, and noexcept.

    void add_tag(std::string tag) { tags_.push_back(std::move(tag)); }

    const std::string& text() const { return text_; }
    const std::vector<std::string>& tags() const { return tags_; }

private:
    std::string text_;
    std::vector<std::string> tags_;
};
