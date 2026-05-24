#include "i2c_scan.hpp"
#include "unity_lite.hpp"

namespace {

// A simulated I2C bus. Holds the set of addresses that "answer", records which
// addresses got probed (so we can assert the scan respects the address range),
// and can be told to fault one address to exercise the error path.
struct FakeBus {
    const uint8_t* present = nullptr;  // addresses that ACK
    std::size_t present_n  = 0;
    uint8_t error_addr     = 0xFF;  // address that returns kError (0xFF = none)

    // Recording.
    uint16_t probes    = 0;
    uint8_t min_probed = 0xFF;
    uint8_t max_probed = 0x00;
};

sand::ProbeResult fake_probe(void* ctx, uint8_t addr) {
    auto* bus = static_cast<FakeBus*>(ctx);
    ++bus->probes;
    if (addr < bus->min_probed) bus->min_probed = addr;
    if (addr > bus->max_probed) bus->max_probed = addr;

    if (addr == bus->error_addr) return sand::ProbeResult::kError;
    for (std::size_t i = 0; i < bus->present_n; ++i) {
        if (bus->present[i] == addr) return sand::ProbeResult::kAck;
    }
    return sand::ProbeResult::kNack;
}

}  // namespace

TEST_CASE("empty bus finds nothing", "[i2c_scan]") {
    FakeBus bus{};
    uint8_t out[16];
    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, out, 16);
    TEST_ASSERT_EQUAL_UINT32(0, r.found);
    TEST_ASSERT_EQUAL_UINT32(0, r.errors);
    TEST_ASSERT_FALSE(r.overflow);
}

TEST_CASE("finds present devices in ascending order", "[i2c_scan]") {
    const uint8_t present[] = {0x68, 0x3C};  // intentionally out of order
    FakeBus bus{};
    bus.present   = present;
    bus.present_n = 2;

    uint8_t out[16];
    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, out, 16);
    TEST_ASSERT_EQUAL_UINT32(2, r.found);
    TEST_ASSERT_EQUAL_UINT32(0x3C, out[0]);
    TEST_ASSERT_EQUAL_UINT32(0x68, out[1]);
    TEST_ASSERT_FALSE(r.overflow);
}

TEST_CASE("scan stays within the reserved-address range", "[i2c_scan]") {
    FakeBus bus{};
    uint8_t out[16];
    sand::scan_bus(fake_probe, &bus, out, 16);
    // 0x08..0x77 inclusive = 112 addresses; reserved ranges never touched.
    TEST_ASSERT_EQUAL_UINT32(112, bus.probes);
    TEST_ASSERT_TRUE(bus.min_probed >= sand::kFirstAddr);
    TEST_ASSERT_TRUE(bus.max_probed <= sand::kLastAddr);
}

TEST_CASE("devices beyond capacity set overflow", "[i2c_scan]") {
    const uint8_t present[] = {0x10, 0x20, 0x30, 0x40, 0x50};
    FakeBus bus{};
    bus.present   = present;
    bus.present_n = 5;

    uint8_t out[2];
    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, out, 2);
    TEST_ASSERT_EQUAL_UINT32(2, r.found);  // only `cap` stored
    TEST_ASSERT_TRUE(r.overflow);
    TEST_ASSERT_EQUAL_UINT32(0x10, out[0]);
    TEST_ASSERT_EQUAL_UINT32(0x20, out[1]);
}

TEST_CASE("bus errors are counted, not stored as devices", "[i2c_scan]") {
    const uint8_t present[] = {0x3C};
    FakeBus bus{};
    bus.present    = present;
    bus.present_n  = 1;
    bus.error_addr = 0x50;

    uint8_t out[16];
    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, out, 16);
    TEST_ASSERT_EQUAL_UINT32(1, r.found);
    TEST_ASSERT_EQUAL_UINT32(0x3C, out[0]);
    TEST_ASSERT_EQUAL_UINT32(1, r.errors);
}

TEST_CASE("custom range probes only the requested window", "[i2c_scan]") {
    const uint8_t present[] = {0x20, 0x40};
    FakeBus bus{};
    bus.present   = present;
    bus.present_n = 2;

    uint8_t out[16];
    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, out, 16, 0x20, 0x2F);
    TEST_ASSERT_EQUAL_UINT32(16, bus.probes);  // 0x20..0x2F inclusive
    TEST_ASSERT_EQUAL_UINT32(1, r.found);      // 0x40 is outside the window
    TEST_ASSERT_EQUAL_UINT32(0x20, out[0]);
}

TEST_CASE("null probe returns an empty report", "[i2c_scan]") {
    uint8_t out[4];
    sand::ScanReport r = sand::scan_bus(nullptr, nullptr, out, 4);
    TEST_ASSERT_EQUAL_UINT32(0, r.found);
    TEST_ASSERT_EQUAL_UINT32(0, r.errors);
    TEST_ASSERT_FALSE(r.overflow);
}

TEST_CASE("reversed range returns an empty report", "[i2c_scan]") {
    FakeBus bus{};
    uint8_t out[4];
    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, out, 4, 0x30, 0x20);
    TEST_ASSERT_EQUAL_UINT32(0, bus.probes);
    TEST_ASSERT_EQUAL_UINT32(0, r.found);
    TEST_ASSERT_EQUAL_UINT32(0, r.errors);
    TEST_ASSERT_FALSE(r.overflow);
}

TEST_CASE("null output buffer behaves like zero capacity", "[i2c_scan]") {
    const uint8_t present[] = {0x10};
    FakeBus bus{};
    bus.present   = present;
    bus.present_n = 1;

    sand::ScanReport r = sand::scan_bus(fake_probe, &bus, nullptr, 4);
    TEST_ASSERT_EQUAL_UINT32(0, r.found);
    TEST_ASSERT_TRUE(r.overflow);
}
