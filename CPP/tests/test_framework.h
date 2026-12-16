#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H
// При наличии GoogleTest используется настоящий фреймворк.
// Автономный режим — минимальный runner для окружений без GoogleTest.
#ifdef USE_GTEST
#include <gtest/gtest.h>
#else
#include <vector>
#include <string>
#include <stdexcept>
#include <iostream>

namespace localtest {
using Function = void(*)();
struct Test { std::string name; Function function; };
inline std::vector<Test>& tests() {
    static std::vector<Test> all;
    return all;
}
struct Register {
    Register(const char* name, Function fn) { tests().push_back({name, fn}); }
};
inline void expect(bool ok, const char* text, const char* file, int line) {
    if (!ok) throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + text);
}
inline int run() {
    unsigned passed = 0;
    for (const Test& t : tests()) {
        try {
            t.function();
            std::cout << "[OK] " << t.name << '\n';
            ++passed;
        } catch (const std::exception& e) {
            std::cerr << "[FAIL] " << t.name << ": " << e.what() << '\n';
        } catch (...) {
            std::cerr << "[FAIL] " << t.name << ": unknown exception\n";
        }
    }
    std::cout << "Tests passed: " << passed << "/" << tests().size() << '\n';
    return passed == tests().size() ? 0 : 1;
}
}
#define TEST(suite, name) \
    static void suite##_##name(); \
    static localtest::Register reg_##suite##_##name(#suite "." #name, suite##_##name); \
    static void suite##_##name()
#define EXPECT_TRUE(expr) localtest::expect(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define EXPECT_FALSE(expr) EXPECT_TRUE(!(expr))
#define EXPECT_EQ(a,b) EXPECT_TRUE((a) == (b))
#define EXPECT_THROW(statement, exception_type) do { \
    bool caught = false; \
    try { statement; } catch (const exception_type&) { caught = true; } \
    EXPECT_TRUE(caught); \
} while (false)
#endif
#endif
