// FreeRTOS exercise 01 — basic tasks.
//   Two preemptive tasks share the CPU:
//     * blink_task     toggles the LED (PB3) every 500 ms
//     * heartbeat_task prints a counter + free-heap over USART2 every 1 s
//
//   USART2 (PA2 = TX, PA15 = RX) is wired to the Nucleo's ST-Link VCP; printf
//   is redirected there via _write(). Watch it with:
//       screen /dev/cu.usbmodem<...>  115200
//
//   SysTick is owned by FreeRTOS (see FreeRTOSConfig.h handler mapping). We
//   call HAL_SuspendTick() right after HAL_Init() so the HAL doesn't drive
//   SysTick before the scheduler reprograms it; tasks use vTaskDelay(), not
//   HAL_Delay().
#include <cstdint>
#include <cstdio>

#include "stm32f3xx_hal.h"

extern "C" {
#include "FreeRTOS.h"
#include "task.h"
}

namespace {
UART_HandleTypeDef huart2;
constexpr uint16_t kLedPin   = GPIO_PIN_3;
GPIO_TypeDef* const kLedPort = GPIOB;
}  // namespace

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

    huart2.Instance            = USART2;
    huart2.Init.BaudRate       = 115200;
    huart2.Init.WordLength     = UART_WORDLENGTH_8B;
    huart2.Init.StopBits       = UART_STOPBITS_1;
    huart2.Init.Parity         = UART_PARITY_NONE;
    huart2.Init.Mode           = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl      = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling   = UART_OVERSAMPLING_16;
    huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    HAL_UART_Init(&huart2);

    std::setvbuf(stdout, nullptr, _IONBF, 0);
}

static void blink_task(void* /*arg*/) {
    for (;;) {
        HAL_GPIO_TogglePin(kLedPort, kLedPin);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

static void heartbeat_task(void* /*arg*/) {
    uint32_t n = 0;
    for (;;) {
        std::printf("[hb] tick=%lu  free_heap=%u B\r\n",
                    static_cast<unsigned long>(n++),
                    static_cast<unsigned>(xPortGetFreeHeapSize()));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

int main() {
    HAL_Init();
    HAL_SuspendTick();  // FreeRTOS owns SysTick; don't let HAL drive it.
    clock_init();
    led_init();
    uart_init();

    std::printf("\r\n=== FreeRTOS ex01: basic tasks ===\r\n");

    xTaskCreate(blink_task, "blink", configMINIMAL_STACK_SIZE, nullptr,
                tskIDLE_PRIORITY + 1, nullptr);
    xTaskCreate(heartbeat_task, "hb", 256, nullptr, tskIDLE_PRIORITY + 1,
                nullptr);

    vTaskStartScheduler();  // does not return unless the heap was too small

    for (;;) {
    }
}
