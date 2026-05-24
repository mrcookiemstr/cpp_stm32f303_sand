// On-target test runner.
//   USART2 on PA2 (TX) / PA15 (RX) is wired to the Nucleo's ST-Link VCP.
//   stdout is redirected to USART2 via _write() so printf reaches the host.
//   Pass/fail is also signaled on PB3 (LD3): fast blink = passed, slow =
//   failed.
//
// Watch output with:  screen /dev/cu.usbmodem<...>  115200
#include <cstdint>
#include <cstdio>

#include "i2c_scan.hpp"
#include "stm32f3xx_hal.h"
#include "unity_lite.hpp"

namespace {
UART_HandleTypeDef huart2;
I2C_HandleTypeDef hi2c1;
constexpr uint16_t kLedPin   = GPIO_PIN_3;
GPIO_TypeDef* const kLedPort = GPIOB;
}  // namespace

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
    GPIO_InitTypeDef g = {};
    g.Pin              = kLedPin;
    g.Mode             = GPIO_MODE_OUTPUT_PP;
    g.Pull             = GPIO_NOPULL;
    g.Speed            = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(kLedPort, &g);
}

static void uart_init() {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef g = {};
    g.Pin              = GPIO_PIN_2 | GPIO_PIN_15;
    g.Mode             = GPIO_MODE_AF_PP;
    g.Pull             = GPIO_PULLUP;
    g.Speed            = GPIO_SPEED_FREQ_HIGH;
    g.Alternate        = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);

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

// I2C1 on PB6 (SCL) / PB7 (SDA), 100 kHz standard mode. These pins are on the
// F303K8 LQFP32 and don't collide with USART2 (PA2/PA15). Change the pins/AF
// here if your wiring differs. Internal pull-ups are enabled for convenience;
// a real bus should use external ~4.7 kOhm pull-ups.
static void i2c_init() {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitTypeDef g = {};
    g.Pin              = GPIO_PIN_6 | GPIO_PIN_7;
    g.Mode             = GPIO_MODE_AF_OD;  // I2C lines are open-drain
    g.Pull             = GPIO_PULLUP;
    g.Speed            = GPIO_SPEED_FREQ_HIGH;
    g.Alternate        = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &g);

    // I2CCLK = HSI (8 MHz). Timing below gives ~100 kHz at that source clock.
    __HAL_RCC_I2C1_CONFIG(RCC_I2C1CLKSOURCE_HSI);
    __HAL_RCC_I2C1_CLK_ENABLE();

    hi2c1.Instance              = I2C1;
    hi2c1.Init.Timing           = 0x10420F13;  // 100 kHz @ I2CCLK = 8 MHz
    hi2c1.Init.OwnAddress1      = 0;
    hi2c1.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2      = 0;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);
}

// Bridges the portable sand::scan_bus to the HAL. The HAL takes 8-bit,
// left-aligned addresses, so the 7-bit address is shifted up by one.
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

    // STM32F3 HAL reports a normal address NACK from IsDeviceReady() as
    // HAL_ERROR with HAL_I2C_ERROR_TIMEOUT after exhausting the trial count.
    const uint32_t nack_bits = HAL_I2C_ERROR_AF | HAL_I2C_ERROR_TIMEOUT;
    if (status == HAL_ERROR &&
        (h->ErrorCode & ~nack_bits) == HAL_I2C_ERROR_NONE) {
        return sand::ProbeResult::kNack;
    }

    return sand::ProbeResult::kError;  // BUSY or a real bus/peripheral fault
}

// Runs a live scan against the real bus and prints an i2cdetect-style grid.
static void run_i2c_scan_demo() {
    uint8_t found[16];
    sand::ScanReport rep = sand::scan_bus(hal_i2c_probe, &hi2c1, found, 16);

    std::printf("\n--- live I2C1 scan (PB6=SCL, PB7=SDA, 100kHz) ---\n");
    std::printf("     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\n");
    for (uint8_t row = 0x00; row < 0x80; row += 0x10) {
        std::printf("%02x:", row);
        for (uint8_t col = 0; col < 0x10; ++col) {
            const uint8_t addr = static_cast<uint8_t>(row + col);
            if (addr < sand::kFirstAddr || addr > sand::kLastAddr) {
                std::printf("   ");  // reserved address: not scanned
                continue;
            }
            bool present = false;
            for (uint8_t i = 0; i < rep.found; ++i) {
                if (found[i] == addr) present = true;
            }
            if (present) {
                std::printf(" %02x", addr);
            } else {
                std::printf(" --");
            }
        }
        std::printf("\n");
    }
    std::printf("%u device(s) found", rep.found);
    if (rep.overflow) std::printf(" (+more; buffer full)");
    if (rep.errors) std::printf(", %u bus error(s)", rep.errors);
    std::printf("\n");
}

int main() {
    HAL_Init();
    clock_init();
    led_init();
    uart_init();
    i2c_init();

    std::printf("\n=== cpp_stm32f303_sand on-target tests ===\n");
    int failures = ::unity_lite::run_all();
    run_i2c_scan_demo();

    const uint32_t period_ms = (failures == 0) ? 100 : 750;
    while (true) {
        HAL_GPIO_TogglePin(kLedPort, kLedPin);
        HAL_Delay(period_ms);
    }
}
