cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/../../cmake/arm-none-eabi.cmake"
        CACHE FILEPATH "")
endif()

project(freertos_ex01_basic_tasks LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(SAND_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
include(${SAND_ROOT}/cmake/stm32cubef3.cmake)

# FreeRTOS kernel ships inside the STM32CubeF3 package (same source as the HAL).
set(FREERTOS_DIR "${STM32CUBEF3_DIR}/Middlewares/Third_Party/FreeRTOS/Source")
if(NOT EXISTS "${FREERTOS_DIR}/tasks.c")
    message(FATAL_ERROR
        "FreeRTOS sources not found under ${FREERTOS_DIR}. "
        "Expected them inside the STM32CubeF3 checkout.")
endif()

set(FREERTOS_PORT_DIR "${FREERTOS_DIR}/portable/GCC/ARM_CM4F")

add_executable(freertos_ex01.elf
    src/main.cpp
    # FreeRTOS kernel (minimal subset)
    ${FREERTOS_DIR}/list.c
    ${FREERTOS_DIR}/queue.c
    ${FREERTOS_DIR}/tasks.c
    ${FREERTOS_PORT_DIR}/port.c
    ${FREERTOS_DIR}/portable/MemMang/heap_4.c
)

target_include_directories(freertos_ex01.elf PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc      # FreeRTOSConfig.h
    ${FREERTOS_DIR}/include
    ${FREERTOS_PORT_DIR}                 # portmacro.h
)

target_link_libraries(freertos_ex01.elf PRIVATE
    stm32cubef3::hal
)

target_link_options(freertos_ex01.elf PRIVATE
    "-T${SAND_ROOT}/linker/stm32f303k8.ld"
    "-Wl,-Map=${CMAKE_BINARY_DIR}/freertos_ex01.map"
)

set(_ELF $<TARGET_FILE:freertos_ex01.elf>)
add_custom_command(TARGET freertos_ex01.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${_ELF} ${CMAKE_BINARY_DIR}/freertos_ex01.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex   ${_ELF} ${CMAKE_BINARY_DIR}/freertos_ex01.hex
)
