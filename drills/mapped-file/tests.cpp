#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

struct TempFile {
    std::string path;
    TempFile(std::string name, const std::string& text) : path(fs::absolute(name).string() + "." + std::to_string(::getpid())) {
        std::ofstream(path, std::ios::binary) << text;
    }
    ~TempFile() { fs::remove(path); }
};
static long open_fds() { return std::distance(fs::directory_iterator("/proc/self/fd"), fs::directory_iterator{}); }
static int times_mapped(const std::string& path) {
    std::ifstream maps("/proc/self/maps");
    int n = 0;
    for (std::string line; std::getline(maps, line);) n += line.ends_with(path);
    return n;
}

SAMPLE("the whole file, mapped") {
    TempFile t("ticks", "AAPL,101\nMSFT,202\n");
    MappedFile f(t.path);
    CHECK_EQ(f.bytes(), std::string_view("AAPL,101\nMSFT,202\n"));
    CHECK_MSG(times_mapped(t.path) == 1, "the file isn't mapped: bytes() must view the mapping, not a copy");
}

SAMPLE("a missing file throws ENOENT") {
    try {
        MappedFile f("no-such-file");
        CHECK_MSG(false, "expected std::system_error");
    } catch (const std::system_error& e) {
        CHECK_EQ(e.code().value(), ENOENT);
    }
}

TEST("an empty file") {
    TempFile t("empty", "");
    MappedFile f(t.path);
    CHECK_EQ(f.bytes().size(), 0u);
}

TEST("several pages, with a partial last one") {
    std::string text(100'001, ' ');
    for (std::size_t i = 0; i < text.size(); ++i) text[i] = static_cast<char>(i * 31);
    TempFile t("big", text);
    MappedFile f(t.path);
    CHECK(f.bytes() == text);
}

TEST("no descriptor stays open") {
    TempFile t("a", "x"), e("e", "");
    const long before = open_fds();
    MappedFile f(t.path), g(e.path);
    CHECK_EQ(open_fds(), before);
    CHECK_THROWS_AS(MappedFile("/proc/self"), std::system_error);  // a directory opens, but can't be mapped
    CHECK_EQ(open_fds(), before);
}

TEST("moves transfer the mapping, and everything is unmapped once") {
    TempFile a("a", "aaaa"), b("b", "bb");
    {
        MappedFile f(a.path);
        const char* where = f.bytes().data();
        MappedFile g(std::move(f));
        CHECK_EQ(f.bytes().size(), 0u);
        CHECK(g.bytes().data() == where);
        MappedFile h(b.path);
        h = std::move(g);
        CHECK_EQ(h.bytes(), std::string_view("aaaa"));
        CHECK_EQ(g.bytes().size(), 0u);
        CHECK_MSG(times_mapped(b.path) == 0, "move assignment leaked the old mapping");
        CHECK_EQ(times_mapped(a.path), 1);
        MappedFile& self = h;
        h = std::move(self);
        CHECK_EQ(times_mapped(a.path), h.bytes().empty() ? 0 : 1);
    }
    CHECK_EQ(times_mapped(a.path), 0);
}
