# Locates STM32CubeF3 via STM32CUBEF3_DIR and exposes:
#   stm32cubef3::cmsis_device   CMSIS headers + startup + system_stm32f3xx.c
#   stm32cubef3::hal            HAL drivers (subset enabled via stm32f3xx_hal_conf.h)
#   stm32cubef3::ll             LL drivers (subset)

if(NOT DEFINED STM32CUBEF3_DIR AND DEFINED ENV{STM32CUBEF3_DIR})
    set(STM32CUBEF3_DIR $ENV{STM32CUBEF3_DIR} CACHE PATH "Path to STM32CubeF3 root")
endif()

if(NOT STM32CUBEF3_DIR OR NOT EXISTS "${STM32CUBEF3_DIR}/Drivers/CMSIS/Device/ST/STM32F3xx")
    message(FATAL_ERROR
        "STM32CubeF3 not found. Set STM32CUBEF3_DIR to a checkout of STM32CubeF3.\n"
        "  git clone https://github.com/STMicroelectronics/STM32CubeF3 ~/STM32CubeF3\n"
        "  export STM32CUBEF3_DIR=$HOME/STM32CubeF3")
endif()

# The HAL/CMSIS sources live in git submodules. A plain `git clone` leaves these
# dirs present but empty, which otherwise fails later with a cryptic
# "Cannot find source file" — check for a real source file instead.
if(NOT EXISTS "${STM32CUBEF3_DIR}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal.c")
    message(FATAL_ERROR
        "STM32CubeF3 submodules are not initialized (HAL/CMSIS sources missing).\n"
        "  git -C \"${STM32CUBEF3_DIR}\" submodule update --init --depth 1 -- \\\n"
        "    Drivers/CMSIS/Device/ST/STM32F3xx Drivers/STM32F3xx_HAL_Driver")
endif()

set(CUBE_DEV  "${STM32CUBEF3_DIR}/Drivers/CMSIS/Device/ST/STM32F3xx")
set(CUBE_CORE "${STM32CUBEF3_DIR}/Drivers/CMSIS")
set(CUBE_HAL  "${STM32CUBEF3_DIR}/Drivers/STM32F3xx_HAL_Driver")

# Resolve project root regardless of which subproject included us.
get_filename_component(_SAND_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# ---- CMSIS device + startup -------------------------------------------------
add_library(stm32cubef3_cmsis_device STATIC
    "${CUBE_DEV}/Source/Templates/gcc/startup_stm32f303x8.s"
    "${CUBE_DEV}/Source/Templates/system_stm32f3xx.c"
)
target_include_directories(stm32cubef3_cmsis_device SYSTEM PUBLIC
    "${CUBE_DEV}/Include"
    "${CUBE_CORE}/Include"
    "${_SAND_ROOT}/firmware_config"
    # USE_HAL_DRIVER makes stm32f3xx.h pull in stm32f3xx_hal.h, so even the
    # CMSIS device TUs (system_stm32f3xx.c) need the HAL headers on their path.
    "${CUBE_HAL}/Inc"
)
target_compile_definitions(stm32cubef3_cmsis_device PUBLIC
    STM32F303x8
    USE_HAL_DRIVER
    USE_FULL_LL_DRIVER
)
add_library(stm32cubef3::cmsis_device ALIAS stm32cubef3_cmsis_device)

# ---- HAL --------------------------------------------------------------------
set(_HAL_SRC
    stm32f3xx_hal.c
    stm32f3xx_hal_cortex.c
    stm32f3xx_hal_dma.c
    stm32f3xx_hal_exti.c
    stm32f3xx_hal_flash.c
    stm32f3xx_hal_flash_ex.c
    stm32f3xx_hal_gpio.c
    stm32f3xx_hal_i2c.c
    stm32f3xx_hal_i2c_ex.c
    stm32f3xx_hal_pwr.c
    stm32f3xx_hal_pwr_ex.c
    stm32f3xx_hal_rcc.c
    stm32f3xx_hal_rcc_ex.c
    stm32f3xx_hal_uart.c
    stm32f3xx_hal_uart_ex.c
)
list(TRANSFORM _HAL_SRC PREPEND "${CUBE_HAL}/Src/")
add_library(stm32cubef3_hal STATIC ${_HAL_SRC})
target_include_directories(stm32cubef3_hal SYSTEM PUBLIC "${CUBE_HAL}/Inc")
target_link_libraries(stm32cubef3_hal PUBLIC stm32cubef3::cmsis_device)
add_library(stm32cubef3::hal ALIAS stm32cubef3_hal)

# ---- LL ---------------------------------------------------------------------
set(_LL_SRC
    stm32f3xx_ll_gpio.c
    stm32f3xx_ll_rcc.c
    stm32f3xx_ll_utils.c
    stm32f3xx_ll_usart.c
)
list(TRANSFORM _LL_SRC PREPEND "${CUBE_HAL}/Src/")
add_library(stm32cubef3_ll STATIC ${_LL_SRC})
target_include_directories(stm32cubef3_ll SYSTEM PUBLIC "${CUBE_HAL}/Inc")
target_link_libraries(stm32cubef3_ll PUBLIC stm32cubef3::cmsis_device)
add_library(stm32cubef3::ll ALIAS stm32cubef3_ll)
