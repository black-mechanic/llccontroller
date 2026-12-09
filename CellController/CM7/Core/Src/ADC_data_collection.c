/*
 * ADC_data_collection.c
 *
 *  Created on: 26 июн. 2026 г.
 *      Author: oav
 */

#include "main.h"
#include "adc.h"
#include "tim.h"
#include <string.h>

#include "ADC_data_collection.h"

// Глобальная переменная для измеренного напряжения Uac
// Считывается в прерывании ADC (1 и 2)
volatile uint8_t Uac_ADC = 0;
// После получения результата в прерывании ADC1 флаг для Uac будет взведён
volatile uint32_t Uac_Data_Ready = 0;

// Глобальная переменная для измеренного напряжения Udc
// Считывается в прерывании ADC 3
volatile uint8_t Udc_ADC = 0;
// После получения результата в прерывании ADC3 флаг для Udc будет взведён
volatile uint32_t Udc_Data_Ready = 0;

// Глобальная переменная для измеренной температуры
// Считывается в прерывании DMA1_Stream0
volatile uint8_t Temperature_ADC[2] = {0};
// После получения результата в прерывании DMA1_Stream0 флаг будет взведён
volatile uint32_t Temperature_Data_Ready = 0;

__attribute__((section(".RAM_D2_DMA"))) uint8_t Temp1_2_buffer[TEMP1_2_BUFF_SIZE];

void Run_Udc_Service_Collection(void)
{
	Udc_ADC = 0;
	Udc_Data_Ready = 0;
	// 1. Обязательная калибровка ADC3 для STM32H7 (выполняется при выключенном АЦП)
	if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
	{
		Error_Handler();
	}

	// 2. Очищаем возможные старые флаги статусов перед стартом
	ADC3->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR | ADC_ISR_ADRDY;

	// 3. Разрешаем прерывание по окончанию преобразования (End Of Conversion)
	ADC3->IER |= ADC_IER_EOCIE;

	// 4. Включаем сам модуль АЦП (подаем питание на аналоговую часть) и ждем готовности
	ADC3->CR |= ADC_CR_ADEN;
	while ((ADC3->ISR & ADC_ISR_ADRDY) == 0)
	{
		// Ждем установки флага готовности ADRDY (занимает несколько микросекунд)
	}

	// ВАЖНО: Бит ADSTART здесь НЕ взводим! АЦП включен, прогрет и ждет команды от TIM3.
}

void Run_Uac_Service_Collection(void)
{
	Uac_ADC = 0;
	Uac_Data_Ready = 0;

	if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
	{
	    Error_Handler();
	}

	// 2. Зачищаем старые флаги статусов
	ADC1->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR | ADC_ISR_ADRDY;

	// 3. Разрешаем прерывание только по окончанию преобразования (EOCIE)
	ADC1->IER = ADC_IER_EOCIE;

	// 4. Включаем аналоговый блок ADC1 и ждем готовности
	ADC1->CR |= ADC_CR_ADEN;
	while ((ADC1->ISR & ADC_ISR_ADRDY) == 0)
	{
	    // Ожидание готовности АЦП
	}

	// Для полной гарантии обнуляем прерывания у ADC2 (он работает только через DMA)
	ADC2->IER = 0;

}

void Run_Temp1_2_Service_Collection(void)
{
	// Буфер DMA
	Temp1_2_buffer[0] = 0;
	Temp1_2_buffer[1] = 0;
	// Буфер для хранения измеренных данных
	Temperature_ADC[0] = 0;
	Temperature_ADC[1] = 0;
	Temperature_Data_Ready = 0;

	// Обязательная калибровка ADC2 перед запуском
	if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
	{
	    Error_Handler();
	}

	// Очищаем все возможные старые флаги потока DMA1_Stream0 перед стартом
	DMA1->LIFCR = DMA1_STREAM0_CLEAR_ALL_FLAGS;

	// Запускаем ADC2 в связке с DMA (длина буфера = 2 элемента)
	// После этой функции АЦП включится и перейдет в режим ожидания триггера от TIM1
	if (HAL_ADC_Start_DMA(&hadc2, (uint32_t*)Temp1_2_buffer, 2) != HAL_OK)
	{
	    Error_Handler();
	}

	// Отключаем лишнее прерывание по половине буфера (Half-Transfer),
	// чтобы DMA не дергал процессор после первого канала, а ждал оба
	DMA1_Stream0->CR &= ~DMA_SxCR_HTIE;

	// В самом конце запускаем таймер TIM1, который начнет генерировать триггеры TRGO для ADC2
	if (HAL_TIM_Base_Start(&htim1) != HAL_OK)
	{
	    Error_Handler();
	}

}

// Функция принимает новое значение с АЦП и возвращает отфильтрованное медианой
uint8_t MedianFilter3_dc(uint8_t datum)
{
	// Буфер для хранения 3 последних измерений
	static uint8_t dcbuf[3] = {0};

    // Сдвигаем историю измерений (кольцевой буфер)
    dcbuf[0] = dcbuf[1];
    dcbuf[1] = dcbuf[2];
    dcbuf[2] = datum;

    // Быстрое дерево сравнений для поиска центрального (медианного) значения
    if (dcbuf[0] > dcbuf[1])
    {
        if (dcbuf[1] > dcbuf[2]) return dcbuf[1]; // Ряд: 0 > 1 > 2
        if (dcbuf[0] > dcbuf[2]) return dcbuf[2]; // Ряд: 0 > 2 > 1
        return dcbuf[0];                      // Ряд: 2 > 0 > 1
    }
    else
    {
        if (dcbuf[0] > dcbuf[2]) return dcbuf[0]; // Ряд: 1 > 0 > 2
        if (dcbuf[1] > dcbuf[2]) return dcbuf[2]; // Ряд: 1 > 2 > 0
        return dcbuf[1];                      // Ряд: 2 > 1 > 0
    }
}
// Функция принимает новое значение с АЦП и возвращает отфильтрованное медианой
uint8_t MedianFilter3_ac(uint8_t datum)
{
	// Буфер для хранения 3 последних измерений
	static uint8_t buf[3] = {0};

    // Сдвигаем историю измерений (кольцевой буфер)
    buf[0] = buf[1];
    buf[1] = buf[2];
    buf[2] = datum;

    // Быстрое дерево сравнений для поиска центрального (медианного) значения
    if (buf[0] > buf[1])
    {
        if (buf[1] > buf[2]) return buf[1]; // Ряд: 0 > 1 > 2
        if (buf[0] > buf[2]) return buf[2]; // Ряд: 0 > 2 > 1
        return buf[0];                      // Ряд: 2 > 0 > 1
    }
    else
    {
        if (buf[0] > buf[2]) return buf[0]; // Ряд: 1 > 0 > 2
        if (buf[1] > buf[2]) return buf[2]; // Ряд: 1 > 2 > 0
        return buf[1];                      // Ряд: 2 > 1 > 0
    }
}

void Get_Udc_ac_Values(uint8_t *Udc, uint8_t *Uac)
{
	 uint8_t tmpvaldc;
	 uint8_t tmpvalac;
	 // Входим в критическую секцию (отключаем прерывания ядра)
	 uint32_t primask_bit = __get_PRIMASK();
	 __disable_irq();

	 // Мгновенное чтение памяти без риска, что ядро переключится на другую задачу
	 tmpvaldc = Udc_ADC;
	 tmpvalac = Uac_ADC;
	 Udc_Data_Ready = 0;
	 Uac_Data_Ready = 0;
	 // Возвращаем состояние прерываний обратно
	 __set_PRIMASK(primask_bit);

	 // Пропускаем через медианный фильтр, который полностью "срежет" пиковые ЭМП-выбросы
	 *Udc = MedianFilter3_dc(tmpvaldc);
	 *Uac = MedianFilter3_ac(tmpvalac);
}

void Get_Temp1_2_Values(uint8_t *Temp1, uint8_t *Temp2)
{
	// Входим в критическую секцию (отключаем прерывания ядра)
		 uint32_t primask_bit = __get_PRIMASK();
		 __disable_irq();

		 *Temp1 = Temperature_ADC[0];
		 *Temp2 = Temperature_ADC[1];
		 Temperature_Data_Ready = 0;

		 // Возвращаем состояние прерываний обратно
		 __set_PRIMASK(primask_bit);

}

/**
  * @brief This function handles TIM3 global interrupt.
  */
void TIM3_IRQHandler(void)
{
	if (TIM3->SR & TIM_SR_UIF)
	{
		// Сбрасываем флаг таймера и очищаем конвейер Cortex-M7
		TIM3->SR = ~TIM_SR_UIF;
		(void)TIM3->SR;

		// Одновременный запуск ADC1 и ADC3
		if ((ADC1->CR & ADC_CR_ADSTART) == 0)
		{
			ADC1->CR |= ADC_CR_ADSTART;
		}

		if ((ADC3->CR & ADC_CR_ADSTART) == 0)
		{
			ADC3->CR |= ADC_CR_ADSTART;
		}
	}
}
/**
  * @brief This function handles ADC1 and ADC2 global interrupts.
  */
void ADC_IRQHandler(void)
{
	// Проверяем флаг окончания преобразования ADC1
	if (ADC1->ISR & ADC_ISR_EOC)
	{
		// Чтение регистра DR автоматически сбрасывает флаг EOC
		Uac_ADC = (uint16_t)(ADC1->DR);

		// Защита конвейера Cortex-M7 от повторного входа в ISR
		(void)ADC1->ISR;

		// Поднимаем флаг "Данные готовы"
		Uac_Data_Ready = 1;
	}
}

/**
  * @brief This function handles ADC3 global interrupt.
  */
void ADC3_IRQHandler(void)
{
	ADC_Start_Stop = 1;
	// Проверяем флаг окончания регулярного преобразования (EOC)
	if (ADC3->ISR & ADC_ISR_EOC)
	{
		if(Udc_Data_Ready == 0)
		{
			// Чтение регистра DR автоматически сбрасывает флаг EOC в железе!
			Udc_ADC = (uint8_t)(ADC3->DR);
			// Поднимаем флаг "Данные готовы"
			Udc_Data_Ready = 1;
		}

		// Делаем холостое чтение ISR для защиты конвейера Cortex-M7 от повторного входа
		(void)ADC3->ISR;
	}
}
