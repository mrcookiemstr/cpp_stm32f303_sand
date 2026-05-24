cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/../cmake/arm-none-eabi.cmake"
        CACHE FILEPATH "")
endif()

project(cpp_stm32f303_sand_test_app LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(SAND_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include(${SAND_ROOT}/cmake/stm32cubef3.cmake)

add_executable(cpp_stm32f303_sand_test_app.elf
    main/test_app_main.cpp
    ${SAND_ROOT}/components/sand_math/sand_math.cpp
    ${SAND_ROOT}/components/sand_math/test/test_sand_math.cpp
    ${SAND_ROOT}/components/i2c_scan/i2c_scan.cpp
    ${SAND_ROOT}/components/i2c_scan/test/test_i2c_scan.cpp
)
target_include_directories(cpp_stm32f303_sand_test_app.elf PRIVATE
    ${SAND_ROOT}/components/sand_math/include
    ${SAND_ROOT}/components/i2c_scan/include
    ${SAND_ROOT}/third_party/unity_lite
)
target_link_libraries(cpp_stm32f303_sand_test_app.elf PRIVATE
    stm32cubef3::hal
)
target_link_options(cpp_stm32f303_sand_test_app.elf PRIVATE
    "-T${SAND_ROOT}/linker/stm32f303k8.ld"
    "-Wl,-Map=${CMAKE_BINARY_DIR}/cpp_stm32f303_sand_test_app.map"
)

set(_ELF $<TARGET_FILE:cpp_stm32f303_sand_test_app.elf>)
add_custom_command(TARGET cpp_stm32f303_sand_test_app.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${_ELF} ${CMAKE_BINARY_DIR}/cpp_stm32f303_sand_test_app.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   ${_ELF} ${CMAKE_BINARY_DIR}/cpp_stm32f303_sand_test_app.hex
)
