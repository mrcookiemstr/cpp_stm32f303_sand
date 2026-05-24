#pragma once

// i2c_scan — portable, HAL-free I2C bus scanner.
//
// The scan algorithm knows nothing about STM32 or the HAL. It walks the 7-bit
// address space and asks a caller-supplied probe callback whether each address
// responds. This keeps the logic unit-testable on the host (inject a fake bus)
// while the firmware wires the probe to HAL_I2C_IsDeviceReady. See
// components/i2c_scan/test/test_i2c_scan.cpp for the host tests and
// test_app/main/test_app_main.cpp for the on-target probe + live scan.

#include <cstddef>
#include <cstdint>

namespace sand {

// Outcome of probing a single 7-bit address.
enum class ProbeResult : uint8_t {
    kAck,    // a device acknowledged its address
    kNack,   // nothing answered (address is free)
    kError,  // bus error / arbitration loss / timeout
};

// Probe one 7-bit address. `ctx` is the caller's opaque bus handle (e.g. an
// I2C_HandleTypeDef*). A plain function pointer keeps this free of heap/STL,
// matching the project's -fno-exceptions/-fno-rtti embedded constraints.
using ProbeFn = ProbeResult (*)(void* ctx, uint8_t addr7);

// The I2C spec reserves 0x00-0x07 and 0x78-0x7F, so a conventional scan only
// covers 0x08..0x77 (the same range `i2cdetect` walks by default).
inline constexpr uint8_t kFirstAddr = 0x08;
inline constexpr uint8_t kLastAddr = 0x77;

struct ScanReport {
    uint8_t found;     // devices that ACKed and were stored in out[]
    uint8_t errors;    // addresses that returned ProbeResult::kError
    bool overflow;     // true if more devices ACKed than `cap` could hold
};

// Scans [first, last] inclusive, probing each address once. ACKing addresses
// are written to out[0 .. min(found, cap)) in ascending order. The return value
// reports the totals: `found` is how many were stored (<= cap), `overflow` is
// set if there were more ACKs than `cap`, and `errors` counts kError results.
// If `probe` is null or `first > last`, nothing is scanned. If `out` is null,
// the scan still runs, but capacity is treated as zero.
ScanReport scan_bus(ProbeFn probe, void* ctx, uint8_t* out, std::size_t cap,
                    uint8_t first = kFirstAddr, uint8_t last = kLastAddr);

}  // namespace sand
