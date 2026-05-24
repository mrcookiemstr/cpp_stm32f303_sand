#include "i2c_scan.hpp"

namespace sand {

ScanReport scan_bus(ProbeFn probe, void* ctx, uint8_t* out, std::size_t cap,
                    uint8_t first, uint8_t last) {
    ScanReport report{};

    if (probe == nullptr || first > last) {
        return report;
    }

    const std::size_t effective_cap = (out == nullptr) ? 0 : cap;

    // Use a 16-bit counter so `last == 0xFF` cannot wrap a uint8_t and spin
    // forever; the comparison stays well-defined for the whole 7-bit range.
    for (uint16_t addr = first; addr <= last; ++addr) {
        switch (probe(ctx, static_cast<uint8_t>(addr))) {
            case ProbeResult::kAck:
                if (report.found < effective_cap) {
                    out[report.found] = static_cast<uint8_t>(addr);
                    ++report.found;
                } else {
                    report.overflow = true;
                }
                break;
            case ProbeResult::kError:
                if (report.errors < 0xFF) {
                    ++report.errors;
                }
                break;
            case ProbeResult::kNack:
                break;
        }
    }

    return report;
}

}  // namespace sand
