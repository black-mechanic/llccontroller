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
#define TIM7_Prescaler TIM7_PRESCALER
#define TIM4_PWM_Base TIM4_PWM_BASE
#define TIM4_Prescaler TIM4_PRESCALER
#define RESOL_Pin GPIO_PIN_2
#define RESOL_GPIO_Port GPIOE
#define Uac_STM_Pin GPIO_PIN_0
#define Uac_STM_GPIO_Port GPIOC
#define Udc_STM_Pin GPIO_PIN_1
#define Udc_STM_GPIO_Port GPIOC
#define TH1_STM_Pin GPIO_PIN_2
#define TH1_STM_GPIO_Port GPIOA
#define TH2_STM_Pin GPIO_PIN_3
#define TH2_STM_GPIO_Port GPIOA
#define MCU_Pin GPIO_PIN_0
#define MCU_GPIO_Port GPIOB
#define NTC_Pin GPIO_PIN_13
#define NTC_GPIO_Port GPIOB
#define NTC_EXTI_IRQn EXTI15_10_IRQn
#define I_s_Pin GPIO_PIN_14
#define I_s_GPIO_Port GPIOB
#define I_s_EXTI_IRQn EXTI15_10_IRQn
#define U_dc_Pin GPIO_PIN_15
#define U_dc_GPIO_Port GPIOB
#define U_dc_EXTI_IRQn EXTI15_10_IRQn
#define U_T_tx_Pin GPIO_PIN_15
#define U_T_tx_GPIO_Port GPIOD
#define FOut1_Pin GPIO_PIN_8
#define FOut1_GPIO_Port GPIOB
#define FOut1_EXTI_IRQn EXTI9_5_IRQn
#define FOut2_Pin GPIO_PIN_9
#define FOut2_GPIO_Port GPIOB
#define FOut2_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */
extern volatile uint32_t ADC_Start_Stop;
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
