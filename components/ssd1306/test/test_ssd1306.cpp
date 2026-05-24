#include <cstddef>
#include <cstdint>

#include "ssd1306.hpp"
#include "unity_lite.hpp"

namespace {

struct I2cTx {
    uint16_t addr    = 0;
    uint16_t size    = 0;
    uint8_t data[40] = {};
};

static I2C_HandleTypeDef mock_hi2c1;
static I2cTx i2c_tx_log[128];
static std::size_t i2c_tx_count           = 0;
static std::size_t i2c_ready_count        = 0;
static std::size_t i2c_receive_count      = 0;
static HAL_StatusTypeDef i2c_ready_status = HAL_OK;
static int i2c_tx_fail_at                 = -1;

void reset_i2c_mock() {
    i2c_tx_count      = 0;
    i2c_ready_count   = 0;
    i2c_receive_count = 0;
    i2c_ready_status  = HAL_OK;
    i2c_tx_fail_at    = -1;
    for (I2cTx& tx : i2c_tx_log) {
        tx = {};
    }
}

int count_pixels(const uint8_t* buffer) {
    int pixel_count = 0;
    for (int i = 0; i < sand::SSD1306::kBufferSize; i++) {
        for (int j = 0; j < 8; j++) {
            if (buffer[i] & (1 << j)) {
                pixel_count++;
            }
        }
    }
    return pixel_count;
}

}  // namespace

extern "C" HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef* hi2c,
                                                     uint16_t DevAddress,
                                                     uint8_t* pData,
                                                     uint16_t Size,
                                                     uint32_t Timeout) {
    (void)hi2c;
    (void)Timeout;

    const std::size_t call_index = i2c_tx_count;
    if (i2c_tx_count < (sizeof(i2c_tx_log) / sizeof(i2c_tx_log[0]))) {
        I2cTx& tx = i2c_tx_log[i2c_tx_count];
        tx.addr   = DevAddress;
        tx.size   = Size;
        const uint16_t copy_size =
            Size < sizeof(tx.data) ? Size : sizeof(tx.data);
        for (uint16_t i = 0; i < copy_size; i++) {
            tx.data[i] = pData[i];
        }
    }
    i2c_tx_count++;

    if (i2c_tx_fail_at >= 0 &&
        call_index == static_cast<std::size_t>(i2c_tx_fail_at)) {
        return HAL_ERROR;
    }
    return HAL_OK;
}

extern "C" HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef* hi2c,
                                                    uint16_t DevAddress,
                                                    uint8_t* pData,
                                                    uint16_t Size,
                                                    uint32_t Timeout) {
    (void)hi2c;
    (void)DevAddress;
    (void)pData;
    (void)Size;
    (void)Timeout;
    i2c_receive_count++;
    return HAL_OK;
}

extern "C" HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef* hi2c,
                                                   uint16_t DevAddress,
                                                   uint32_t Trials,
                                                   uint32_t Timeout) {
    (void)hi2c;
    (void)DevAddress;
    (void)Trials;
    (void)Timeout;
    i2c_ready_count++;
    return i2c_ready_status;
}

TEST_CASE("SSD1306 initialization probes device readiness", "[ssd1306]") {
    reset_i2c_mock();

    sand::SSD1306 display(&mock_hi2c1);
    bool result = display.Init();

    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_UINT32(1, i2c_ready_count);
    TEST_ASSERT_EQUAL_UINT32(0, i2c_receive_count);
    TEST_ASSERT_TRUE(i2c_tx_count > 0);
}

TEST_CASE("SSD1306 initialization fails when display is absent", "[ssd1306]") {
    reset_i2c_mock();
    i2c_ready_status = HAL_ERROR;

    sand::SSD1306 display(&mock_hi2c1);

    TEST_ASSERT_FALSE(display.Init());
    TEST_ASSERT_EQUAL_UINT32(1, i2c_ready_count);
    TEST_ASSERT_EQUAL_UINT32(0, i2c_tx_count);
}

TEST_CASE("SSD1306 initialization fails on command write error", "[ssd1306]") {
    reset_i2c_mock();
    i2c_tx_fail_at = 0;

    sand::SSD1306 display(&mock_hi2c1);

    TEST_ASSERT_FALSE(display.Init());
    TEST_ASSERT_EQUAL_UINT32(1, i2c_tx_count);
}

TEST_CASE("SSD1306 display dimensions are correct", "[ssd1306]") {
    TEST_ASSERT_EQUAL_UINT32(128, sand::SSD1306::kWidth);
    TEST_ASSERT_EQUAL_UINT32(64, sand::SSD1306::kHeight);
    TEST_ASSERT_EQUAL_UINT32(1024, sand::SSD1306::kBufferSize);
}

TEST_CASE("SSD1306 I2C address is correct", "[ssd1306]") {
    TEST_ASSERT_EQUAL_UINT32(0x3C, sand::SSD1306::kI2cAddr);
}

TEST_CASE("SSD1306 update sends data control byte with every data chunk",
          "[ssd1306]") {
    reset_i2c_mock();
    sand::SSD1306 display(&mock_hi2c1);
    TEST_ASSERT_TRUE(display.Init());

    display.ClearDisplay();
    display.DrawPixel(0, 0, true);
    reset_i2c_mock();
    display.UpdateDisplay();

    std::size_t data_chunks = 0;
    for (std::size_t i = 0; i < i2c_tx_count; i++) {
        const I2cTx& tx = i2c_tx_log[i];
        TEST_ASSERT_EQUAL_UINT32(sand::SSD1306::kI2cAddr << 1, tx.addr);
        TEST_ASSERT_FALSE(tx.size == 1);
        if (tx.size == 33) {
            data_chunks++;
            TEST_ASSERT_EQUAL_UINT32(0x40, tx.data[0]);
        }
    }

    TEST_ASSERT_EQUAL_UINT32(32, data_chunks);
}

TEST_CASE("SSD1306 clear display zeros buffer", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);

    uint8_t* buffer = display.GetBuffer();
    for (int i = 0; i < sand::SSD1306::kBufferSize; i++) {
        buffer[i] = 0xFF;
    }

    display.ClearDisplay();
    for (int i = 0; i < sand::SSD1306::kBufferSize; i++) {
        TEST_ASSERT_EQUAL_UINT32(0, buffer[i]);
    }
}

TEST_CASE("SSD1306 draw pixel white", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawPixel(10, 10, true);

    const uint8_t* buffer = display.GetBuffer();
    uint16_t byte_idx     = (10 / 8) * 128 + 10;
    uint8_t bit_idx       = 10 % 8;
    TEST_ASSERT_EQUAL_UINT32(1u << bit_idx, buffer[byte_idx]);
}

TEST_CASE("SSD1306 draw pixel black", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawPixel(20, 20, true);
    display.DrawPixel(20, 20, false);

    const uint8_t* buffer = display.GetBuffer();
    uint16_t byte_idx     = (20 / 8) * 128 + 20;
    TEST_ASSERT_EQUAL_UINT32(0, buffer[byte_idx]);
}

TEST_CASE("SSD1306 draw pixel bounds check", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawPixel(128, 64, true);
    display.DrawPixel(200, 200, true);

    TEST_ASSERT_EQUAL_UINT32(0, count_pixels(display.GetBuffer()));
}

TEST_CASE("SSD1306 draw line horizontal", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawLine(0, 0, 5, 0, true);

    const uint8_t* buffer = display.GetBuffer();
    for (uint16_t x = 0; x <= 5; x++) {
        TEST_ASSERT_EQUAL_UINT32(0x01, buffer[x]);
    }
    TEST_ASSERT_EQUAL_UINT32(6, count_pixels(buffer));
}

TEST_CASE("SSD1306 draw line vertical", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawLine(10, 0, 10, 7, true);

    const uint8_t* buffer = display.GetBuffer();
    TEST_ASSERT_EQUAL_UINT32(0xFF, buffer[10]);
}

TEST_CASE("SSD1306 draw rectangle outline", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawRect(10, 10, 4, 4, false, true);

    TEST_ASSERT_EQUAL_UINT32(12, count_pixels(display.GetBuffer()));
}

TEST_CASE("SSD1306 draw filled rectangle", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawRect(0, 0, 8, 8, true, true);

    const uint8_t* buffer = display.GetBuffer();
    for (uint16_t x = 0; x < 8; x++) {
        TEST_ASSERT_EQUAL_UINT32(0xFF, buffer[x]);
    }
    TEST_ASSERT_EQUAL_UINT32(0, buffer[128]);
    TEST_ASSERT_EQUAL_UINT32(64, count_pixels(buffer));
}

TEST_CASE("SSD1306 zero-sized rectangles are ignored", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawRect(0, 0, 0, 8, false, true);
    display.DrawRect(0, 0, 8, 0, true, true);

    TEST_ASSERT_EQUAL_UINT32(0, count_pixels(display.GetBuffer()));
}

TEST_CASE("SSD1306 draw circle at origin does not unsigned-wrap", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawCircle(0, 0, 5, false, true);

    const int pixels = count_pixels(display.GetBuffer());
    TEST_ASSERT_TRUE(pixels > 0);
    TEST_ASSERT_TRUE(pixels < 40);
}

TEST_CASE("SSD1306 draw filled circle", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawCircle(64, 32, 8, true, true);

    TEST_ASSERT_TRUE(count_pixels(display.GetBuffer()) > 50);
}

TEST_CASE("SSD1306 draw character", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawChar(0, 0, 'A', true);

    TEST_ASSERT_TRUE(count_pixels(display.GetBuffer()) > 0);
}

TEST_CASE("SSD1306 draw string", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawString(0, 0, "Hi", true);

    TEST_ASSERT_TRUE(count_pixels(display.GetBuffer()) > 0);
}

TEST_CASE("SSD1306 draw invalid character is ignored", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);
    display.ClearDisplay();

    display.DrawChar(0, 0, 0x00, true);
    display.DrawChar(0, 0, static_cast<char>(0xFF), true);

    TEST_ASSERT_EQUAL_UINT32(0, count_pixels(display.GetBuffer()));
}

TEST_CASE("SSD1306 display on/off only writes when state changes",
          "[ssd1306]") {
    reset_i2c_mock();
    sand::SSD1306 display(&mock_hi2c1);
    TEST_ASSERT_TRUE(display.Init());

    reset_i2c_mock();
    display.DisplayOn();
    TEST_ASSERT_EQUAL_UINT32(0, i2c_tx_count);

    display.DisplayOff();
    TEST_ASSERT_EQUAL_UINT32(1, i2c_tx_count);

    display.DisplayOff();
    TEST_ASSERT_EQUAL_UINT32(1, i2c_tx_count);

    display.DisplayOn();
    TEST_ASSERT_EQUAL_UINT32(2, i2c_tx_count);
}

TEST_CASE("SSD1306 get buffer pointer", "[ssd1306]") {
    sand::SSD1306 display(&mock_hi2c1);

    const uint8_t* buf_const = display.GetBuffer();
    uint8_t* buf             = display.GetBuffer();

    TEST_ASSERT_TRUE(buf_const != nullptr);
    TEST_ASSERT_TRUE(buf != nullptr);

    buf[0] = 0xFF;
    TEST_ASSERT_EQUAL_UINT32(0xFF, buf_const[0]);
}

TEST_CASE("SSD1306 set contrast", "[ssd1306]") {
    reset_i2c_mock();
    sand::SSD1306 display(&mock_hi2c1);

    display.SetContrast(0x80);

    TEST_ASSERT_EQUAL_UINT32(2, i2c_tx_count);
    TEST_ASSERT_EQUAL_UINT32(0x81, i2c_tx_log[0].data[1]);
    TEST_ASSERT_EQUAL_UINT32(0x80, i2c_tx_log[1].data[1]);
}

TEST_CASE("SSD1306 set rotation", "[ssd1306]") {
    reset_i2c_mock();
    sand::SSD1306 display(&mock_hi2c1);

    display.SetRotation(sand::SSD1306::Rotation::kNormal);
    display.SetRotation(sand::SSD1306::Rotation::kRotated180);

    TEST_ASSERT_EQUAL_UINT32(4, i2c_tx_count);
    TEST_ASSERT_EQUAL_UINT32(0xA1, i2c_tx_log[0].data[1]);
    TEST_ASSERT_EQUAL_UINT32(0xC8, i2c_tx_log[1].data[1]);
    TEST_ASSERT_EQUAL_UINT32(0xA0, i2c_tx_log[2].data[1]);
    TEST_ASSERT_EQUAL_UINT32(0xC0, i2c_tx_log[3].data[1]);
}
