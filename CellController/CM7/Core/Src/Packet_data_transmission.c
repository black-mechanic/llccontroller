/*
 * Packet_data_transmission.c
 *
 *  Created on: 26 июн. 2026 г.
 *      Author: oav
 */

/* Здесь будет формироваться пакет с намерянными данными и по пинку от таймера отправляться в канал */

#include "main.h"
#include "tim.h"
#include "stm32h7xx.h"
#include <string.h>
#include "Packet_data_transmission.h"
#include "ADC_data_collection.h"

// Сюда пишем готовые значения для регистра CCR таймера
__attribute__((section(".RAM_D2_DMA"))) Packet_t pwm_tx_buffer;

// этим конвертируем байт данных сначала в 2-х битовые величины потом в ширину импульса для передачи
__attribute__((always_inline)) static inline void Convert_Data_to_WPulse(uint8_t var, uint16_t *buf);


void Init_Data_transmission(void)
{
// Готовим автомат передачи пакета. При взводе бита DMA1_Stream1->CR он будет выдан в шину в виде пакета импульсов разной ширины
	pwm_tx_buffer.stop = 0x00;	// Как оказалось для нормальной работы DMA->PWM последний импульс должен быть равен 0. Будет вроде Стоп-бита.

	DMA1_Stream1->CR &= ~DMA_SxCR_EN;					// Принудительно выключаем DMA стрим для безопасной первичной настройки
	while (DMA1_Stream1->CR & DMA_SxCR_EN);				// Ждем один такт, пока аппаратно очистится бит активности

	// ЗАПИСЫВАЕМ СТАТИЧНЫЕ АДРЕСА (Они больше никогда не изменятся)
	DMA1_Stream1->PAR  = (uint32_t)&TIM4->CCR4; 		// Направление: в регистр скважности TIM4 CH4
	DMA1_Stream1->M0AR = (uint32_t)&pwm_tx_buffer;		// Источник: адрес нашего некэшируемого буфера RAM_D2_DMA

	// ВКЛЮЧАЕМ АППАРАТНЫЕ ТРИГГЕРЫ НА СТОРОНЕ ТАЙМЕРА
	SET_BIT(TIM4->DIER, TIM_DIER_UDE);                // Разрешаем TIM4 дергать DMA по событию Update
	TIM4->CCER |= TIM_CCER_CC4E;                      // Активируем выход ШИМ на физическом пине PD15
	// Включаем сам счетчик таймера. Он будет тикать вхолостую на частоте 2 МГц.
	// ШИМ на ножке не появится, пока мы не взведем DMA, так как регистр CCR4 по умолчанию пуст.
    TIM4->CR1 |= TIM_CR1_CEN;

// Готовим таймер по прерыванию которого будет запущен процесс сбора и отправки данных
    // Включаем тактование TIM7 (находится на шине APB1)
    RCC->APB1LENR |= RCC_APB1LENR_TIM7EN;
    // Проверим и дождемся включения тактования (простой барьер)
    __DSB();
    // Настройка предделителя и периода
    TIM7->PSC = TIM7_PRESCALER;	  	// Частота таймера = F_clk / prescaler
    TIM7->ARR = TIM7_CNT;			// Период срабатывания в тиках
    // Разрешаем прерывание по обновлению (Update Interrupt)
    TIM7->DIER |= TIM_DIER_UIE;
    // Настройка NVIC для ядра M7 + Задаем приоритет (например, 5)
    NVIC_SetPriority(TIM7_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 5, 0));
    // Включаем прерывание в NVIC
    NVIC_EnableIRQ(TIM7_IRQn);
    // Включаем сам таймер
    TIM7->CR1 |= TIM_CR1_CEN;
}

void Send_Data_Packet_PWM(void)
{
// Собрать данные и закодировать для ШИМ
	uint8_t Udc = Get_Udc_Value();
	my_graph_byte = Udc;
	//send_byte_to_graph();
	Convert_Data_to_WPulse(Udc, &pwm_tx_buffer.Udc[0]);

// Формируем буфер со значением тока
	uint8_t AI1, AI2;
	Get_AI1_2_Values(&AI1, &AI2);
	Convert_Data_to_WPulse(AI1, &pwm_tx_buffer.AI_1[0]);
// Температура
	uint8_t Temp1, Temp2;
	Get_Temp1_2_Values(&Temp1, &Temp2);
	uint8_t MaxTemp = (Temp1 > Temp2) ? Temp1 : Temp2;
	Convert_Data_to_WPulse(MaxTemp, &pwm_tx_buffer.Temp[0]);

// Буфер сформирован. Что бы там ни было - Передать по оптике
	// Очищаем флаги прерываний предыдущего трансфера (успех/ошибки) для Stream 1.
	// Если этого не сделать, DMA посчитает, что прошлая операция еще не завершена, и не запустится.
	DMA1->LIFCR = DMA1_STREAM1_CLEAR_ALL_FLAGS;

	// Записываем количество 16-битных слов, которые нужно выстрелить прямо сейчас.
	// (Регистр NDTR можно перезаписывать только когда стрим гарантированно выключен,
	// а режим Normal выключает его сам по окончании передачи).
	DMA1_Stream1->NDTR = TX_PACKET_LENGTH;

	// Команда "ОГОНЬ!". Включаем DMA стрим обратно.
	// Контроллер мгновенно подхватит настройки и начнет выдавать пакет.
	DMA1_Stream1->CR |= DMA_SxCR_EN;
}

// Закодировать для ШИМ
__attribute__((always_inline)) static inline void Convert_Data_to_WPulse(uint8_t var, uint16_t *buf)
{
// Выделяем каждые 2 бита и сразу получаем готовые индексы для LUT (значения от 0 до 3)
	uint8_t val0 =  var & 0x03;			// Младшие 2 бита (биты 0-1)
	uint8_t val1 = (var >> 2) & 0x03;	// Следующие 2 бита (биты 2-3)
	uint8_t val2 = (var >> 4) & 0x03;	// Следующие 2 бита (биты 4-5)
	uint8_t val3 =  var >> 6;			// Старшие 2 бита (биты 6-7, маска & 0x03 не нужна)

	buf[0] = PWM_LUT[val0];
	buf[1] = PWM_LUT[val1];
	buf[2] = PWM_LUT[val2];
	buf[3] = PWM_LUT[val3];
}

void TIM7_IRQHandler(void)
{
    // Проверяем, что прерывание вызвано флагом обновления (UIF)
    if (TIM7->SR & TIM_SR_UIF)
    {
        // ВАЖНО: Сбрасываем флаг прерывания
        TIM7->SR = ~TIM_SR_UIF;
        Send_Data_Packet_PWM();
        // Чтение регистра после сброса (требуется для STM32H7,
        // чтобы конвейер успел обработать сброс флага до выхода из ISR)
        (void)TIM7->SR;
    }
}
