/*
 * Halt_logic.c
 *
 *  Created on: 30 июн. 2026 г.
 *      Author: oav
 */

#include "../../../CM7/Core/Inc/Halt_logic.h"

#include "main.h"
#include "gpio.h"

void Block_MCU_Pin(void)
{
// Переключаем пин в режим Alternate Function. Теперь Периодическое переключение пина MCU
//  командой MCU_GPIO_Port->ODR ^= MCU_Pin (для предотвращения события HALT) в модуле main перестанет работать
	MCU_GPIO_Port->MODER &= ~(3UL << (POSITION_VAL(MCU_Pin) * 2));
	MCU_GPIO_Port->MODER |=  (2UL << (POSITION_VAL(MCU_Pin) * 2));
}

// Пока не существует логики использующей эту разблокировку. Только RESET
// Так что эта функция не используется.
void Unblock_MCU_Pin(void)
{
	// Возвращаем пин в режим обычного выхода (Output)
	MCU_GPIO_Port->MODER &= ~(3UL << (POSITION_VAL(MCU_Pin) * 2));
	MCU_GPIO_Port->MODER |=  (1UL << (POSITION_VAL(MCU_Pin) * 2));
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
// Главная задача прерывания от этой группы пинов
// это запретить генерацию сигнала MCU.
  Block_MCU_Pin();
// Остальное оставим на будущее
  switch (GPIO_Pin)
  {
  	  /* Обработка группы EXTI9_5 */
	case GPIO_PIN_8:
		// Код для положительного импульса на PB8
	break;

	case GPIO_PIN_9:
		// Код для положительного импульса на PB9
	break;

	default:
	break;
	}
}
