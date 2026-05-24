cmake_minimum_required(VERSION 3.20)
project(cpp_stm32f303_sand_host_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(SAND_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

add_executable(host_test
    main/host_test_main.cpp
    ${SAND_ROOT}/components/sand_math/sand_math.cpp
    ${SAND_ROOT}/components/sand_math/test/test_sand_math.cpp
    ${SAND_ROOT}/components/i2c_scan/i2c_scan.cpp
    ${SAND_ROOT}/components/i2c_scan/test/test_i2c_scan.cpp
    ${SAND_ROOT}/components/ssd1306/ssd1306.cpp
    ${SAND_ROOT}/components/ssd1306/test/test_ssd1306.cpp
)
target_include_directories(host_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${SAND_ROOT}/components/sand_math/include
    ${SAND_ROOT}/components/i2c_scan/include
    ${SAND_ROOT}/components/ssd1306/include
    ${SAND_ROOT}/third_party/unity_lite
)
# Warnings as errors by default; pass -DSAND_WERROR=OFF to unblock locally.
option(SAND_WERROR "Treat warnings as errors" ON)
set(SAND_WARNINGS -Wall -Wextra)
if(SAND_WERROR)
    list(APPEND SAND_WARNINGS -Werror)
endif()
target_compile_options(host_test PRIVATE ${SAND_WARNINGS})

enable_testing()
add_test(NAME unit_tests COMMAND host_test)
