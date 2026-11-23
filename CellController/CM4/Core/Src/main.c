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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "Halt_logic.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
// Будут созданы две независимые структуры для команд в памяти SRAM1/2/3
//typedef struct {
//    uint32_t Port_E_mask;
//    uint32_t Port_J_mask;
//} gpio_cmd_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* DUAL_CORE_BOOT_SYNC_SEQUENCE: Define for dual core boot synchronization    */
/*                             demonstration code based on hardware semaphore */
/* This define is present in both CM7/CM4 projects                            */
/* To comment when developping/debugging on a single core                     */
#define DUAL_CORE_BOOT_SYNC_SEQUENCE

#if defined(DUAL_CORE_BOOT_SYNC_SEQUENCE)
#ifndef HSEM_ID_0
#define HSEM_ID_0 (0U) /* HW semaphore 0*/
#endif
#endif /* DUAL_CORE_BOOT_SYNC_SEQUENCE */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// Двойной буфер готовых масок
__attribute__((section(".ram_dma"), aligned(4))) volatile gpio_cmd_t mask_ring_buffer[2];

// Индекс для записи и чтения
__attribute__((section(".ram_dma"), aligned(4))) volatile uint32_t ready_idx;

// Значения для команд 10, 20, 30, 40 и 50. Команды для значений 10 и менее, а также 60 и более игнорируются (не исполняются)
const uint32_t portj_masks[6] = {0, GPIO_SET_PJ8_1, GPIO_SET_PJ8_0, GPIO_SET_PJ8_1, GPIO_SET_PJ8_0, 0};
const uint32_t porte_masks[6] = {0, GPIO_SET_PE9_0, GPIO_SET_PE9_1, GPIO_SET_PE9_1, GPIO_SET_PE9_0, 0};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void MPU_Config(void);
/* USER CODE BEGIN PFP */
// Пин PB10 определён в MX как обычный GPIO.
// Перенастроим его вручную чтобы MX не ломал нашу оптимизацию.
void CLK_Pulse_Interrupt_Init(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// Это главная на всё ядро измерительная функция. Требует максимальной скорости и оптимизации для F=2 MHz
#pragma GCC push_options
#pragma GCC optimize ("O2")
// Атрибут noinline гарантирует, что компилятор не "встроит" её тело обратно в обычную main
__attribute__((section(".RamFunc"), noinline))
void Fast_Pulse_Processing_Loop(void)
{
	uint32_t last_falling = 0xFFFFFFFF;	// Просто избегаем ложного срабатывания при первом сравнении

	while (1)
	{
	    // Сверхплотный цикл ожидания изменения данных в регистре захвата спада
	    uint32_t current_falling;
	    do {
	        current_falling = TIM2->CCR4; // Прямое чтение регистра железа
	    } while (current_falling == last_falling);

	    // МГНОВЕННО ПОДНИМАЕМ ПИН (Мы поймали спад на уровне изменения данных!)
	    MCU_GPIO_Port->BSRR = MCU_Pin;

	    // Сохраняем новое значение как базовое для следующего шага
	    last_falling = current_falling;

	    // Читаем значение фронта (оно уже железно защелкнуто в CCR3)
	    uint32_t local_rising = TIM2->CCR3;

	    // Оптимизированная branchless математика
	    uint32_t raw_diff = current_falling - local_rising;
	    uint32_t is_negative = raw_diff >> 31;
	    uint32_t pulse_width = raw_diff + (is_negative * (TIM2->ARR + 1));

	    uint32_t mask_bits = ((pulse_width >= 10) << 0)  |
	                         ((pulse_width >= 20) << 1)  |
	                         ((pulse_width >= 30) << 2)  |
	                         ((pulse_width >= 40) << 3)  |
	                         ((pulse_width >= 50) << 4);

	    uint32_t leading_zeros = __CLZ(mask_bits);
	    uint32_t next_state = 31 - leading_zeros;

	    // Проверка валидности (20..60)
	    uint32_t is_valid = (pulse_width >= 20) && (pulse_width <= 60);

	    if (__builtin_expect(is_valid, 1))
	    {
	        uint32_t write_idx = 1 ^ ready_idx;

	        mask_ring_buffer[write_idx].Port_E_mask = porte_masks[next_state];
	        mask_ring_buffer[write_idx].Port_J_mask = portj_masks[next_state];

	        // Атомарно публикуем новый индекс.
            // Второй процесс (клок) мгновенно переключается на чтение этой половины!
            ready_idx = write_idx;
	    }

	    // ОПУСКАЕМ ИЗМЕРИТЕЛНЫЙ ПИН
	    MCU_GPIO_Port->BSRR = (uint32_t)MCU_Pin << 16;
	}
}
#pragma GCC pop_options
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

/* USER CODE BEGIN Boot_Mode_Sequence_1 */
#if defined(DUAL_CORE_BOOT_SYNC_SEQUENCE)
  /*HW semaphore Clock enable*/
  __HAL_RCC_HSEM_CLK_ENABLE();
  /* Activate HSEM notification for Cortex-M4*/
  HAL_HSEM_ActivateNotification(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));
  /*
  Domain D2 goes to STOP mode (Cortex-M4 in deep-sleep) waiting for Cortex-M7 to
  perform system initialization (system clock config, external memory configuration.. )
  */
  HAL_PWREx_ClearPendingEvent();
  HAL_PWREx_EnterSTOPMode(PWR_MAINREGULATOR_ON, PWR_STOPENTRY_WFE, PWR_D2_DOMAIN);
  /* Clear HSEM flag */
  __HAL_HSEM_CLEAR_FLAG(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));

#endif /* DUAL_CORE_BOOT_SYNC_SEQUENCE */
/* USER CODE END Boot_Mode_Sequence_1 */
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  // Обязательная начальная инициализация переменных в секции NOLOAD
  mask_ring_buffer[0].Port_E_mask = GPIO_SET_PE9_0;
  mask_ring_buffer[0].Port_J_mask = GPIO_SET_PJ8_0;
  mask_ring_buffer[1].Port_E_mask = GPIO_SET_PE9_0;
  mask_ring_buffer[1].Port_J_mask = GPIO_SET_PJ8_0;
  ready_idx = 0;
// Конфигурируем измерение таймером ширины импульса. Это и есть требуемая комбинация на пинах TOP/BOTTOM.
  TIM2->SR = 0; // Сбрасываем все старые флаги

// Запускаем оба канала независимо
  HAL_TIM_IC_Start(&htim2, TIM_CHANNEL_3);
  HAL_TIM_IC_Start(&htim2, TIM_CHANNEL_4);
  //HAL_TIM_IC_Start_DMA(&htim2, TIM_CHANNEL_3, (uint32_t*)&dma_raw_rising, 1);
  //HAL_TIM_IC_Start_DMA(&htim2, TIM_CHANNEL_4, (uint32_t*)&dma_raw_falling, 1);

//   Конфигурируем прерывание от управляющего сигнала CLK
  CLK_Pulse_Interrupt_Init();
// Импульс сброса аппаратных ошибок
  HAL_GPIO_WritePin(RESOL_GPIO_Port, RESOL_Pin, GPIO_PIN_SET);
  HAL_Delay(1);	// По ТЗ достаточно 100 мкСек
  HAL_GPIO_WritePin(RESOL_GPIO_Port, RESOL_Pin, GPIO_PIN_RESET);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
// СЮДА ПЕРЕХОДИМ НАВСЕГДА
  HAL_Delay(2000);
  Fast_Pulse_Processing_Loop();
  while (1)
  {
	__NOP();
	  // СЮДА МЫ НЕ ПОПАДЁМ НИКОГДА
	HAL_Delay(1000);
	//HAL_GPIO_TogglePin(CM4_LED_GPIO_Port, CM4_LED_Pin);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInitStruct.PLL3.PLL3M = 6;
  PeriphClkInitStruct.PLL3.PLL3N = 150;
  PeriphClkInitStruct.PLL3.PLL3P = 2;
  PeriphClkInitStruct.PLL3.PLL3Q = 2;
  PeriphClkInitStruct.PLL3.PLL3R = 6;
  PeriphClkInitStruct.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_2;
  PeriphClkInitStruct.PLL3.PLL3VCOSEL = RCC_PLL3VCOWIDE;
  PeriphClkInitStruct.PLL3.PLL3FRACN = 0;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL3;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

#pragma GCC push_options
#pragma GCC optimize ("O3") // Для обработчика лучше всего подходит O3 (максимальный инлайнинг)

// Переносим обработчик в RAM домена D2, где он будет выполняться за 1 такт на инструкцию
__attribute__((section(".RamFunc"), noinline))
void EXTI15_10_IRQHandler(void)
{
	// 1. Кэшируем указатели прямо в регистры процессора, чтобы исключить обращения к памяти
	    volatile uint32_t *const exti_c2pr1 = &(EXTI->C2PR1);

	    // 2. Мгновенно сбрасываем флаг EXTI11 (всего 1 процессорная инструкция STR)
	    *exti_c2pr1 = (1U << 11);

	    // Атомарно фиксируем самый свежий индекс, подготовленный первым процессором.
	    // Процессор M4 сделает это одной ассемблерной инструкцией LDR за 1 такт.
	    uint32_t current_idx = ready_idx;

	   // Применяем маски напрямую к портам GPIO без всякой математики!
	   GPIOE->ODR = mask_ring_buffer[current_idx].Port_E_mask;
	   GPIOJ->ODR = mask_ring_buffer[current_idx].Port_J_mask;

	   // Сбрасываем счетчик в ноль, чтобы гарантировать отсчет полного периода
	   TIM3->CNT = 0;
	   // Запускаем таймер. Он отсчитает ARR, вызовет прерывание TIM3_IRQHandler на M7 и сам выключится.
	   TIM3->CR1 |= TIM_CR1_CEN;
	   // Только для отладки. PIN INB2
	   //HAL_GPIO_TogglePin(TOP1_GPIO_Port, TOP1_Pin);
}
#pragma GCC pop_options

void CLK_Pulse_Interrupt_Init(void)
{
    // 2. Полная зачистка линии 11
    EXTI->RTSR1 &= ~(1U << 11);
    EXTI->FTSR1 &= ~(1U << 11);
    EXTI->C2EMR1 &= ~(1U << 11);
    EXTI->C2IMR1 &= ~(1U << 11);
    EXTI->PR1 = (1U << 11);
    EXTI->C2PR1 = (1U << 11);
    __NOP(); __NOP();

    // 3. Привязываем линию EXTI11 к физическому пину PB11 через массив EXTICR
    SYSCFG->EXTICR[2] &= ~SYSCFG_EXTICR3_EXTI11;
    SYSCFG->EXTICR[2] |=  SYSCFG_EXTICR3_EXTI11_PB;

    // 4. Включаем детектор нарастающего фронта (Rising Edge)
    EXTI->RTSR1 |= (1U << 11);

    // 5. Включаем маску ПРЕРЫВАНИЙ (Interrupt) для ядра M4
    EXTI->C2IMR1 |= (1U << 11);

    // 6. Настраиваем NVIC для ядра Cortex-M4
    // Задаем самый высокий приоритет (0), чтобы прерывание никто не мог прервать
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x08100000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_1MB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL1;
  MPU_InitStruct.AccessPermission = MPU_REGION_PRIV_RO;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress = 0x10000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_256KB;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
