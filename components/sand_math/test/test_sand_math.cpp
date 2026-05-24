#include "unity_lite.hpp"

#include "sand_math.hpp"

TEST_CASE("Adder returns base + x", "[sand_math]") {
    sand::Adder a{10};
    TEST_ASSERT_EQUAL_INT32(15, a.add(5));
    TEST_ASSERT_EQUAL_INT32(10, a.add(0));
    TEST_ASSERT_EQUAL_INT32(-5, a.add(-15));
}

TEST_CASE("Adder preserves base", "[sand_math]") {
    sand::Adder a{42};
    TEST_ASSERT_EQUAL_INT32(42, a.base());
}

TEST_CASE("factorial of small numbers", "[sand_math]") {
    TEST_ASSERT_EQUAL_UINT32(1, sand::factorial(0));
    TEST_ASSERT_EQUAL_UINT32(1, sand::factorial(1));
    TEST_ASSERT_EQUAL_UINT32(2, sand::factorial(2));
    TEST_ASSERT_EQUAL_UINT32(120, sand::factorial(5));
    TEST_ASSERT_EQUAL_UINT32(3628800, sand::factorial(10));
}
