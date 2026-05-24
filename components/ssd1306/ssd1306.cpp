#include "ssd1306.hpp"

namespace sand {

namespace {
constexpr uint8_t kCmdPrefix  = 0x00;
constexpr uint8_t kDataPrefix = 0x40;

// 5x7 font (simplified ASCII 32-126)
constexpr uint8_t kFont5x7[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},  // space
    {0x00, 0x00, 0x4f, 0x00, 0x00},  // !
    {0x00, 0x07, 0x00, 0x07, 0x00},  // "
    {0x14, 0x7f, 0x14, 0x7f, 0x14},  // #
    {0x24, 0x2a, 0x7f, 0x2a, 0x12},  // $
    {0x23, 0x13, 0x08, 0x64, 0x62},  // %
    {0x36, 0x49, 0x55, 0x22, 0x50},  // &
    {0x00, 0x05, 0x03, 0x00, 0x00},  // '
    {0x00, 0x1c, 0x22, 0x41, 0x00},  // (
    {0x00, 0x41, 0x22, 0x1c, 0x00},  // )
    {0x14, 0x08, 0x3e, 0x08, 0x14},  // *
    {0x08, 0x08, 0x3e, 0x08, 0x08},  // +
    {0x00, 0x50, 0x30, 0x00, 0x00},  // ,
    {0x08, 0x08, 0x08, 0x08, 0x08},  // -
    {0x00, 0x60, 0x60, 0x00, 0x00},  // .
    {0x20, 0x10, 0x08, 0x04, 0x02},  // /
    {0x3e, 0x51, 0x49, 0x45, 0x3e},  // 0
    {0x00, 0x42, 0x7f, 0x40, 0x00},  // 1
    {0x42, 0x61, 0x51, 0x49, 0x46},  // 2
    {0x21, 0x41, 0x45, 0x4b, 0x31},  // 3
    {0x18, 0x14, 0x12, 0x7f, 0x10},  // 4
    {0x27, 0x45, 0x45, 0x45, 0x39},  // 5
    {0x3c, 0x4a, 0x49, 0x49, 0x31},  // 6
    {0x41, 0x21, 0x11, 0x09, 0x07},  // 7
    {0x36, 0x49, 0x49, 0x49, 0x36},  // 8
    {0x46, 0x49, 0x49, 0x29, 0x1e},  // 9
    {0x00, 0x36, 0x36, 0x00, 0x00},  // :
    {0x00, 0x56, 0x36, 0x00, 0x00},  // ;
    {0x08, 0x14, 0x22, 0x41, 0x00},  // <
    {0x14, 0x14, 0x14, 0x14, 0x14},  // =
    {0x00, 0x41, 0x22, 0x14, 0x08},  // >
    {0x02, 0x01, 0x51, 0x09, 0x06},  // ?
    {0x32, 0x49, 0x59, 0x51, 0x3e},  // @
    {0x7c, 0x12, 0x11, 0x12, 0x7c},  // A
    {0x7f, 0x49, 0x49, 0x49, 0x36},  // B
    {0x3e, 0x41, 0x41, 0x41, 0x22},  // C
    {0x7f, 0x41, 0x41, 0x22, 0x1c},  // D
    {0x7f, 0x49, 0x49, 0x49, 0x41},  // E
    {0x7f, 0x09, 0x09, 0x09, 0x01},  // F
    {0x3e, 0x41, 0x49, 0x49, 0x7a},  // G
    {0x7f, 0x08, 0x08, 0x08, 0x7f},  // H
    {0x00, 0x41, 0x7f, 0x41, 0x00},  // I
    {0x20, 0x40, 0x41, 0x3f, 0x01},  // J
    {0x7f, 0x08, 0x14, 0x22, 0x41},  // K
    {0x7f, 0x40, 0x40, 0x40, 0x40},  // L
    {0x7f, 0x02, 0x0c, 0x02, 0x7f},  // M
    {0x7f, 0x04, 0x08, 0x10, 0x7f},  // N
    {0x3e, 0x41, 0x41, 0x41, 0x3e},  // O
    {0x7f, 0x09, 0x09, 0x09, 0x06},  // P
    {0x3e, 0x41, 0x51, 0x21, 0x5e},  // Q
    {0x7f, 0x09, 0x19, 0x29, 0x46},  // R
    {0x46, 0x49, 0x49, 0x49, 0x31},  // S
    {0x01, 0x01, 0x7f, 0x01, 0x01},  // T
    {0x3f, 0x40, 0x40, 0x40, 0x3f},  // U
    {0x1f, 0x20, 0x40, 0x20, 0x1f},  // V
    {0x3f, 0x40, 0x38, 0x40, 0x3f},  // W
    {0x63, 0x14, 0x08, 0x14, 0x63},  // X
    {0x07, 0x08, 0x70, 0x08, 0x07},  // Y
    {0x61, 0x51, 0x49, 0x45, 0x43},  // Z
    {0x00, 0x7f, 0x41, 0x41, 0x00},  // [
    {0x02, 0x04, 0x08, 0x10, 0x20},  // backslash
    {0x00, 0x41, 0x41, 0x7f, 0x00},  // ]
    {0x04, 0x02, 0x01, 0x02, 0x04},  // ^
    {0x40, 0x40, 0x40, 0x40, 0x40},  // _
    {0x00, 0x01, 0x02, 0x04, 0x00},  // `
    {0x20, 0x54, 0x54, 0x54, 0x78},  // a
    {0x7f, 0x48, 0x44, 0x44, 0x38},  // b
    {0x38, 0x44, 0x44, 0x44, 0x20},  // c
    {0x38, 0x44, 0x44, 0x48, 0x7f},  // d
    {0x38, 0x54, 0x54, 0x54, 0x18},  // e
    {0x08, 0x7e, 0x09, 0x01, 0x02},  // f
    {0x0c, 0x52, 0x52, 0x52, 0x3e},  // g
    {0x7f, 0x08, 0x04, 0x04, 0x78},  // h
    {0x00, 0x44, 0x7d, 0x40, 0x00},  // i
    {0x20, 0x40, 0x44, 0x3d, 0x00},  // j
    {0x7f, 0x10, 0x28, 0x44, 0x00},  // k
    {0x00, 0x41, 0x7f, 0x40, 0x00},  // l
    {0x78, 0x04, 0x78, 0x04, 0x78},  // m
    {0x7c, 0x08, 0x04, 0x04, 0x78},  // n
    {0x38, 0x44, 0x44, 0x44, 0x38},  // o
    {0x7c, 0x14, 0x14, 0x14, 0x08},  // p
    {0x08, 0x14, 0x14, 0x18, 0x7c},  // q
    {0x7c, 0x08, 0x04, 0x04, 0x08},  // r
    {0x48, 0x54, 0x54, 0x54, 0x20},  // s
    {0x04, 0x3f, 0x44, 0x40, 0x20},  // t
    {0x3c, 0x40, 0x40, 0x20, 0x7c},  // u
    {0x1c, 0x20, 0x40, 0x20, 0x1c},  // v
    {0x3c, 0x40, 0x30, 0x40, 0x3c},  // w
    {0x44, 0x28, 0x10, 0x28, 0x44},  // x
    {0x0c, 0x50, 0x50, 0x50, 0x3c},  // y
    {0x44, 0x64, 0x54, 0x4c, 0x44},  // z
    {0x00, 0x08, 0x36, 0x41, 0x00},  // {
    {0x00, 0x00, 0x7f, 0x00, 0x00},  // |
    {0x00, 0x41, 0x36, 0x08, 0x00},  // }
    {0x10, 0x08, 0x08, 0x10, 0x08},  // ~
};
}  // namespace

SSD1306::SSD1306(I2C_HandleTypeDef* hi2c) : hi2c_(hi2c), display_on_(false) {
    memset(buffer_, 0, sizeof(buffer_));
}

bool SSD1306::Init() {
    // Check if display is accessible on I2C bus
    if (hi2c_ == nullptr ||
        HAL_I2C_IsDeviceReady(hi2c_, kI2cAddr << 1, 3, 100) != HAL_OK) {
        return false;
    }

    if (!InitSequence()) {
        return false;
    }
    display_on_ = true;
    return true;
}

bool SSD1306::InitSequence() {
    const uint8_t commands[] = {
        0xAE,        // Display OFF
        0xD5, 0x80,  // Set clock divider
        0xA8, 0x3F,  // Set multiplex ratio to 64 lines
        0xD3, 0x00,  // Set display offset
        0x40,        // Set start line
        0x8D, 0x14,  // Charge pump
        0x20, 0x02,  // Page addressing mode
        0xA1,        // Set segment remap
        0xC8,        // Set COM output scan direction
        0xDA, 0x12,  // Set COM pins
        0x81, 0xCF,  // Set contrast
        0xDB, 0x40,  // Set VCOMH
        0xA4,        // Resume display from RAM
        0xA6,        // Normal display
        0x2E,        // Disable scrolling
        0xAF,        // Display ON
    };

    for (uint8_t cmd : commands) {
        if (!WriteCommand(cmd)) {
            return false;
        }
    }
    return true;
}

bool SSD1306::WriteCommand(uint8_t cmd) {
    uint8_t data[2] = {kCmdPrefix, cmd};
    return HAL_I2C_Master_Transmit(hi2c_, kI2cAddr << 1, data, 2, 100) ==
           HAL_OK;
}

bool SSD1306::WriteData(const uint8_t* data, uint16_t size) {
    // Send data in chunks to avoid buffer overrun
    constexpr uint16_t kChunkSize = 32;
    for (uint16_t i = 0; i < size; i += kChunkSize) {
        uint16_t chunk = (i + kChunkSize <= size) ? kChunkSize : (size - i);
        uint8_t tx[kChunkSize + 1] = {kDataPrefix};
        memcpy(&tx[1], &data[i], chunk);
        if (HAL_I2C_Master_Transmit(hi2c_, kI2cAddr << 1, tx, chunk + 1, 100) !=
            HAL_OK) {
            return false;
        }
    }
    return true;
}

void SSD1306::DisplayOn() {
    if (!display_on_) {
        if (WriteCommand(0xAF)) {
            display_on_ = true;
        }
    }
}

void SSD1306::DisplayOff() {
    if (display_on_) {
        if (WriteCommand(0xAE)) {
            display_on_ = false;
        }
    }
}

void SSD1306::ClearDisplay() { memset(buffer_, 0, sizeof(buffer_)); }

void SSD1306::UpdateDisplay() {
    for (uint8_t page = 0; page < 8; page++) {
        if (!WriteCommand(0xB0 + page)) {  // Set page address
            return;
        }
        if (!WriteCommand(0x00)) {  // Set column address low
            return;
        }
        if (!WriteCommand(0x10)) {  // Set column address high
            return;
        }
        if (!WriteData(&buffer_[page * 128], 128)) {
            return;
        }
    }
}

void SSD1306::DrawPixel(uint16_t x, uint16_t y, bool color) {
    DrawPixelClipped(x, y, color);
}

void SSD1306::DrawPixelClipped(int32_t x, int32_t y, bool color) {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) {
        return;
    }

    uint16_t byte_idx = static_cast<uint16_t>((y / 8) * kWidth + x);
    uint8_t bit_idx   = static_cast<uint8_t>(y % 8);

    if (color) {
        buffer_[byte_idx] |= (1 << bit_idx);
    } else {
        buffer_[byte_idx] &= ~(1 << bit_idx);
    }
}

void SSD1306::DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                       bool color) {
    DrawLineClipped(x0, y0, x1, y1, color);
}

void SSD1306::DrawLineClipped(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                              bool color) {
    int32_t dx  = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int32_t dy  = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    int32_t sx  = (x0 < x1) ? 1 : -1;
    int32_t sy  = (y0 < y1) ? 1 : -1;
    int32_t err = dx - dy;

    while (true) {
        DrawPixelClipped(x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int32_t e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void SSD1306::DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                       bool filled, bool color) {
    if (w == 0 || h == 0) {
        return;
    }

    const int32_t x0 = x;
    const int32_t y0 = y;
    const int32_t x1 = x0 + w - 1;
    const int32_t y1 = y0 + h - 1;

    if (filled) {
        for (uint16_t i = 0; i < h; i++) {
            DrawLineClipped(x0, y0 + i, x1, y0 + i, color);
        }
    } else {
        DrawLineClipped(x0, y0, x1, y0, color);  // Top
        DrawLineClipped(x1, y0, x1, y1, color);  // Right
        DrawLineClipped(x0, y1, x1, y1, color);  // Bottom
        DrawLineClipped(x0, y0, x0, y1, color);  // Left
    }
}

void SSD1306::DrawCircle(uint16_t x, uint16_t y, uint16_t radius, bool filled,
                         bool color) {
    const int32_t cx = x;
    const int32_t cy = y;
    int32_t px       = 0;
    int32_t py       = radius;
    int32_t d        = 3 - 2 * static_cast<int32_t>(radius);

    while (px <= py) {
        if (filled) {
            DrawLineClipped(cx - px, cy + py, cx + px, cy + py, color);
            DrawLineClipped(cx - py, cy + px, cx + py, cy + px, color);
            DrawLineClipped(cx - px, cy - py, cx + px, cy - py, color);
            DrawLineClipped(cx - py, cy - px, cx + py, cy - px, color);
        } else {
            DrawPixelClipped(cx + px, cy + py, color);
            DrawPixelClipped(cx - px, cy + py, color);
            DrawPixelClipped(cx + px, cy - py, color);
            DrawPixelClipped(cx - px, cy - py, color);
            DrawPixelClipped(cx + py, cy + px, color);
            DrawPixelClipped(cx - py, cy + px, color);
            DrawPixelClipped(cx + py, cy - px, color);
            DrawPixelClipped(cx - py, cy - px, color);
        }

        if (d < 0) {
            d = d + 4 * px + 6;
        } else {
            d = d + 4 * (px - py) + 10;
            py--;
        }
        px++;
    }
}

void SSD1306::DrawChar(uint16_t x, uint16_t y, char c, bool color) {
    if (c < 32 || c > 126) {
        return;
    }

    uint8_t char_idx     = c - 32;
    const uint8_t* glyph = kFont5x7[char_idx];

    for (uint8_t col = 0; col < 5; col++) {
        uint8_t byte = glyph[col];
        for (uint8_t row = 0; row < 7; row++) {
            if ((byte >> row) & 1) {
                DrawPixel(x + col, y + row, color);
            }
        }
    }
}

void SSD1306::DrawString(uint16_t x, uint16_t y, const char* str, bool color) {
    if (!str) {
        return;
    }

    while (*str) {
        if (x + 5 >= kWidth) {
            x = 0;
            y += 8;
        }
        DrawChar(x, y, *str, color);
        x += 6;
        str++;
    }
}

void SSD1306::SetContrast(uint8_t value) {
    WriteCommand(0x81);
    WriteCommand(value);
}

void SSD1306::SetRotation(Rotation rotation) {
    if (rotation == Rotation::kNormal) {
        WriteCommand(0xA1);  // Normal segment remap
        WriteCommand(0xC8);  // Normal COM output
    } else {
        WriteCommand(0xA0);  // Flipped segment remap
        WriteCommand(0xC0);  // Flipped COM output
    }
}

}  // namespace sand
