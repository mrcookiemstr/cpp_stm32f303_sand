cmake_minimum_required(VERSION 3.20)

# Force the cross-toolchain when configuring at the top level. host_test/
# uses the system compiler instead.
if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi.cmake"
        CACHE FILEPATH "")
endif()

project(cpp_stm32f303_sand LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warnings for first-party targets only (never the vendored HAL/LL/CMSIS libs,
# which are added with SYSTEM includes in cmake/stm32cubef3.cmake). CI builds
# with -DSAND_WERROR=ON; pass -DSAND_WERROR=OFF locally to unblock on a new
# compiler that surfaces fresh warnings.
option(SAND_WERROR "Treat warnings as errors for first-party targets" ON)
set(SAND_WARNINGS -Wall -Wextra)
if(SAND_WERROR)
    list(APPEND SAND_WARNINGS -Werror)
endif()

include(cmake/stm32cubef3.cmake)

add_executable(cpp_stm32f303_sand.elf
    main/main.cpp
    components/sand_math/sand_math.cpp
    components/i2c_scan/i2c_scan.cpp
    components/ssd1306/ssd1306.cpp
)
target_include_directories(cpp_stm32f303_sand.elf PRIVATE
    components/sand_math/include
    components/i2c_scan/include
    components/ssd1306/include
)
target_link_libraries(cpp_stm32f303_sand.elf PRIVATE
    stm32cubef3::hal
    stm32cubef3::ll
)
target_compile_options(cpp_stm32f303_sand.elf PRIVATE ${SAND_WARNINGS})
target_link_options(cpp_stm32f303_sand.elf PRIVATE
    "-T${CMAKE_CURRENT_SOURCE_DIR}/linker/stm32f303k8.ld"
    "-Wl,-Map=${CMAKE_BINARY_DIR}/cpp_stm32f303_sand.map"
)

set(_ELF $<TARGET_FILE:cpp_stm32f303_sand.elf>)
add_custom_command(TARGET cpp_stm32f303_sand.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${_ELF} ${CMAKE_BINARY_DIR}/cpp_stm32f303_sand.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   ${_ELF} ${CMAKE_BINARY_DIR}/cpp_stm32f303_sand.hex
)
