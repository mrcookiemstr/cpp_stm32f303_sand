#pragma once

#include <cstdint>
#include <cstring>

#include "stm32f3xx_hal.h"

namespace sand {

class SSD1306 {
   public:
    static constexpr uint16_t kWidth      = 128;
    static constexpr uint16_t kHeight     = 64;
    static constexpr uint16_t kBufferSize = (kWidth * kHeight) / 8;
    static constexpr uint8_t kI2cAddr     = 0x3C;

    enum class Rotation {
        kNormal     = 0,
        kRotated180 = 1,
    };

    SSD1306(I2C_HandleTypeDef* hi2c);

    bool Init();
    void DisplayOn();
    void DisplayOff();
    void ClearDisplay();
    void UpdateDisplay();

    // Drawing functions
    void DrawPixel(uint16_t x, uint16_t y, bool color);
    void DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                  bool color);
    void DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, bool filled,
                  bool color);
    void DrawCircle(uint16_t x, uint16_t y, uint16_t radius, bool filled,
                    bool color);

    // Text functions
    void DrawChar(uint16_t x, uint16_t y, char c, bool color);
    void DrawString(uint16_t x, uint16_t y, const char* str, bool color);

    // Buffer access
    uint8_t* GetBuffer() { return buffer_; }
    const uint8_t* GetBuffer() const { return buffer_; }

    void SetContrast(uint8_t value);
    void SetRotation(Rotation rotation);

   private:
    I2C_HandleTypeDef* hi2c_;
    uint8_t buffer_[kBufferSize];
    bool display_on_;

    bool WriteCommand(uint8_t cmd);
    bool WriteData(const uint8_t* data, uint16_t size);
    bool InitSequence();
    void DrawPixelClipped(int32_t x, int32_t y, bool color);
    void DrawLineClipped(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                         bool color);
};

}  // namespace sand
