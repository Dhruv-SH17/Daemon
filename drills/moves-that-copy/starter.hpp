#pragma once
#include <string>
#include <utility>
#include <vector>

class Note {
public:
    // TODO: find every hidden copy.
    explicit Note(std::string text) : text_(text) {}
    ~Note() {}
    Note(const Note&) = default;
    Note& operator=(const Note&) = default;
    Note(Note&& other) : text_(other.text_), tags_(other.tags_) {}

    void add_tag(std::string tag) { tags_.push_back(tag); }

    const std::string& text() const { return text_; }
    const std::vector<std::string>& tags() const { return tags_; }

private:
    std::string text_;
    std::vector<std::string> tags_;
};
