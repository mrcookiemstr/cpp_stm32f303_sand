# SSD1306 OLED Display Driver

Complete driver for 128x64 SSD1306 OLED displays communicating via I2C.

## Hardware Connections

Connect the SSD1306 to your STM32F303 using I2C:

| SSD1306 | STM32F303 | Notes |
|---------|-----------|-------|
| VCC | 3.3V | Use 3.3V, not 5V |
| GND | GND | Ground |
| SCL | PB6 (I2C1) | Clock line |
| SDA | PB7 (I2C1) | Data line |

Add 4.7kΩ pull-up resistors on SCL and SDA to 3.3V (usually built-in on dev boards).

## Features

- **128x64 pixel resolution**
- **I2C communication** (7-bit addressing)
- **Graphics primitives**: pixels, lines, rectangles, circles
- **Text rendering** with built-in 5x7 font (ASCII 32-126)
- **Display buffer management** with page addressing
- **Contrast control**
- **Display rotation** (normal/180°)

## API Usage

### Initialization

```cpp
#include "ssd1306.hpp"

// Create instance with I2C handle
sand::SSD1306 display(&hi2c1);

// Initialize display
if (!display.Init()) {
    // Handle error
}
```

### Basic Operations

```cpp
// Clear and update display
display.ClearDisplay();
display.UpdateDisplay();

// Turn on/off
display.DisplayOn();
display.DisplayOff();

// Set contrast (0-255)
display.SetContrast(0xCF);

// Rotate display
display.SetRotation(sand::SSD1306::Rotation::kNormal);
```

### Drawing Pixels and Shapes

```cpp
// Draw single pixel
display.DrawPixel(x, y, true);  // true = white, false = black

// Draw line from (x0,y0) to (x1,y1)
display.DrawLine(0, 0, 127, 63, true);

// Draw rectangle outline
display.DrawRect(10, 10, 50, 30, false, true);

// Draw filled rectangle
display.DrawRect(10, 10, 50, 30, true, true);

// Draw circle outline
display.DrawCircle(64, 32, 16, false, true);

// Draw filled circle
display.DrawCircle(64, 32, 16, true, true);
```

### Text Rendering

```cpp
// Draw single character
display.DrawChar(0, 0, 'A', true);

// Draw string
display.DrawString(0, 0, "Hello World", true);

// Update display to show changes
display.UpdateDisplay();
```

### Direct Buffer Access

```cpp
// Get pointer to display buffer for custom drawing
uint8_t* buffer = display.GetBuffer();

// Modify buffer directly if needed
// Then call UpdateDisplay() to show changes
display.UpdateDisplay();
```

## Typical Usage Example

```cpp
void setup_display(I2C_HandleTypeDef* hi2c) {
    static sand::SSD1306 display(hi2c);

    if (!display.Init()) {
        // Error handling
        return;
    }

    display.ClearDisplay();
    display.DrawString(0, 0, "STM32F303", true);
    display.DrawString(0, 10, "SSD1306 OLED", true);
    display.UpdateDisplay();
}
```

## I2C Address

- Default I2C address: **0x3C** (7-bit)
- Transmitted as: **0x78** (8-bit with write) or **0x79** (8-bit with read)
- Some boards may use 0x3D if there's a jumper to configure the address

## Constants

```cpp
constexpr uint16_t kWidth = 128;         // Display width in pixels
constexpr uint16_t kHeight = 64;         // Display height in pixels
constexpr uint16_t kBufferSize = 1024;   // 128 * 64 / 8
constexpr uint8_t kI2cAddr = 0x3C;       // Default I2C address
```

## Technical Details

- **Display buffer**: 1024 bytes (8 pages × 128 columns)
- **Page addressing**: Display organized as 8 pages of 8 pixels height
- **Bit format**: LSB = bottom, MSB = top (within each page)
- **Font**: Embedded 5x7 bitmap font for ASCII characters 32-126
- **I2C speed**: 100 kHz or 400 kHz (configurable in clock setup)

## Performance Notes

- Text rendering uses a simple 5x7 font
- Graphics functions use software algorithms (no hardware acceleration)
- UpdateDisplay() writes all 1024 bytes via I2C (~100ms at 100kHz)
- For animations, minimize UpdateDisplay() calls or use partial updates
