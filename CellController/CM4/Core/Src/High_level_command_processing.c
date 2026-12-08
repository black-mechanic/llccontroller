/*
 * High_level_command_processing.c
 *
 *  Created on: Dec 4, 2026
 *      Author: Nuh
 */


#include "main.h"
#include "High_level_command_processing.h"

// Значения для команд 10, 20, 30, 40 и 50. Команды для значений 10 и менее, а также 60 и более игнорируются (не исполняются)
const uint32_t portj_masks[6] = {0, GPIO_SET_PJ8_1, GPIO_SET_PJ8_0, GPIO_SET_PJ8_1, GPIO_SET_PJ8_0, 0};
const uint32_t porte_masks[6] = {0, GPIO_SET_PE9_0, GPIO_SET_PE9_1, GPIO_SET_PE9_1, GPIO_SET_PE9_0, 0};

// Размещаем строго по адресу 0x30040000 (RAM_CLOCK)
__attribute__((section(".RAM_CLOCK"), aligned(4))) volatile tim2_capture_pair_t dma_buf[BUF_PAIRS] = {0};

__attribute__((section(".RAM_CLOCK"), aligned(4))) volatile tim2_capture_pair_t test_buf[1000];
__attribute__((section(".RAM_CLOCK"), aligned(4))) volatile uint32_t p_width[1000] = {0};
volatile uint32_t pw_counter = 0;


#pragma GCC push_options
#pragma GCC optimize ("O0")

__attribute__((section(".RamFunc")))
void EXTI15_10_IRQHandler(void)
{
    if (__builtin_expect(EXTI->C2PR1 & EXTI_PR1_PR11, 1))
    {
        // 1. Сбрасываем флаг прерывания клока PB11
        EXTI->C2PR1 = EXTI_PR1_PR11;

        // 2. Читаем счётчик оставшихся слов DMA1_Stream2 (от 32 до 1).
        //    Сдвиг вправо на 1 (>> 1) переводит счётчик слов в счётчик завершённых пар (16..1).
        uint32_t pairs_left = DMA1_Stream2->NDTR >> 1;
        // Или от Perplexity
        // uint32_t pairs_left = (DMA1_Stream2->NDTR + 1U) >> 1;
        uint32_t idx        = (BUF_PAIRS - pairs_left - 1U) & BUF_MASK;

        // 3. Читаем гарантированно парные значения одного импульса
        uint32_t rising      = dma_buf[idx].rising;
        uint32_t falling     = dma_buf[idx].falling;
        uint32_t pulse_width = falling - rising;

        test_buf[pw_counter].rising = rising;
        test_buf[pw_counter].falling = falling;
        p_width[pw_counter] = pulse_width;
        pw_counter++;
        if(pw_counter == 1000){
        	__NOP();
        	pw_counter = 0;
        }

        // 4. Классификация ширины (пороги 15, 25, 35, 45 под 100 МГц)
        uint32_t mask_bits = ((pulse_width >= 5U)  << 0) |
                             ((pulse_width >= 15U) << 1) |
                             ((pulse_width >= 25U) << 2) |
                             ((pulse_width >= 35U) << 3) |
                             ((pulse_width >= 45U) << 4);

        uint32_t next_state = 31U - __CLZ(mask_bits);
        uint32_t is_valid   = (pulse_width >= 15U) && (pulse_width <= 55U);

        if (__builtin_expect(is_valid, 1))
        {
            GPIOE->BSRR = porte_masks[next_state];
            GPIOJ->BSRR = portj_masks[next_state];
        }

        // 5. Запускаем одиночный отсчёт TIM3 (15 мкс до АЦП на ядре M7)
        //TIM3->CNT = 0;
        //TIM3->CR1 |= TIM_CR1_CEN;
    }
}

#pragma GCC pop_options
