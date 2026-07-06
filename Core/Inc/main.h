/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define OUT1_Pin GPIO_PIN_3
#define OUT1_GPIO_Port GPIOA
#define OUT2_Pin GPIO_PIN_4
#define OUT2_GPIO_Port GPIOA
#define OUT3_Pin GPIO_PIN_5
#define OUT3_GPIO_Port GPIOA
#define A__Pin GPIO_PIN_13
#define A__GPIO_Port GPIOB
#define B__Pin GPIO_PIN_14
#define B__GPIO_Port GPIOB
#define C__Pin GPIO_PIN_15
#define C__GPIO_Port GPIOB
#define A_A8_Pin GPIO_PIN_8
#define A_A8_GPIO_Port GPIOA
#define B_A9_Pin GPIO_PIN_9
#define B_A9_GPIO_Port GPIOA
#define C_A10_Pin GPIO_PIN_10
#define C_A10_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
