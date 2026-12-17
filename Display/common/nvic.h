/*
 * nvic.h
 *
 *  Created on: 1 Dec 2026
 *      Author: Sivaprakash
 */

#ifndef INC_NVIC_H_
#define INC_NVIC_H_

/* nvic.h - minimal NVIC access for Cortex-M4 (no CMSIS needed) */
#include <stdint.h>

#define NVIC_ISER_BASE  ((volatile uint32_t *)0xE000E100UL)  /* set-enable   */
#define NVIC_ICER_BASE  ((volatile uint32_t *)0xE000E180UL)  /* clear-enable */
#define NVIC_IPR_BASE   ((volatile uint8_t  *)0xE000E400UL)  /* priority, 1 byte per IRQ */

static inline void nvic_enable_irq(uint32_t irqn)
{
    NVIC_ISER_BASE[irqn >> 5] = 1UL << (irqn & 31U);
}

static inline void nvic_disable_irq(uint32_t irqn)
{
    NVIC_ICER_BASE[irqn >> 5] = 1UL << (irqn & 31U);
}

/* prio 0..15 (0 = highest). F407 implements only the top 4 bits of each byte. */
static inline void nvic_set_priority(uint32_t irqn, uint32_t prio)
{
    NVIC_IPR_BASE[irqn] = (uint8_t)(prio << 4);
}

#endif /* INC_NVIC_H_ */
