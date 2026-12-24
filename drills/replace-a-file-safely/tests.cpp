#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sys/stat.h>
#include <sys/syscall.h>

namespace fs = std::filesystem;

// Replaces fsync, fdatasync and rename, to record the order of calls and to imitate failures.
static std::string g_log;      // F: file synced, R: renamed, D: directory synced
static std::string g_target;   // the path being replaced
static std::string g_old;      // what it must still hold just before the rename
static std::string g_new;
static int g_sync_error = 0, g_rename_error = 0;

static std::string slurp(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
static int on_sync(int fd, long number) {
    struct stat st {};
    ::fstat(fd, &st);
    const bool dir = S_ISDIR(st.st_mode);
    if (!dir) CHECK_MSG(st.st_size == static_cast<off_t>(g_new.size()), "the file was synced before all of it was written");
    if (!dir && g_sync_error) return errno = g_sync_error, -1;
    g_log += dir ? 'D' : 'F';
    return static_cast<int>(::syscall(number, fd));
}
extern "C" int fsync(int fd) { return on_sync(fd, SYS_fsync); }
extern "C" int fdatasync(int fd) { return on_sync(fd, SYS_fdatasync); }
extern "C" int rename(const char* from, const char* to) noexcept {
    CHECK_EQ(fs::absolute(from).lexically_normal().parent_path().string(), fs::absolute(to).lexically_normal().parent_path().string());
    CHECK_EQ(slurp(g_target), g_old);
    CHECK_MSG(slurp(from) == g_new, "the temporary file isn't complete at the time of the rename");
    if (g_rename_error) return errno = g_rename_error, -1;
    g_log += 'R';
    return static_cast<int>(::syscall(SYS_rename, from, to));
}

struct TempDir {
    std::string path;
    TempDir() {
        char name[] = "./dir.XXXXXX";
        path = fs::absolute(::mkdtemp(name)).lexically_normal().string();
    }
    ~TempDir() { fs::remove_all(path); }
    long files() const { return std::distance(fs::directory_iterator(path), fs::directory_iterator{}); }
};
static void replace(const std::string& path, const std::string& old, const std::string& text) {
    g_target = path, g_old = old, g_new = text;
    g_log.clear();
    replace_file(path, text);
}
static int error_from(const std::string& path, const std::string& old, const std::string& text) {
    try {
        replace(path, old, text);
    } catch (const std::system_error& e) {
        return e.code().value();
    }
    return 0;
}

SAMPLE("creates, then replaces") {
    TempDir d;
    const std::string p = d.path + "/positions.txt";
    replace(p, "", "AAPL 100\n");
    CHECK_EQ(slurp(p), std::string("AAPL 100\n"));
    replace(p, "AAPL 100\n", "AAPL 5\n");
    CHECK_EQ(slurp(p), std::string("AAPL 5\n"));
    CHECK_EQ(d.files(), 1L);
}

TEST("sync the file, rename, sync the directory") {
    TempDir d;
    replace(d.path + "/f", "", "data");
    CHECK_EQ(g_log, std::string("FRD"));
}

TEST("a path without a directory") {
    TempDir d;
    fs::current_path(d.path);
    replace("state.json", "", "{}");
    CHECK_EQ(slurp(d.path + "/state.json"), std::string("{}"));
    CHECK_EQ(g_log, std::string("FRD"));
}

TEST("empty and large contents") {
    TempDir d;
    const std::string big(3'000'000, 'z');
    replace(d.path + "/f", "", big);
    CHECK(slurp(d.path + "/f") == big);
    replace(d.path + "/f", big, "");
    CHECK_EQ(fs::file_size(d.path + "/f"), 0u);
}

TEST("a failed sync keeps the old file and cleans up") {
    TempDir d;
    const std::string p = d.path + "/f";
    replace(p, "", "old");
    g_sync_error = EIO;
    CHECK_EQ(error_from(p, "old", "new"), EIO);
    CHECK_EQ(slurp(p), std::string("old"));
    CHECK_EQ(d.files(), 1L);
}

TEST("a failed rename keeps the old file and cleans up") {
    TempDir d;
    const std::string p = d.path + "/f";
    replace(p, "", "old");
    g_rename_error = EACCES;
    CHECK_EQ(error_from(p, "old", "new"), EACCES);
    CHECK_EQ(slurp(p), std::string("old"));
    CHECK_EQ(d.files(), 1L);
}

TEST("a missing directory is reported, and no descriptor leaks") {
    TempDir d;
    const auto fds = [] { return std::distance(fs::directory_iterator("/proc/self/fd"), fs::directory_iterator{}); };
    const auto before = fds();
    CHECK_EQ(error_from(d.path + "/nowhere/f", "", "x"), ENOENT);
    g_sync_error = EIO;
    CHECK_EQ(error_from(d.path + "/f", "", "x"), EIO);
    g_sync_error = 0;
    replace(d.path + "/f", "", "x");
    CHECK_EQ(fds(), before);
}
