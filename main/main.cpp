#include <cstdio>

#include "i2c_scan.hpp"
#include "sand_math.hpp"
#include "ssd1306.hpp"
#include "stm32f3xx_hal.h"

namespace {
constexpr uint16_t kLedPin            = GPIO_PIN_3;
GPIO_TypeDef* const kLedPort          = GPIOB;
constexpr uint32_t kSerialBootDelayMs = 1200;
}  // namespace

static I2C_HandleTypeDef hi2c1;
static UART_HandleTypeDef huart2;
static sand::SSD1306* g_display = nullptr;

extern "C" void SysTick_Handler(void) { HAL_IncTick(); }

extern "C" int _write(int /*fd*/, char* buf, int len) {
    HAL_UART_Transmit(&huart2, reinterpret_cast<uint8_t*>(buf),
                      static_cast<uint16_t>(len), HAL_MAX_DELAY);
    return len;
}

static void clock_init() {
    RCC_OscInitTypeDef osc  = {};
    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState        = RCC_PLL_NONE;
    HAL_RCC_OscConfig(&osc);

    RCC_ClkInitTypeDef clk = {};
    clk.ClockType          = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                             RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource       = RCC_SYSCLKSOURCE_HSI;
    clk.AHBCLKDivider      = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider     = RCC_HCLK_DIV1;
    clk.APB2CLKDivider     = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0);
}

static void led_init() {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {};
    gpio.Pin              = kLedPin;
    gpio.Mode             = GPIO_MODE_OUTPUT_PP;
    gpio.Pull             = GPIO_NOPULL;
    gpio.Speed            = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(kLedPort, &gpio);
}

static void uart_init() {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {};
    gpio.Pin              = GPIO_PIN_2 | GPIO_PIN_15;  // TX on PA2, RX on PA15
    gpio.Mode             = GPIO_MODE_AF_PP;
    gpio.Pull             = GPIO_PULLUP;
    gpio.Speed            = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate        = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &gpio);

    huart2.Instance                    = USART2;
    huart2.Init.BaudRate               = 115200;
    huart2.Init.WordLength             = UART_WORDLENGTH_8B;
    huart2.Init.StopBits               = UART_STOPBITS_1;
    huart2.Init.Parity                 = UART_PARITY_NONE;
    huart2.Init.Mode                   = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling           = UART_OVERSAMPLING_16;
    huart2.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
    huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    HAL_UART_Init(&huart2);

    std::setvbuf(stdout, nullptr, _IONBF, 0);
}

static void i2c_gpio_init() {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {};
    gpio.Pin              = GPIO_PIN_6 | GPIO_PIN_7;  // SCL on PB6, SDA on PB7
    gpio.Mode             = GPIO_MODE_AF_OD;
    gpio.Pull             = GPIO_PULLUP;
    gpio.Speed            = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate        = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &gpio);
}

static void i2c_init() {
    __HAL_RCC_I2C1_CONFIG(RCC_I2C1CLKSOURCE_HSI);
    __HAL_RCC_I2C1_CLK_ENABLE();
    i2c_gpio_init();

    hi2c1.Instance             = I2C1;
    hi2c1.Init.Timing          = 0x10420F13;  // 100 kHz @ I2CCLK = 8 MHz
    hi2c1.Init.OwnAddress1     = 0;
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    hi2c1.Init.OwnAddress2     = 0;

    HAL_I2C_Init(&hi2c1);
}

static sand::ProbeResult hal_i2c_probe(void* ctx, uint8_t addr7) {
    auto* h = static_cast<I2C_HandleTypeDef*>(ctx);
    if (h == nullptr) {
        return sand::ProbeResult::kError;
    }

    const HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(
        h, static_cast<uint16_t>(addr7 << 1), /*Trials=*/2, /*Timeout=*/2);

    if (status == HAL_OK) {
        return sand::ProbeResult::kAck;
    }

    const uint32_t nack_bits = HAL_I2C_ERROR_AF | HAL_I2C_ERROR_TIMEOUT;
    if (status == HAL_ERROR &&
        (h->ErrorCode & ~nack_bits) == HAL_I2C_ERROR_NONE) {
        return sand::ProbeResult::kNack;
    }

    return sand::ProbeResult::kError;
}

static void log_i2c_scan() {
    uint8_t found[16];
    const sand::ScanReport report =
        sand::scan_bus(hal_i2c_probe, &hi2c1, found, sizeof found);

    std::printf("I2C1 scan PB6=SCL PB7=SDA: %u device(s)",
                static_cast<unsigned>(report.found));
    if (report.overflow) {
        std::printf(" (+more; buffer full)");
    }
    if (report.errors > 0) {
        std::printf(", %u error(s)", static_cast<unsigned>(report.errors));
    }
    std::printf("\r\n");

    if (report.found == 0) {
        std::printf("I2C1 devices: none\r\n");
        return;
    }

    std::printf("I2C1 devices:");
    for (uint8_t i = 0; i < report.found; ++i) {
        std::printf(" 0x%02x", static_cast<unsigned>(found[i]));
    }
    std::printf("\r\n");
}

static void display_init() {
    static sand::SSD1306 display(&hi2c1);
    g_display = &display;

    if (!display.Init()) {
        // Display init failed - just continue
        g_display = nullptr;
        return;
    }

    // Demo: show welcome message
    display.ClearDisplay();
    display.DrawString(0, 0, "STM32F303", true);
    display.DrawString(0, 10, "SSD1306 OLED", true);
    display.DrawString(0, 25, "I2C Display", true);
    display.UpdateDisplay();
}

int main() {
    HAL_Init();
    clock_init();
    led_init();
    uart_init();
    HAL_Delay(kSerialBootDelayMs);

    std::printf("\r\n=== cpp_stm32f303_sand firmware ===\r\n");
    i2c_init();
    log_i2c_scan();

    display_init();

    // Touch the sand_math component so the linker actually pulls it in.
    sand::Adder adder{10};
    volatile int32_t v = adder.add(5);
    (void)v;

    int counter = 0;
    while (true) {
        HAL_GPIO_TogglePin(kLedPort, kLedPin);

        // Update display with text
        if (g_display) {
            g_display->ClearDisplay();

            // Title
            g_display->DrawString(0, 0, "STM32F303", true);

            // Separator line
            g_display->DrawLine(0, 8, 127, 8, true);

            // Status information
            g_display->DrawString(0, 12, "Status: Running", true);
            g_display->DrawString(0, 22, "I2C: OK @ 100kHz", true);
            g_display->DrawString(0, 32, "Display: 128x64", true);

            // Counter display
            char counter_buf[30];
            snprintf(counter_buf, sizeof(counter_buf), "Uptime: %d sec",
                     counter / 2);
            g_display->DrawString(0, 45, counter_buf, true);

            // Bottom status bar
            g_display->DrawLine(0, 55, 127, 55, true);
            const char* led_status =
                (counter % 2 == 0) ? "LED: ON" : "LED: OFF";
            g_display->DrawString(0, 58, led_status, true);

            g_display->UpdateDisplay();
        }

        counter++;
        HAL_Delay(500);
    }
}
