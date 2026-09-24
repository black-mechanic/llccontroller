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

// Коэффициент пересчета: 2-битное значение (0..3) превращаем в скважность 20,30,40,50
#define PWM_00 20
#define PWM_01 30
#define PWM_10 40
#define PWM_11 50


// Нужно передавать пакет с измеренными аналоговыми данными 1 раз в 10 мкСек
#define PACKET_SENDING_PERIOD	15	// В микросекундах
// Частота тактирования шины таймеров в устройстве 200 МГц. Значит:
#define TIM7_PRESCALER	1		// 200МГц/2 = 100МГц ровно выбираем для удобства вычислений
#define TIM7_CNT		((PACKET_SENDING_PERIOD * 100) - 1)	//  100МГц/1000 = 1 раз в 10 мкСек

// Структура нашего кастомного протокола для передачи
typedef struct {
    uint16_t Udc[4];	// Сигнал Udc (срез на момент прерывания) пока 100 кГц
    uint16_t AI_1[4];	// Измерения токов (Одновременно с Udc)
    uint16_t Temp[4];	// Измерения температуры (Отправлять максимальную из 2-х)
    uint16_t stop;     // Маркер конца пакета. всегда 0 (Обязателен для остановки PWM)
} Packet_t;

//typedef struct {
//    uint16_t type;   // Маркер типа пакета (от 0 для Udc, до 4 для T)
//    uint16_t value[4];
//    uint16_t stop;     // Маркер конца пакета
//} Packet_t;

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
