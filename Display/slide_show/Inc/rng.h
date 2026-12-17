/*
 * rng.h - STM32F407 hardware True Random Number Generator (bare metal)
 *
 * Needs the PLL "Q" output = 48 MHz (PLLQ = 7 with VCO = 336 MHz),
 * set in SystemClockSetup() while the PLL is off.
 */
#ifndef RNG_H_
#define RNG_H_

#include <stdint.h>
#include <stdbool.h>

void     rng_init(void);                 /* enable clock + RNG                       */
bool     rng_read(uint32_t *value);      /* false on seed/clock error (value invalid) */
uint32_t rng_get(void);                  /* blocking: always returns a fresh value   */
uint32_t rng_range(uint32_t min, uint32_t max);   /* uniform value in [min, max]     */

#endif /* RNG_H_ */
