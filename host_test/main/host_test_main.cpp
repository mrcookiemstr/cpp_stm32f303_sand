#include <cstdio>

#include "unity_lite.hpp"

int main() {
    std::printf("=== cpp_stm32f303_sand host tests ===\n");
    return ::unity_lite::run_all() == 0 ? 0 : 1;
}
