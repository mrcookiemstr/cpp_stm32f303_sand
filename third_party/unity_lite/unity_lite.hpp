// unity_lite — single-header, Unity-flavored test framework. No heap, no STL.
// Mirrors the subset of ThrowTheSwitch's Unity API that the ESP32 sibling
// project uses: TEST_CASE(name, tags) plus TEST_ASSERT_* macros.
#pragma once

#include <cstdint>
#include <cstdio>

namespace unity_lite {

struct TestCase {
    const char* name;
    const char* tags;
    void (*fn)();
};

inline constexpr unsigned kMaxTests = 256;

inline TestCase* slots() {
    static TestCase s[kMaxTests] = {};
    return s;
}

inline unsigned& count() {
    static unsigned n = 0;
    return n;
}

inline bool& current_failed() {
    static bool f = false;
    return f;
}

inline void report_fail(const char* expr, const char* file, int line) {
    std::printf("  FAIL %s:%d  %s\n", file, line, expr);
    current_failed() = true;
}

inline int run_all() {
    unsigned passed = 0;
    unsigned failed = 0;
    std::printf("Running %u test(s)\n", count());
    for (unsigned i = 0; i < count(); ++i) {
        TestCase& tc = slots()[i];
        current_failed() = false;
        std::printf("[ RUN  ] %s %s\n", tc.tags, tc.name);
        tc.fn();
        if (current_failed()) {
            ++failed;
            std::printf("[ FAIL ] %s\n", tc.name);
        } else {
            ++passed;
            std::printf("[  OK  ] %s\n", tc.name);
        }
    }
    std::printf("=== %u passed, %u failed ===\n", passed, failed);
    return static_cast<int>(failed);
}

struct Registrar {
    Registrar(const char* name, const char* tags, void (*fn)()) {
        if (count() < kMaxTests) {
            slots()[count()] = TestCase{name, tags, fn};
            ++count();
        }
    }
};

}  // namespace unity_lite

#define UL_CAT2(a, b) a##b
#define UL_CAT(a, b) UL_CAT2(a, b)
#define UL_UNIQ(stem) UL_CAT(stem, __LINE__)

#define TEST_CASE(NAME, TAGS)                                                 \
    static void UL_UNIQ(ul_fn_)();                                            \
    static ::unity_lite::Registrar UL_UNIQ(ul_reg_){NAME, TAGS,               \
                                                    &UL_UNIQ(ul_fn_)};        \
    static void UL_UNIQ(ul_fn_)()

#define TEST_ASSERT_TRUE(x)                                                   \
    do {                                                                      \
        if (!(x)) ::unity_lite::report_fail(#x, __FILE__, __LINE__);          \
    } while (0)

#define TEST_ASSERT_FALSE(x)                                                  \
    do {                                                                      \
        if (x) ::unity_lite::report_fail("!(" #x ")", __FILE__, __LINE__);    \
    } while (0)

#define TEST_ASSERT_EQUAL_INT32(expected, actual)                             \
    do {                                                                      \
        int32_t _e = static_cast<int32_t>(expected);                          \
        int32_t _a = static_cast<int32_t>(actual);                            \
        if (_e != _a)                                                         \
            ::unity_lite::report_fail(#actual " == " #expected, __FILE__,     \
                                      __LINE__);                              \
    } while (0)

#define TEST_ASSERT_EQUAL_UINT32(expected, actual)                            \
    do {                                                                      \
        uint32_t _e = static_cast<uint32_t>(expected);                        \
        uint32_t _a = static_cast<uint32_t>(actual);                          \
        if (_e != _a)                                                         \
            ::unity_lite::report_fail(#actual " == " #expected, __FILE__,     \
                                      __LINE__);                              \
    } while (0)
