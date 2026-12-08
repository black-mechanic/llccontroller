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
#include "stm32h7xx_hal.h"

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
#define TOP1_Pin GPIO_PIN_9
#define TOP1_GPIO_Port GPIOE
#define CTRL_CPU_Pin GPIO_PIN_10
#define CTRL_CPU_GPIO_Port GPIOB
#define HSh_CLK_Pin_Pin GPIO_PIN_11
#define HSh_CLK_Pin_GPIO_Port GPIOB
#define HSh_CLK_Pin_EXTI_IRQn EXTI15_10_IRQn
#define BOT1_Pin GPIO_PIN_8
#define BOT1_GPIO_Port GPIOJ

/* USER CODE BEGIN Private defines */
#define CLK_PB11	11	//Для понятного назначения входа прерывания EXTI11 в регистре DMAMUX1
// Заранее вычисляем 4 возможные комбинации для 2-х пинов в регистр BSRR на основе таблицы
// CMD	|	PJ8		PE9  |
// 0	|Ничего не делать|
// 1	|	 1	 	 0	 |
// 2	|	 0	 	 1	 |
// 3	|	 1	 	 1	 |
// 4	|	 0	 	 0	 |

#define GPIO_SET_PE9_0  (TOP1_Pin << 16)         // в 0
#define GPIO_SET_PJ8_0  (BOT1_Pin << 16)        // в 0

#define GPIO_SET_PE9_1  (TOP1_Pin)              // в 1
#define GPIO_SET_PJ8_1  (BOT1_Pin)              // в 1

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
