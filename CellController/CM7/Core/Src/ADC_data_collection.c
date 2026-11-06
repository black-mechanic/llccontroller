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

// Функция принимает новое значение с АЦП и возвращает отфильтрованное медианой
uint8_t MedianFilter3(uint8_t datum)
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

uint8_t Get_Udc_Value(void)
{
	 uint8_t val0, val1;

	    // Входим в критическую секцию (отключаем прерывания ядра)
	    uint32_t primask_bit = __get_PRIMASK();
	    __disable_irq();

	    // Мгновенное чтение памяти без риска, что ядро переключится на другую задачу
	    val0 = Udc3_buffer[0];
	    val1 = Udc3_buffer[1];

	    // Возвращаем состояние прерываний обратно
	    __set_PRIMASK(primask_bit);

	    // Получаем сглаженное значение на 2-х значениях буфера DMA
	    uint8_t smooth_out = ((val0 + val1) >> 1);
	    // Пропускаем через медианный фильтр, который полностью "срежет" пиковые ЭМП-выбросы
	    return MedianFilter3(smooth_out);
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
