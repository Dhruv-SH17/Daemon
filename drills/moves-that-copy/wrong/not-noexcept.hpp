#pragma once
#include <string>
#include <utility>
#include <vector>

class Note {
public:
    explicit Note(std::string text) : text_(std::move(text)) {}

    Note(const Note&) = default;
    Note& operator=(const Note&) = default;
    Note(Note&& other) : text_(std::move(other.text_)), tags_(std::move(other.tags_)) {}
    Note& operator=(Note&& other) = default;

    void add_tag(std::string tag) { tags_.push_back(std::move(tag)); }

    const std::string& text() const { return text_; }
    const std::vector<std::string>& tags() const { return tags_; }

private:
    std::string text_;
    std::vector<std::string> tags_;
};
