/*
 * ADC_data_collection.h
 *
 *  Created on: 26 июн. 2026 г.
 *      Author: oav
 */

#ifndef INC_ADC_DATA_COLLECTION_H_
#define INC_ADC_DATA_COLLECTION_H_

// сброс всех флагов прерываний и статуса для конкретного потока (Stream) контроллера DMA1.
#define DMA1_STREAM2_CLEAR_ALL_FLAGS (DMA_LIFCR_CTCIF2 | DMA_LIFCR_CHTIF2 | DMA_LIFCR_CTEIF2 | DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CFEIF2)
#define DMA1_STREAM3_CLEAR_ALL_FLAGS (DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3)

// Флаги статуса Overrun, End of Sequence и End of Conversion для регистра ADC1->ISR
#define ISR_FLAGS (ADC_ISR_OVR | ADC_ISR_EOS | ADC_ISR_EOC)


#define ADC_UDC_PERIOD 999	// Таймеру задана частота 200/2 = 100 МГц. Считая до 1000 получаем период опроса ADC3 10мкСек
#define Udc_BUFFER_SIZE 2

#define ADC_AI_PERIOD 999	// Таймеру задана частота 200/2 = 100 МГц. Добиваемся синфазной работы с Udc
#define AI1_2_BUFF_SIZE 4

#define ADC_TEMP_PERIOD 999	// Таймеру задана частота 200/2000 = 100 кГц. Считая до 1000 получаем период опроса ADC2 10мСек
#define TEMP1_2_BUFF_SIZE 4

// Все требуемые сервисы проинициализированы в main функциями автоматически сгенерированными в CubeMX
// Здесь только старт ADC3, BDMA и TIM3
void Run_Udc_Service_Collection(void);
// Автоматическое получение измеренной величины из незанятой связкой ADC3->BDMA в данный момент ячейки
uint8_t Get_Udc_Value(void);

// Тоже для остальных величин
void Run_AI1_2_Service_Collection(void);
void Get_AI1_2_Values(uint8_t *AI1, uint8_t *AI2);

void Run_Temp1_2_Service_Collection(void);
void Get_Temp1_2_Values(uint8_t *Temp1, uint8_t *Temp2);

#endif /* INC_ADC_DATA_COLLECTION_H_ */
