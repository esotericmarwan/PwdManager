#ifndef TESTUTIL_HPP
#define TESTUTIL_HPP

#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>

// Counts failed checks across the whole test executable.
inline int& failureCount() {
    static int count = 0;
    return count;
}

// Non-fatal check: reports the failing expression and keeps going,
// so one run shows every failure. Works in Debug and Release builds
// (unlike assert, which is compiled out under -DNDEBUG).
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            ++failureCount();                                          \
            std::cerr << __FILE__ << ":" << __LINE__                   \
                      << ": CHECK failed: " #cond "\n";                \
        }                                                              \
    } while (0)

// Passes only if `expr` throws an exception of type ExceptionType.
#define CHECK_THROWS(expr, ExceptionType)                              \
    do {                                                               \
        bool caught = false;                                           \
        try { expr; }                                                  \
        catch (const ExceptionType&) { caught = true; }                \
        catch (...) {}                                                 \
        if (!caught) {                                                 \
            ++failureCount();                                          \
            std::cerr << __FILE__ << ":" << __LINE__                   \
                      << ": expected " #ExceptionType " from: "        \
                      << #expr << "\n";                                \
        }                                                              \
    } while (0)

// Call as the last line of main(): return finish("SuiteName");
inline int finish(const char* suite) {
    if (failureCount() == 0) {
        std::cout << suite << ": all checks passed\n";
        return 0;
    }
    std::cerr << suite << ": " << failureCount() << " check(s) FAILED\n";
    return 1;
}

// Temp file path that is removed before and after the test.
struct TempFile {
    std::filesystem::path path;

    explicit TempFile(const std::string& name)
        : path(std::filesystem::temp_directory_path() / name) {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }

    ~TempFile() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }

    std::string str() const { return path.string(); }
};

#endif
