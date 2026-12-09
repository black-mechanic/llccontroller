/*
 * Halt_logic.h
 *
 *  Created on: 30 июн. 2026 г.
 *      Author: oav
 */

#ifndef INC_HALT_LOGIC_H_
#define INC_HALT_LOGIC_H_

extern volatile uint8_t exti_events_flags;

/* Определения битовых масок (пример) */

#define FLAG_FOut1    (1U << 0)
#define FLAG_FOut2    (1U << 1)
#define FLAG_NTC       (1U << 2)
#define FLAG_Is       (1U << 3)
#define FLAG_Udc      (1U << 4)

void Check_Initial_Faults(void);
void Block_MCU_Pin(void);

#endif /* INC_HALT_LOGIC_H_ */
