// hal/stm32g4/sys/dma_g4.c

#include "dma.h"

//------------------------------------------------------------------------------------- DMA helpers

// DMAMUX channels 0 to 7 feed DMA1, channels 8 to 15 feed DMA2
void DMA_SetRegisters(DMA_CHx_t nbr, DMA_t *dma)
{
  if(nbr >= DMA_CH1 && nbr <= DMA_CH8) {
    dma->reg = DMA1;
    dma->cha = (DMA_Channel_TypeDef *)((uint32_t)DMA1_Channel1 + (nbr - DMA_CH1) * 0x14);
    dma->mux = (DMAMUX_Channel_TypeDef *)((uint32_t)DMAMUX1_Channel0 + (nbr - DMA_CH1) * 4);
    dma->pos = nbr - DMA_CH1;
  }
  else if(nbr >= DMA_CH9 && nbr <= DMA_CH16) {
    dma->reg = DMA2;
    dma->cha = (DMA_Channel_TypeDef *)((uint32_t)DMA2_Channel1 + (nbr - DMA_CH9) * 0x14);
    dma->mux = (DMAMUX_Channel_TypeDef *)((uint32_t)DMAMUX1_Channel8 + (nbr - DMA_CH9) * 4);
    dma->pos = nbr - DMA_CH9;
  }
}

void DMA_ClearFlags(DMA_t *dma)
{
  dma->reg->IFCR = 0x0Fu << (dma->pos * 4);
}

//-------------------------------------------------------------------------------------------------
