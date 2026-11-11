/*
 * ADC_data_collection.h
 *
 *  Created on: 26 июн. 2026 г.
 *      Author: oav
 */

#ifndef INC_ADC_DATA_COLLECTION_H_
#define INC_ADC_DATA_COLLECTION_H_

// сброс всех флагов прерываний и статуса для конкретного потока (Stream) контроллера DMA1.
#define DMA1_STREAM0_CLEAR_ALL_FLAGS (DMA_LIFCR_CTCIF0 | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CFEIF0)

// Флаги статуса Overrun, End of Sequence и End of Conversion для регистра ADC1->ISR
#define ISR_FLAGS (ADC_ISR_OVR | ADC_ISR_EOS | ADC_ISR_EOC)


#define ADC_UDC_PERIOD 499	// Таймеру задана частота 200/2 = 100 МГц. Считая до 500 получаем задержку опроса ADC3 5 мкСек


#define ADC_AI_PERIOD 999	// Таймеру задана частота 200/2 = 100 МГц. Добиваемся синфазной работы с Udc
#define AI1_2_BUFF_SIZE 4

#define ADC_TEMP_PERIOD 999	// Таймеру задана частота 200/2000 = 100 кГц. Считая до 1000 получаем период опроса ADC2 10мСек
#define TEMP1_2_BUFF_SIZE 2

extern volatile uint8_t Uac_ADC;
extern volatile uint32_t Uac_Data_Ready;
extern volatile uint8_t Udc_ADC;
extern volatile uint32_t Udc_Data_Ready;
extern volatile uint8_t Temperature_ADC[2];
extern volatile uint32_t Temperature_Data_Ready;
extern uint8_t Temp1_2_buffer[TEMP1_2_BUFF_SIZE];

// Все требуемые сервисы проинициализированы в main функциями автоматически сгенерированными в CubeMX
// Здесь только старт ADC3
void Run_Udc_Service_Collection(void);
// Тоже для остальных величин
void Run_Uac_Service_Collection(void);

void Run_Temp1_2_Service_Collection(void);

void Get_Udc_ac_Values(uint8_t *Udc, uint8_t *Uac);
void Get_Temp1_2_Values(uint8_t *Temp1, uint8_t *Temp2);

#endif /* INC_ADC_DATA_COLLECTION_H_ */
