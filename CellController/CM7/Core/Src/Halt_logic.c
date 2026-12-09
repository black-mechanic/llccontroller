/*
 * Halt_logic.c
 *
 *  Created on: 30 июн. 2026 г.
 *      Author: oav
 */

#include "main.h"
#include "Halt_logic.h"

// Объявим глобальную переменную для флагов аварий
volatile uint8_t exti_events_flags = 0x80; 

void Check_Initial_Faults(void)
{
    uint32_t idr = GPIOB->IDR;
    uint8_t initial_faults = 0U;

    /* FOut1 и FOut2: авария при низком уровне (0) */
    if ((idr & FOut1_Pin) == 0U) { initial_faults |= FLAG_FOut1; }
    if ((idr & FOut2_Pin) == 0U) { initial_faults |= FLAG_FOut2; }

    /* NTC, Is и Udc: авария при высоком уровне (1) */
    if ((idr & NTC_Pin) != 0U)   { initial_faults |= FLAG_NTC; }
    if ((idr & I_s_Pin) != 0U)   { initial_faults |= FLAG_Is; }
    if ((idr & U_dc_Pin) != 0U)  { initial_faults |= FLAG_Udc; }

    if (initial_faults != 0U)
    {
        exti_events_flags |= initial_faults;
        Block_MCU_Pin();
    }
}

// Обработчик прерываний EXTI линий e_Fout1 и 2
void EXTI9_5_IRQHandler(void)
{
	// Все пины аварий назначены на порт GPIOB
	// Считываем состояние порта один раз для скорости
	uint32_t idr = GPIOB->IDR;

    /* Проверка линии FOut1 */
    if (__HAL_GPIO_EXTI_GET_IT(FOut1_Pin) != RESET)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(FOut1_Pin); // Обязательно сбрасываем флаг прерывания
        
        /* Проверка, что на пине сейчас именно 0 (подтверждение отрицательного импульса) */
        if ((idr & FOut1_Pin) == 0U)
        {
            exti_events_flags |= FLAG_FOut1;
			Block_MCU_Pin();
        }
    }

    /* Проверка линии FOut2 */
    if (__HAL_GPIO_EXTI_GET_IT(FOut2_Pin) != RESET)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(FOut2_Pin);
        if ((idr & FOut2_Pin) == 0U)
        {
            exti_events_flags |= FLAG_FOut2;
			Block_MCU_Pin();
        }
    }
}

// Обработчик прерываний EXTI линий NTC, Is и UDC
void EXTI15_10_IRQHandler(void)
{
	// Все пины аварий назначены на порт GPIOB
	// Считываем состояние порта один раз для скорости
    uint32_t idr = GPIOB->IDR;

    if (__HAL_GPIO_EXTI_GET_IT(NTC_Pin) != RESET)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(NTC_Pin);
        if ((idr & NTC_Pin) != 0U)
        {
            exti_events_flags |= FLAG_NTC;
			Block_MCU_Pin();
        }
    }

    if (__HAL_GPIO_EXTI_GET_IT(I_s_Pin) != RESET)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(I_s_Pin);
        if ((idr & I_s_Pin) != 0U)
        {
            exti_events_flags |= FLAG_Is;
			Block_MCU_Pin();
        }
    }

    if (__HAL_GPIO_EXTI_GET_IT(U_dc_Pin) != RESET)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(U_dc_Pin);
        if ((idr & U_dc_Pin) != 0U)
        {
            exti_events_flags |= FLAG_Udc;
			Block_MCU_Pin();
        }
    }
}


void Block_MCU_Pin(void)
{
  /* Включаем внутренний Pull-Down для PB0 (0b10), чтобы вход логики не ловил наводки */
    MCU_GPIO_Port->PUPDR = (MCU_GPIO_Port->PUPDR & ~3UL) | 2UL;

    /* Переводим PB0 в режим Input (0b00) — выход отключен, инверсия ODR/BSRR больше не действует */
    MCU_GPIO_Port->MODER &= ~3UL;

    /* Опционально: защёлкиваем конфигурацию PB0 до Reset (RM0399, п. 12.4.8) */
    MCU_GPIO_Port->LCKR = (1UL << 16) | MCU_Pin;
    MCU_GPIO_Port->LCKR = MCU_Pin;
    MCU_GPIO_Port->LCKR = (1UL << 16) | MCU_Pin;
    (void)MCU_GPIO_Port->LCKR;
}


