/*
 * systick.c - 1 ms time base from the Cortex-M4 SysTick timer (bare metal)
 */
#include "systick.h"

#define SYST_CSR   (*(volatile uint32_t *)0xE000E010UL)  /* control and status */
#define SYST_RVR   (*(volatile uint32_t *)0xE000E014UL)  /* reload value       */
#define SYST_CVR   (*(volatile uint32_t *)0xE000E018UL)  /* current value      */

#define SYST_CSR_ENABLE     (1UL << 0)
#define SYST_CSR_TICKINT    (1UL << 1)
#define SYST_CSR_CLKSOURCE  (1UL << 2)                   /* processor clock    */

#define CPU_CLOCK_HZ  168000000UL
#define TICK_HZ       1000UL

static volatile uint32_t s_ms;

void systick_init(void)
{
	SYST_CSR = 0;
	SYST_RVR = (CPU_CLOCK_HZ / TICK_HZ) - 1UL;           /* 167999: fits in 24 bits */
	SYST_CVR = 0;
	SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_TICKINT | SYST_CSR_ENABLE;
}

uint32_t millis(void)
{
	return s_ms;                                         /* 32-bit read is atomic   */
}

void SysTick_Handler(void)
{
	s_ms++;
}
