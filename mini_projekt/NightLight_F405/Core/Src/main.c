/* STM32F405VGT6 - Motion activated night-light.
 * Based on the existing F405 CubeIDE motor lab, with an EXTERNAL SSD1306 OLED.
 * CubeMX: I2C1 PB6/PB7, TIM3_CH1 PC6, TIM10 at 10Hz, PC2 PIR, PD8 button.
 */
#include "main.h"
#include "gpio.h"
#include "i2c.h"
#include "tim.h"
#include "f405_light.h"
#include "nightlight.h"
#include "nightlight_ui.h"
#include <stdbool.h>
#include <stdint.h>

#define PIR_GPIO_PORT       GPIOC
#define PIR_GPIO_PIN        GPIO_PIN_2
#define MODE_BUTTON_PORT    GPIOD
#define MODE_BUTTON_PIN     GPIO_PIN_8
#define OLED_I2C_ADDRESS    (0x3Cu << 1)

static volatile uint32_t tick100ms = 0u;
void SystemClock_Config(void);

/* Called by the HAL TIM IRQ handler once every 100ms. */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM10) tick100ms++;
}

/* 35ms software debounce, one event per button press */
static bool mode_button_pressed(uint32_t now_ms) {
    static GPIO_PinState last_sample = GPIO_PIN_RESET;
    static GPIO_PinState stable = GPIO_PIN_RESET;
    static uint32_t last_change = 0u;
    GPIO_PinState current = HAL_GPIO_ReadPin(MODE_BUTTON_PORT, MODE_BUTTON_PIN);
    if (current != last_sample) {
        last_sample = current;
        last_change = now_ms;
    }
    if (current != stable && (uint32_t)(now_ms - last_change) >= 35u) {
        stable = current;
        return stable == GPIO_PIN_SET;
    }
    return false;
}

static void update_status_leds(const NightLight *nl) {
    /* LED1 AUTO, LED2 dark, LED3 PIR, LED4 output ON */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_7,
        nl->mode == NIGHTLIGHT_AUTO ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_6,
        (nl->sensor_ok && nl->is_dark) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_5,
        nl->pir_active ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4,
        nl->output_percent ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_TIM3_Init();
    MX_TIM10_Init();

    /* TIM3 CH1 PWM, ARR=999 so compare 0..1000 means 0..100%. */
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
        Error_Handler();
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0u);
    if (HAL_TIM_Base_Start_IT(&htim10) != HAL_OK)
        Error_Handler();

    NightLight nl;
    NightLight_Init(&nl, tick100ms);
    update_status_leds(&nl);

    bool sensor_ready = (F405Light_Init(&hi2c1) == HAL_OK);
    bool display_ready = (HAL_I2C_IsDeviceReady(
        &hi2c1, OLED_I2C_ADDRESS, 2u, 100u) == HAL_OK);
    if (display_ready) NightLightUI_Init();

    uint32_t last_sensor_attempt_ms = HAL_GetTick();
    uint32_t last_sensor_read_ms = HAL_GetTick();
    uint32_t last_display_ms = HAL_GetTick();
    uint32_t last_fade_ms = HAL_GetTick();
    uint32_t last_logic_tick = tick100ms;

    for (;;) {
        uint32_t now_ms = HAL_GetTick();
        uint32_t now_tick = tick100ms;

        if (mode_button_pressed(now_ms)) NightLight_NextMode(&nl);

        /* Retry the TSL2561 every three seconds after a failure. */
        if (!sensor_ready &&
            (uint32_t)(now_ms - last_sensor_attempt_ms) >= 3000u) {
            last_sensor_attempt_ms = now_ms;
            sensor_ready = (F405Light_Init(&hi2c1) == HAL_OK);
            last_sensor_read_ms = now_ms;
        }
        /* The sensor has a 402ms integration interval. */
        if (sensor_ready &&
            (uint32_t)(now_ms - last_sensor_read_ms) >= 500u) {
            uint16_t ch0 = 0u, ch1 = 0u;
            last_sensor_read_ms = now_ms;
            if (F405Light_Read(&hi2c1, &ch0, &ch1) == HAL_OK)
                NightLight_OnSample(&nl, ch0, ch1);
            else {
                NightLight_OnSensorError(&nl);
                sensor_ready = false;
                last_sensor_attempt_ms = now_ms;
            }
        }

        /* Consume 100ms timer ticks in main context. */
        while (last_logic_tick != now_tick) {
            last_logic_tick++;
            bool pir_level = (HAL_GPIO_ReadPin(PIR_GPIO_PORT, PIR_GPIO_PIN)
                              == GPIO_PIN_SET);
            NightLight_Tick(&nl, last_logic_tick, pir_level);
        }
        NightLight_ComputeTarget(&nl, now_tick);

        /* Two percentage points every 20ms = smooth fade. */
        if ((uint32_t)(now_ms - last_fade_ms) >= 20u) {
            last_fade_ms = now_ms;
            NightLight_FadeStep(&nl);
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1,
                                   (uint32_t)nl.output_percent * 10u);
        }
        update_status_leds(&nl);
        if (display_ready &&
            (uint32_t)(now_ms - last_display_ms) >= 500u) {
            last_display_ms = now_ms;
            NightLightUI_Draw(&nl, now_tick);
        }
        HAL_Delay(10);
    }
}

/* HSE 8 MHz -> PLL 168 MHz, from F405 laboratory configuration.
 * APB1 42MHz gives TIM2 clock 84MHz; APB2 84MHz -> TIM10 168MHz.
 */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 8;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK)
        Error_Handler();
}
void Error_Handler(void) {
    __disable_irq();
    for (;;) { }
}
