/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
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
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef gpio = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* The three onboard LEDs are active low. Set their idle level first. */
  HAL_GPIO_WritePin(GPIOA, LED_RED_Pin | LED_GREEN_Pin | LED_BLUE_Pin, GPIO_PIN_SET);
  /* Hold the active-high buzzer and both motor channels off at startup. */
  HAL_GPIO_WritePin(GPIOA, AIN1_Pin | AIN2_Pin | BEEP_Pin | STBY_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, BIN1_Pin | BIN2_Pin | PWMB_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, DHT11_Pin | OLED_SDA_Pin | OLED_SCL_Pin, GPIO_PIN_SET);

  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  gpio.Pull = GPIO_NOPULL;
  gpio.Pin = LED_RED_Pin | LED_GREEN_Pin | LED_BLUE_Pin |
             AIN1_Pin | AIN2_Pin | BEEP_Pin | STBY_Pin;
  HAL_GPIO_Init(GPIOA, &gpio);
  gpio.Pin = BIN1_Pin | BIN2_Pin | PWMB_Pin;
  HAL_GPIO_Init(GPIOB, &gpio);

  gpio.Pin = DHT11_Pin | OLED_SDA_Pin | OLED_SCL_Pin;
  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  HAL_GPIO_Init(GPIOB, &gpio);

  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_NOPULL;
  gpio.Pin = KEY_UP_Pin;
  HAL_GPIO_Init(KEY_UP_GPIO_Port, &gpio);
  gpio.Pin = KEY_DOWN_Pin;
  HAL_GPIO_Init(KEY_DOWN_GPIO_Port, &gpio);
  gpio.Pull = GPIO_PULLDOWN;
  gpio.Pin = KEY_MODE_Pin;
  HAL_GPIO_Init(KEY_MODE_GPIO_Port, &gpio);

}

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */
