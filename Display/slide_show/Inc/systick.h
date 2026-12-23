/*
 * systick.h - 1 ms time base from the Cortex-M4 SysTick timer (bare metal)
 */
#ifndef INC_SYSTICK_H_
#define INC_SYSTICK_H_

#include <stdint.h>

void systick_init(void);        /* call after the 168 MHz clock is running */

/* Milliseconds since systick_init(). Wraps after ~49 days; compare times with
 * (now - start) >= period, which stays correct across the wrap. */
uint32_t millis(void);

#endif /* INC_SYSTICK_H_ */
