/*
 * Packet_data_transmission.h
 *
 *  Created on: 26 июн. 2026 г.
 *      Author: oav
 */

#ifndef INC_PACKET_DATA_TRANSMISSION_H_
#define INC_PACKET_DATA_TRANSMISSION_H_


#define DMA1_STREAM1_CLEAR_ALL_FLAGS (DMA_LIFCR_CTCIF1 | DMA_LIFCR_CHTIF1 | DMA_LIFCR_CTEIF1 | DMA_LIFCR_CDMEIF1 | DMA_LIFCR_CFEIF1)

#define TX_PACKET_LENGTH 12+1  // Пакет состоит из 3 инфобайт (по 4 импульса каждый) + стоп импульс ШИМ

#define TIM4_PRESCALER  1   // 200МГц/2 = 100МГц ровно выбираем для удобства вычислений
#define TIM4_PWM_BASE   199 // на 100 МГц это даёт базу в 2мкСек (10nS за 1 тик таймера)
// Коэффициент пересчета: 2-битное значение (0..3) превращаем в скважность 20%,30%,40%,50%
#define PWM_00 40   // 40 тиков по 10nS дадут 400nS на базе 2000nS, т.е. 20%
#define PWM_01 60
#define PWM_10 80
#define PWM_11 100


// Нужно передавать пакет с измеренными аналоговыми данными 1 раз в 10 мкСек
#define PACKET_SENDING_PERIOD	30	// В микросекундах
// Частота тактирования шины таймеров в устройстве 200 МГц. Предделитель 2.
#define TIM7_PRESCALER	1		// 200МГц/2 = 100МГц ровно выбираем для удобства вычислений
#define SEND_DATA_PERIOD		((PACKET_SENDING_PERIOD * 100) - 1)

// Структура нашего кастомного протокола для передачи
typedef struct {
    uint16_t Udc[4];	// Сигнал Udc (срез на момент прерывания) пока 100 кГц
    uint16_t Uac[4];	// Измерения напряжения на полюсах (Одновременно с Udc)
    uint16_t Temp[4];	// Измерения температуры (Отправлять максимальную из 2-х)
    uint16_t stop;     // Маркер конца пакета. всегда 0 (Обязателен для остановки PWM)
} Packet_t;


// 1. Объявляем таблицу (перекодируем 2 бита в ширину)
static const uint8_t PWM_LUT[4] = {
    [0x00] = PWM_00,  // Если байт равен 00, вернется 20
    [0x01] = PWM_01,  // Если байт равен 01, вернется 30
    [0x02] = PWM_10,  // Если байт равен 10, вернется 40
    [0x03] = PWM_11,  // Если байт равен 11, вернется 50
};

void Init_Data_transmission(void);
void Send_Data_Packet_PWM(void);

#endif /* INC_PACKET_DATA_TRANSMISSION_H_ */
