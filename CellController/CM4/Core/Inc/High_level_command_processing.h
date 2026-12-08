/*
 * High_level_command_processing.h
 *
 *  Created on: Dec 4, 2026
 *      Author: Nuh
 */

#ifndef INC_HIGH_LEVEL_COMMAND_PROCESSING_H_
#define INC_HIGH_LEVEL_COMMAND_PROCESSING_H_

typedef struct {
    uint32_t rising;   // Первым читается TIM2->CCR3
    uint32_t falling;  // Вторым читается TIM2->CCR4
} tim2_capture_pair_t;

#define BUF_PAIRS 16U
#define BUF_MASK  (BUF_PAIRS - 1U) // 0x0F

extern __attribute__((section(".RAM_CLOCK"), aligned(4))) volatile tim2_capture_pair_t dma_buf[BUF_PAIRS];

#endif /* INC_HIGH_LEVEL_COMMAND_PROCESSING_H_ */
