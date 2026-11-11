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
extern volatile uint8_t my_graph_byte; // Переменная должна быть глобальной!
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
void send_byte_to_graph(void);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ADC_Temp_Period ADC_TEMP_PERIOD
#define Send_data_period SEND_DATA_PERIOD
#define ADC_Udc_Period ADC_UDC_PERIOD
#define Uac_STM_Pin GPIO_PIN_0
#define Uac_STM_GPIO_Port GPIOC
#define Udc_STM_Pin GPIO_PIN_1
#define Udc_STM_GPIO_Port GPIOC
#define TH1_STM_Pin GPIO_PIN_2
#define TH1_STM_GPIO_Port GPIOA
#define TH2_STM_Pin GPIO_PIN_3
#define TH2_STM_GPIO_Port GPIOA
#define e_NTC_Pin GPIO_PIN_13
#define e_NTC_GPIO_Port GPIOB
#define e_I_s_Pin GPIO_PIN_14
#define e_I_s_GPIO_Port GPIOB
#define e_U_dc_Pin GPIO_PIN_15
#define e_U_dc_GPIO_Port GPIOB
#define U_T_tx_Pin GPIO_PIN_15
#define U_T_tx_GPIO_Port GPIOD

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
