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


// Мы ограничены пином подключенным к ADC3, значит вынуждены работать с доменом D3
__attribute__((section(".RAM_D3_ADC"))) uint8_t Udc3_buffer[Udc_BUFFER_SIZE];
// ADC1 и 2 находятся в домене D2. Наша память выделена там и кэш отключен
__attribute__((section(".RAM_D2_DMA"))) uint8_t AI1_2_buffer[AI1_2_BUFF_SIZE];
__attribute__((section(".RAM_D2_DMA"))) uint8_t Temp1_2_buffer[TEMP1_2_BUFF_SIZE];

void Run_Udc_Service_Collection(void)
{
	if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_CALIB_OFFSET_LINEARITY, ADC_SINGLE_ENDED) != HAL_OK) {
	  Error_Handler();     /* Ошибка калибровки */ }

	memset(Udc3_buffer, 0, Udc_BUFFER_SIZE);

	// Запускаем АЦП в режиме DMA с байтовым буфером
	if (HAL_ADC_Start_DMA(&hadc3, (uint32_t*)Udc3_buffer, Udc_BUFFER_SIZE) != HAL_OK) {
		Error_Handler(); }
}

void Run_AI1_2_Service_Collection(void)
{
	// Принудительно очищаем и сбрасываем стрим DMA для ADC1
	DMA1_Stream2->CR &= ~DMA_SxCR_EN;
	while (DMA1_Stream2->CR & DMA_SxCR_EN);	// Небольшая пауза в пару тактов для применения предыдущей строки

	DMA1->LIFCR = DMA1_STREAM2_CLEAR_ALL_FLAGS;

	memset(AI1_2_buffer, 0, sizeof(AI1_2_buffer));
	// сброс флагов статуса Overrun, End of Sequence и End of Conversion
	ADC1->ISR = ISR_FLAGS;

	if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET_LINEARITY, ADC_SINGLE_ENDED) != HAL_OK) {
		Error_Handler();     /* Ошибка калибровки */ }

	// Запускаем АЦП по DMA. Размер указываем 4 (полный размер Circular буфера)
	if (HAL_ADC_Start_DMA(&hadc1, (uint32_t*)AI1_2_buffer, AI1_2_BUFF_SIZE) != HAL_OK) {
		Error_Handler(); }
	// Прямая команда на запуск процесса преобразования (оцифровки) для ADC. "Взвод курка"
	// Этим трюком мы обходим возможную ситуацию Overrun. HAL_ADC_Start_DMA это не умеет.
	SET_BIT(hadc1.Instance->CR, ADC_CR_ADSTART);

}

void Run_Temp1_2_Service_Collection(void)
{
	// Принудительно очищаем и сбрасываем стрим DMA для ADC2
	DMA1_Stream3->CR &= ~DMA_SxCR_EN;
	while (DMA1_Stream3->CR & DMA_SxCR_EN);	// Небольшая пауза в пару тактов для применения предыдущей строки

	DMA1->LIFCR = DMA1_STREAM3_CLEAR_ALL_FLAGS;

	memset(Temp1_2_buffer, 0, sizeof(Temp1_2_buffer));
	// сброс флагов статуса Overrun, End of Sequence и End of Conversion
	ADC2->ISR = ISR_FLAGS;

	if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_CALIB_OFFSET_LINEARITY, ADC_SINGLE_ENDED) != HAL_OK) {
		Error_Handler();     /* Ошибка калибровки */ }

	// Запускаем АЦП по DMA. Размер указываем 4 (полный размер Circular буфера)
	if (HAL_ADC_Start_DMA(&hadc2, (uint32_t*)Temp1_2_buffer, TEMP1_2_BUFF_SIZE) != HAL_OK) {
		Error_Handler(); }
	// Прямая команда на запуск процесса преобразования (оцифровки) для ADC. "Взвод курка"
	// Этим трюком мы обходим возможную ситуацию Overrun. HAL_ADC_Start_DMA это не умеет.
	SET_BIT(hadc2.Instance->CR, ADC_CR_ADSTART);

	if (HAL_TIM_Base_Start(&htim1) != HAL_OK) {
			Error_Handler(); }
}

uint8_t Get_Udc_Value(void)
{
	// Атомарно забираем значение аппаратного счетчика BDMA
	// (Используем синтаксис HAL для получения указателя на регистры текущего канала)
	uint32_t cndtr = ((BDMA_Channel_TypeDef *)hadc3.DMA_Handle->Instance)->CNDTR;

	// Если cndtr = 1, то 2 - 1 = 1, но нам нужен индекс 0.
	// Корректная формула: cndtr & 1 (выделяем младший бит).
	// Если cndtr = 2 (0b10) -> индекс 0. Если cndtr = 1 (0b01) -> индекс 1.
	return Udc3_buffer[cndtr & 1];
}

void Get_AI1_2_Values(uint8_t *AI1, uint8_t *AI2)
{
// Атомарно считываем аппаратный счетчик DMA1.
// В режиме Circular на 4 элемента он циклически уменьшается: 4 -> 3 -> 2 -> 1 -> 4...
   uint32_t ndtr = ((DMA_Stream_TypeDef *)hadc1.DMA_Handle->Instance)->NDTR;

// Без ветвления по битовой маске определяем стабильную половину буфера.
// Если NDTR равен 4 или 3 - DMA пишет в начало буфера (ячейки 0 или 1). Значит, хвост (2 и 3) стабилен!
// Если NDTR равен 2 или 1 - DMA пишет в хвост буфера (ячейки 2 или 3). Значит, начало (0 и 1) стабильно!
// Проверка (ndtr > 2) без if/else превращается в сдвиг и маску индекса:
   uint32_t stable_index = (ndtr >> 1) & 2; // Даст 2 (если ndtr=4,3) или 0 (если ndtr=2,1)

// Копируем неискаженные значения
   *AI1 = AI1_2_buffer[stable_index];     // Канал 16
   *AI2 = AI1_2_buffer[stable_index + 1]; // Канал 17
}

void Get_Temp1_2_Values(uint8_t *Temp1, uint8_t *Temp2)
{
// Атомарно считываем аппаратный счетчик DMA1.
// В режиме Circular на 4 элемента он циклически уменьшается: 4 -> 3 -> 2 -> 1 -> 4...
   uint32_t ndtr = ((DMA_Stream_TypeDef *)hadc2.DMA_Handle->Instance)->NDTR;

// Без ветвления по битовой маске определяем стабильную половину буфера.
// Если NDTR равен 4 или 3 - DMA пишет в начало буфера (ячейки 0 или 1). Значит, хвост (2 и 3) стабилен!
// Если NDTR равен 2 или 1 - DMA пишет в хвост буфера (ячейки 2 или 3). Значит, начало (0 и 1) стабильно!
// Проверка (ndtr > 2) без if/else превращается в сдвиг и маску индекса:
   uint32_t stable_index = (ndtr >> 1) & 2; // Даст 2 (если ndtr=4,3) или 0 (если ndtr=2,1)

// Копируем неискаженные значения
   *Temp1 = Temp1_2_buffer[stable_index];     // Канал 14
   *Temp2 = Temp1_2_buffer[stable_index + 1]; // Канал 15
}
