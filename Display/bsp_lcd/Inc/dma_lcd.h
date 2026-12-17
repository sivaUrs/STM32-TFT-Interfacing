#ifndef __DMA_LCD__H___
#define __DMA_LCD__H___

#include "stm32f407xx.h"

#define DMA_LCD_STREAM  DMA1_Stream4_BASE
#define DMA_LCD 		DMA1_BASE
#define SPI SPI2

void dma_lcd_init();
void dma_lcd_transfer_configure(const uint8_t *buffer8, uint32_t len);


#endif /* __DMA_LCD__H___ */
