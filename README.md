# cpp_stm32f303_sand

C++17 sandbox for the **Nucleo-F303K8** (STM32F303K8T6). Mirrors the layout of
`cpp_esp32c6_sand`: a main firmware app, a portable `sand_math` component with
tests, host-side unit tests, and an on-target test runner.

## Layout

```
cpp_stm32f303_sand/
├── CMakeLists.txt            # top-level firmware build (cross)
├── setup.sh                  # build / flash / test wrapper
├── cmake/
│   ├── arm-none-eabi.cmake   # cross-toolchain (Cortex-M4F + hard FPU)
│   └── stm32cubef3.cmake     # CMSIS / HAL / LL targets from $STM32CUBEF3_DIR
├── linker/stm32f303k8.ld     # 64K flash, 12K SRAM, 4K CCM
├── firmware_config/stm32f3xx_hal_conf.h
├── main/main.cpp             # HAL blink on PB3 (LD3)
├── components/
│   ├── sand_math/            # portable C++ component (header + .cpp + test/)
│   └── i2c_scan/             # portable I2C bus scanner (HAL-free, host-tested)
├── third_party/
│   └── unity_lite/           # vendored Unity-style test framework (no heap)
├── host_test/                # runs sand_math tests with system g++
└── test_app/                 # runs sand_math tests on-target, prints over USART2
```

## Prerequisites

```sh
# Cross-compiler (required for firmware + test_app)
brew install --cask gcc-arm-embedded

# Already installed in your environment:
#   st-flash, st-info     (brew install stlink)
#   probe-rs              (cargo install probe-rs)

# STM32CubeF3 (HAL/CMSIS sources)
git clone https://github.com/STMicroelectronics/STM32CubeF3 ~/STM32CubeF3
export STM32CUBEF3_DIR=$HOME/STM32CubeF3
# add the export to ~/.zshrc to persist
```

## Build & flash

```sh
./setup.sh build           # build firmware
./setup.sh flash           # build + st-flash main firmware
./setup.sh clean           # wipe build/
./setup.sh monitor         # screen /dev/cu.usbmodem* 115200
```

## Tests

```sh
./setup.sh host-test       # build + run portable unit tests natively
./setup.sh target-test     # build + flash test_app + open serial monitor
```

On-target test results print over USART2 (PA2/PA15) → ST-Link VCP at 115200,
and pass/fail is signaled on LD3:

- Fast blink (100 ms) → all tests passed
- Slow blink (750 ms) → at least one failure

## Adding a component

```
components/<name>/
├── include/<name>.hpp
├── <name>.cpp
└── test/test_<name>.cpp
```

Then add it to `CMakeLists.txt`, `host_test/CMakeLists.txt`, and
`test_app/CMakeLists.txt` next to `sand_math`.

## Notes

- Clock tree: HSI 8 MHz, no PLL (keeps the sandbox simple). Bump to PLL
  72 MHz when you want real performance — `clock_init()` is the place.
- C++ flags include `-fno-exceptions -fno-rtti -fno-threadsafe-statics` to
  keep code size sane on a 64 KB part.
- `--specs=nano.specs --specs=nosys.specs` → newlib_nano without semihosting.
  `unity_lite` avoids the heap so this stays clean.
- USART2 on PA2/PA15 is the default VCP mapping per UM1956 (Nucleo-F303K8).
- `i2c_scan` is a portable scanner: the `scan_bus()` algorithm takes a probe
  callback so it unit-tests on the host with a fake bus, while `test_app` wires
  the probe to `HAL_I2C_IsDeviceReady`. The on-target demo uses **I2C1 on PB6
  (SCL) / PB7 (SDA)** at 100 kHz and prints an `i2cdetect`-style grid over
  USART2 after the unit tests. Change the pins/timing in `i2c_init()` in
  `test_app/main/test_app_main.cpp`; external ~4.7 kΩ pull-ups are recommended.
