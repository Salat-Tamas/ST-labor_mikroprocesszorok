/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dac.h"
#include "i2c.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "f405_light.h"
#include "nightlight.h"
#include "nightlight_ui.h"
#include <stdbool.h>
#include <stdint.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PIR_GPIO_PORT GPIOC
#define PIR_GPIO_PIN GPIO_PIN_1
#define MODE_BUTTON_PORT GPIOD
#define MODE_BUTTON_PIN GPIO_PIN_8
#define OLED_I2C_ADDRESS (0x3Cu << 1)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static volatile uint32_t tick100ms = 0u;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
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



/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_DAC_Init();
  MX_TIM10_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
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
    uint32_t last_display_attempt_ms = HAL_GetTick();

    uint32_t last_sensor_attempt_ms = HAL_GetTick();
    uint32_t last_sensor_read_ms = HAL_GetTick();
    uint32_t last_display_ms = HAL_GetTick();
    uint32_t last_fade_ms = HAL_GetTick();
    uint32_t last_logic_tick = tick100ms;



  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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

        /* The OLED is external and may be unplugged during tests.
         * Retry it without blocking the PIR / PWM logic indefinitely.
         */
        if (!display_ready &&
            (uint32_t)(now_ms - last_display_attempt_ms) >= 3000u) {
            last_display_attempt_ms = now_ms;
            display_ready = (HAL_I2C_IsDeviceReady(
                &hi2c1, OLED_I2C_ADDRESS, 2u, 50u) == HAL_OK);
            if (display_ready) NightLightUI_Init();
        }
        if (display_ready &&
            (uint32_t)(now_ms - last_display_ms) >= 500u) {
            last_display_ms = now_ms;
            if (HAL_I2C_IsDeviceReady(
                    &hi2c1, OLED_I2C_ADDRESS, 1u, 50u) == HAL_OK)
                NightLightUI_Draw(&nl, now_tick);
            else {
                display_ready = false;
                last_display_attempt_ms = now_ms;
            }
        }
        HAL_Delay(10);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM10) tick100ms++;
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
