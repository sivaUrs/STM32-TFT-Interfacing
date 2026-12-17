/*
 * rng.c - STM32F407 hardware True Random Number Generator (bare metal)
 *
 * RM0090, chapter 24 (RNG):
 *  - RNG clock = PLL48CLK (PLL "Q" output), must be <= 48 MHz
 *  - a new 32-bit random value is ready every 40 RNG clock cycles (DRDY)
 *  - SECS = seed error (bad entropy), CECS = clock error (RNG clock too slow)
 */
#include "stm32f407xx.h"
#include "reg_util.h"
#include "rng.h"

void rng_init(void)
{
	REG_SET_BIT(RCC->AHB2ENR, RCC_AHB2ENR_RNGEN_Pos);   /* clock to the RNG peripheral */
	REG_CLR_BIT(RNG->CR, RNG_CR_IE_Pos);                /* polling, no interrupt       */
	REG_SET_BIT(RNG->CR, RNG_CR_RNGEN_Pos);             /* start the generator         */
}

/* Seed error recovery as described in RM0090: clear SEIS, restart the RNG. */
static void rng_recover(void)
{
	REG_CLR_BIT(RNG->SR, RNG_SR_SEIS_Pos);
	REG_CLR_BIT(RNG->SR, RNG_SR_CEIS_Pos);
	REG_CLR_BIT(RNG->CR, RNG_CR_RNGEN_Pos);
	REG_SET_BIT(RNG->CR, RNG_CR_RNGEN_Pos);
}

bool rng_read(uint32_t *value)
{
	uint32_t timeout = 100000U;

	while(!REG_READ_BIT(RNG->SR, RNG_SR_DRDY_Pos))
	{
		if(REG_READ_BIT(RNG->SR, RNG_SR_SECS_Pos) || REG_READ_BIT(RNG->SR, RNG_SR_CECS_Pos))
		{
			rng_recover();
			return false;
		}
		if(--timeout == 0U)         /* RNG not clocked? (check PLLQ / RNGEN) */
			return false;
	}

	*value = RNG->DR;               /* reading DR clears DRDY */

	if(*value == 0U)                /* never trust an all-zero word after an error */
		return false;

	return true;
}

uint32_t rng_get(void)
{
	uint32_t v;
	while(!rng_read(&v))
		;                           /* retry until a valid value is produced */
	return v;
}

/* Unbiased value in [min, max] (rejects the uneven tail instead of using plain %). */
uint32_t rng_range(uint32_t min, uint32_t max)
{
	uint32_t span = max - min + 1U;
	if(span == 0U)                  /* full 32-bit range */
		return rng_get();

	uint32_t limit = UINT32_MAX - (UINT32_MAX % span);
	uint32_t v;
	do {
		v = rng_get();
	} while(v >= limit);

	return min + (v % span);
}
