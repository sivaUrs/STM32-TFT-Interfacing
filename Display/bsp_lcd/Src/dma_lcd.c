#include "nvic.h"
#include "reg_util.h"
#include "dma_lcd.h"
#include "bsp_lcd.h"
#include <stdbool.h>

static volatile uint8_t s_half;
volatile bool dma_done = true;
volatile bool dma_error = false;

void dma_lcd_init()
{
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN; //enable clock for DMA1

	DMA_Stream_TypeDef *DmaLcdStream =  (DMA_Stream_TypeDef *)DMA1_Stream4_BASE;

	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_EN_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_DMEIE_Pos);
	REG_SET_BIT(DmaLcdStream->CR, DMA_SxCR_TEIE_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_HTIE_Pos);
	REG_SET_BIT(DmaLcdStream->CR, DMA_SxCR_TCIE_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_PFCTRL_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x1U, DMA_SxCR_DIR_Msk,DMA_SxCR_DIR_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_CIRC_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_PINC_Pos);
	REG_SET_BIT(DmaLcdStream->CR, DMA_SxCR_MINC_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x1U, DMA_SxCR_PSIZE_Msk ,DMA_SxCR_PSIZE_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x1U, DMA_SxCR_MSIZE_Msk ,DMA_SxCR_MSIZE_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_PINCOS_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x1U,DMA_SxCR_PL_Msk, DMA_SxCR_PL_Pos);
	REG_SET_BIT(DmaLcdStream->CR, DMA_SxCR_DBM_Pos);
	REG_CLR_BIT(DmaLcdStream->CR, DMA_SxCR_CT_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x0, DMA_SxCR_PBURST_Msk, DMA_SxCR_PBURST_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x0, DMA_SxCR_MBURST_Msk, DMA_SxCR_MBURST_Pos);
	REG_SET_FIELD(DmaLcdStream->CR, 0x0, DMA_SxCR_CHSEL_Msk, DMA_SxCR_CHSEL_Pos);

}

void dma_lcd_transfer_configure(const uint8_t *buffer8, uint32_t len)
{
	/* For 240X320 display, There are totally 76800 pixels.
	 * It is going to be transmitted via dma channel 1.
	 * DMA is configured in Double Buffer mode.
	 * As single DMA stream transfer is only the maximum of 65535 times,
	 * the double booster mode is activated and the total 76800 pixels
	 * are going to be transmitted as 2 parts and 38400 each. As the circular mode
	 * is activated by default because of the double booster mode, the interrupt
	 * should be disabled immediately after the second transfer is completed.
	*/
	s_half = 0;
	DMA_TypeDef *DMA = (DMA_TypeDef *)DMA1_BASE;
	DMA_Stream_TypeDef *DMA_STREAM = (DMA_Stream_TypeDef *)DMA1_Stream4_BASE;

	DMA_STREAM->PAR  = (uint32_t)&(SPI->DR);
	DMA_STREAM->M0AR = (uint32_t)(buffer8);
	DMA_STREAM->M1AR = (uint32_t)(buffer8+((len*2)/2)); // convert length in bytes before divide.
	DMA_STREAM->NDTR = (len)/2;

	//clearing all the interrupts before starting the transfer.
	DMA->HIFCR = DMA_HIFCR_CTCIF4 | DMA_HIFCR_CHTIF4 | DMA_HIFCR_CTEIF4 | DMA_HIFCR_CDMEIF4 | DMA_HIFCR_CFEIF4;

	nvic_set_priority(DMA1_Stream4_IRQn, 5);
	nvic_enable_irq(DMA1_Stream4_IRQn);

	REG_SET_BIT(DMA_STREAM->CR, DMA_SxCR_EN_Pos);
}

/* Stop the stream and its SPI requests. In double-buffer mode the stream is
 * always circular, so it never stops by itself. */
static void dma_lcd_stop(void)
{
	DMA_Stream_TypeDef *DMA_STREAM = (DMA_Stream_TypeDef *)DMA1_Stream4_BASE;

	REG_CLR_BIT(DMA_STREAM->CR, DMA_SxCR_EN_Pos);
	REG_CLR_BIT(SPI->CR2, SPI_CR2_TXDMAEN_Pos);
}

void DMA1_Stream4_IRQHandler()
{
	DMA_TypeDef *DMA = (DMA_TypeDef *)DMA_LCD;

	if(REG_READ_BIT(DMA->HISR, DMA_HISR_TEIF4_Pos))
	{
		/* Bus error: the flag must be cleared here, otherwise the interrupt fires
		 * again forever. Give up this transfer and report it, so that code waiting
		 * for dma_done does not hang. */
		dma_lcd_stop();
		DMA->HIFCR = DMA_HIFCR_CTEIF4 | DMA_HIFCR_CTCIF4;
		dma_error = true;
		dma_done = true;
		return;
	}

	if(REG_READ_BIT(DMA->HISR, DMA_HISR_TCIF4_Pos))
	{
		DMA->HIFCR = DMA_HIFCR_CTCIF4;  /* write-1-to-clear register: plain write */

		if(++s_half >= 2)
		{
			dma_lcd_stop();
			dma_done = true;
		}
	}
}
