// Example usage of SSD1306 driver
// Add this to your main.cpp or wherever you initialize peripherals

#include "ssd1306.hpp"

// Global SSD1306 instance
static sand::SSD1306* g_display = nullptr;

void ssd1306_init_example(I2C_HandleTypeDef* hi2c) {
    // Create SSD1306 instance
    static sand::SSD1306 display(hi2c);
    g_display = &display;

    // Initialize the display
    if (!display.Init()) {
        // Handle initialization error
        return;
    }

    // Clear display
    display.ClearDisplay();
    display.UpdateDisplay();
}

void ssd1306_demo() {
    if (!g_display) {
        return;
    }

    // Example 1: Draw text
    g_display->ClearDisplay();
    g_display->DrawString(0, 0, "STM32F303", true);
    g_display->DrawString(0, 8, "OLED Display", true);
    g_display->UpdateDisplay();
    HAL_Delay(2000);

    // Example 2: Draw shapes
    g_display->ClearDisplay();
    g_display->DrawRect(10, 10, 50, 30, false, true);  // Rectangle outline
    g_display->DrawCircle(100, 20, 10, false, true);   // Circle outline
    g_display->UpdateDisplay();
    HAL_Delay(2000);

    // Example 3: Draw filled shapes
    g_display->ClearDisplay();
    g_display->DrawRect(20, 20, 40, 25, true, true);  // Filled rectangle
    g_display->DrawCircle(100, 30, 8, true, true);    // Filled circle
    g_display->UpdateDisplay();
    HAL_Delay(2000);

    // Example 4: Draw lines
    g_display->ClearDisplay();
    for (int i = 0; i < 64; i += 8) {
        g_display->DrawLine(0, i, 127, 63 - i, true);
    }
    g_display->UpdateDisplay();
    HAL_Delay(2000);

    // Example 5: Display counter
    for (int count = 0; count < 100; count++) {
        g_display->ClearDisplay();
        g_display->DrawString(0, 0, "Count:", true);

        // Simple number-to-string conversion
        char buf[10];
        int value = count;
        int idx   = 0;
        if (value == 0) {
            buf[0] = '0';
            idx    = 1;
        } else {
            while (value > 0) {
                buf[idx++] = '0' + (value % 10);
                value /= 10;
            }
            for (int i = 0; i < idx / 2; i++) {
                char tmp         = buf[i];
                buf[i]           = buf[idx - 1 - i];
                buf[idx - 1 - i] = tmp;
            }
        }
        buf[idx] = '\0';

        g_display->DrawString(0, 10, buf, true);
        g_display->UpdateDisplay();
        HAL_Delay(100);
    }

    // Turn off display
    g_display->DisplayOff();
}

// Function to print a number on the display at position (x, y)
void print_number(uint16_t x, uint16_t y, int32_t value) {
    if (!g_display) {
        return;
    }

    char buf[20];
    int idx       = 0;
    bool negative = false;

    if (value < 0) {
        negative = true;
        value    = -value;
    }

    if (value == 0) {
        buf[0] = '0';
        idx    = 1;
    } else {
        while (value > 0) {
            buf[idx++] = '0' + (value % 10);
            value /= 10;
        }
        for (int i = 0; i < idx / 2; i++) {
            char tmp         = buf[i];
            buf[i]           = buf[idx - 1 - i];
            buf[idx - 1 - i] = tmp;
        }
    }

    if (negative) {
        for (int i = idx; i > 0; i--) {
            buf[i] = buf[i - 1];
        }
        buf[0] = '-';
        idx++;
    }

    buf[idx] = '\0';
    g_display->DrawString(x, y, buf, true);
}
