// st_test.h - tiny dependency-free test framework for the native harness.
// (Macros are fine here: this directory is never compiled inside Unreal.)
//
//   ST_TEST(math_lerp) { ST_EXPECT(st::lerp(0.0f, 2.0f, 0.5f) == 1.0f); }
//   ST_EXPECT_NEAR(a, b, eps); ST_EXPECT_EQ(a, b); ST_EXPECT_STR(a, b);
// Run: test binary [filter-substring]. Exit code = number of failed tests (capped at 125).
#pragma once

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

namespace st_test {

using TestFn = void (*)();

struct TestCase {
    const char* name;
    const char* file;
    int line;
    TestFn fn;
    TestCase* next;
};

inline TestCase*& registry() {
    static TestCase* head = nullptr;
    return head;
}

inline int& current_failures() {
    static int n = 0;
    return n;
}

struct Registrar {
    TestCase tc;
    Registrar(const char* name, const char* file, int line, TestFn fn) : tc{name, file, line, fn, nullptr} {
        tc.next = registry();
        registry() = &tc;
    }
};

inline void fail(const char* file, int line, const std::string& what) {
    ++current_failures();
    std::fprintf(stderr, "  FAIL %s:%d: %s\n", file, line, what.c_str());
}

inline std::string num(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.9g", v);
    return buf;
}

inline int run_all(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    // Reverse the registration list so tests run in file order.
    TestCase* rev = nullptr;
    for (TestCase* t = registry(); t != nullptr;) {
        TestCase* n = t->next;
        t->next = rev;
        rev = t;
        t = n;
    }
    int run = 0;
    int failed = 0;
    for (TestCase* t = rev; t != nullptr; t = t->next) {
        if (filter != nullptr && std::strstr(t->name, filter) == nullptr) continue;
        current_failures() = 0;
        t->fn();
        ++run;
        if (current_failures() > 0) {
            ++failed;
            std::fprintf(stderr, "FAILED %s (%s:%d)\n", t->name, t->file, t->line);
        }
    }
    std::fprintf(stderr, "%d tests, %d failed\n", run, failed);
    return failed > 125 ? 125 : failed;
}

}  // namespace st_test

#define ST_TEST(name)                                                                       \
    static void st_test_fn_##name();                                                        \
    static ::st_test::Registrar st_test_reg_##name(#name, __FILE__, __LINE__, &st_test_fn_##name); \
    static void st_test_fn_##name()

#define ST_EXPECT(cond)                                                    \
    do {                                                                   \
        if (!(cond)) ::st_test::fail(__FILE__, __LINE__, "expected " #cond); \
    } while (0)

#define ST_EXPECT_EQ(a, b)                                                                       \
    do {                                                                                         \
        if (!((a) == (b))) ::st_test::fail(__FILE__, __LINE__, "expected " #a " == " #b);       \
    } while (0)

#define ST_EXPECT_NEAR(a, b, eps)                                                                          \
    do {                                                                                                   \
        const double st_a_ = static_cast<double>(a);                                                       \
        const double st_b_ = static_cast<double>(b);                                                       \
        if (!(std::fabs(st_a_ - st_b_) <= static_cast<double>(eps)))                                       \
            ::st_test::fail(__FILE__, __LINE__,                                                            \
                            std::string(#a " ~= " #b ": ") + ::st_test::num(st_a_) + " vs " + ::st_test::num(st_b_)); \
    } while (0)

#define ST_EXPECT_STR(a, b)                                                                                  \
    do {                                                                                                     \
        const std::string st_sa_(a);                                                                         \
        const std::string st_sb_(b);                                                                         \
        if (st_sa_ != st_sb_)                                                                                \
            ::st_test::fail(__FILE__, __LINE__, std::string(#a " == " #b ": \"") + st_sa_ + "\" vs \"" + st_sb_ + "\""); \
    } while (0)
