#include "I2S_Audio.h"

/*
 * STM32F411CEU6 I2S2 + DMA1 Stream4 Ch0 driver for MAX98357A
 *
 * Hardware:
 *   PB12 = I2S2_WS  (LRC)
 *   PB13 = I2S2_CK  (BCLK)
 *   PB15 = I2S2_SD  (DIN)
 *   SD pin on module: handled by onboard resistor, do NOT connect to MCU
 *
 * Root cause of silent output:
 *   SPL I2S_Init() reads PLLM from PLLCFGR (main PLL, =12) to compute
 *   the I2S clock, but STM32F411xE has an independent PLLI2SM stored in
 *   PLLI2SCFGR (we set it to 25).  This makes SPL calculate the wrong
 *   I2SDIV/ODD values.  Fix: call I2S_Init with AudioFreq_Default to
 *   set up the I2S mode bits, then manually rewrite I2SPR with the
 *   correctly computed divider.
 *
 * Correct I2SCLK = HSE / PLLI2SM * PLLI2SN / PLLI2SR
 *   16kHz: M=25, N=256, R=5  => 51.2 MHz
 *   44kHz: M=25, N=344, R=2  => 172 MHz
 *
 * I2SDIV formula (MCLK off, 16-bit stereo, packetlength=16):
 *   tmp = I2SCLK / (32 * 2) / fs
 *   ODD = tmp & 1
 *   DIV = (tmp - ODD) / 2
 */

static int16_t dma_buf[AUDIO_BUF_SIZE * 2];

static AudioFillCallback s_callback  = 0;
static uint8_t           s_playing   = 0;

/* ------------------------------------------------------------------ */
/*  PLLI2S                                                             */
/* ------------------------------------------------------------------ */
static void PLLI2S_Config(uint32_t sample_rate)
{
    uint32_t n, r, m;

    RCC_PLLI2SCmd(DISABLE);

    if (sample_rate == AUDIO_SAMPLE_RATE_44K || sample_rate == AUDIO_SAMPLE_RATE_22K)
    {
        m = 25; n = 344; r = 2;   /* I2SCLK = 172 MHz */
    }
    else
    {
        m = 25; n = 256; r = 5;   /* I2SCLK = 51.2 MHz */
    }

    /* STM32F411xE: RCC_PLLI2SConfig(N, R, M) */
    RCC_PLLI2SConfig(n, r, m);
    RCC_PLLI2SCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == RESET);
    RCC_I2SCLKConfig(RCC_I2S2CLKSource_PLLI2S);
}

/* ------------------------------------------------------------------ */
/*  GPIO                                                               */
/* ------------------------------------------------------------------ */
static void I2S2_GPIO_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitTypeDef g;
    g.GPIO_Pin   = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_15;
    g.GPIO_Mode  = GPIO_Mode_AF;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_OType = GPIO_OType_PP;
    g.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOB, &g);

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource12, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_SPI2);
}

/* ------------------------------------------------------------------ */
/*  I2S2 peripheral  (with manual I2SPR fix)                          */
/* ------------------------------------------------------------------ */
static void I2S2_Peripheral_Init(uint32_t sample_rate)
{
    uint32_t plln, pllr, pllm, i2sclk, tmp, i2sdiv, i2sodd;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);
    SPI_I2S_DeInit(SPI2);

    /* Use AudioFreq_Default so SPL skips its (broken) divider calc */
    I2S_InitTypeDef i;
    i.I2S_Mode       = I2S_Mode_MasterTx;
    i.I2S_Standard   = I2S_Standard_Phillips;
    i.I2S_DataFormat = I2S_DataFormat_16b;
    i.I2S_MCLKOutput = I2S_MCLKOutput_Disable;
    i.I2S_AudioFreq  = I2S_AudioFreq_Default;
    i.I2S_CPOL       = I2S_CPOL_Low;
    I2S_Init(SPI2, &i);

    /*
     * Read actual PLLI2S parameters from PLLI2SCFGR
     * (STM32F411xE layout: M=bit5:0, N=bit14:6, R=bit30:28)
     */
    pllm   = (RCC->PLLI2SCFGR)        & 0x3F;
    plln   = (RCC->PLLI2SCFGR >> 6)   & 0x1FF;
    pllr   = (RCC->PLLI2SCFGR >> 28)  & 0x7;

    if ((RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) == RCC_PLLCFGR_PLLSRC_HSE)
        i2sclk = (HSE_VALUE / pllm) * plln / pllr;
    else
        i2sclk = (HSI_VALUE / pllm) * plln / pllr;

    /* packetlength=16 bit, stereo, MCLK off: BCLK = fs * 32 * 2 = fs * 64 */
    tmp    = (((i2sclk / 64) * 10) / sample_rate + 5) / 10;
    i2sodd = tmp & 1;
    i2sdiv = (tmp - i2sodd) / 2;

    if (i2sdiv < 2)   i2sdiv = 2;
    if (i2sdiv > 255) i2sdiv = 255;

    /* Overwrite I2SPR with correct values (bit8=ODD, bit7:0=DIV) */
    SPI2->I2SPR = (uint16_t)((i2sodd << 8) | i2sdiv);
}

/* ------------------------------------------------------------------ */
/*  DMA1 Stream4 Ch0  ->  I2S2_TX                                     */
/* ------------------------------------------------------------------ */
static void I2S2_DMA_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    DMA_DeInit(DMA1_Stream4);

    DMA_InitTypeDef d;
    d.DMA_Channel            = DMA_Channel_0;
    d.DMA_PeripheralBaseAddr = (uint32_t)&SPI2->DR;
    d.DMA_Memory0BaseAddr    = (uint32_t)dma_buf;
    d.DMA_DIR                = DMA_DIR_MemoryToPeripheral;
    d.DMA_BufferSize         = AUDIO_BUF_SIZE * 2;
    d.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    d.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    d.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    d.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord;
    d.DMA_Mode               = DMA_Mode_Circular;
    d.DMA_Priority           = DMA_Priority_High;
    d.DMA_FIFOMode           = DMA_FIFOMode_Disable;
    d.DMA_FIFOThreshold      = DMA_FIFOThreshold_1QuarterFull;
    d.DMA_MemoryBurst        = DMA_MemoryBurst_Single;
    d.DMA_PeripheralBurst    = DMA_PeripheralBurst_Single;
    DMA_Init(DMA1_Stream4, &d);

    DMA_ITConfig(DMA1_Stream4, DMA_IT_HT | DMA_IT_TC, ENABLE);

    NVIC_InitTypeDef n;
    n.NVIC_IRQChannel                   = DMA1_Stream4_IRQn;
    n.NVIC_IRQChannelPreemptionPriority = 1;
    n.NVIC_IRQChannelSubPriority        = 0;
    n.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&n);
}

/* ================================================================== */
/*  Public API                                                         */
/* ================================================================== */

void I2S_Audio_Init(uint32_t sample_rate, AudioFillCallback callback)
{
    uint32_t i;

    s_callback = callback;
    s_playing  = 0;

    for (i = 0; i < AUDIO_BUF_SIZE * 2; i++)
        dma_buf[i] = 0;

    PLLI2S_Config(sample_rate);
    I2S2_GPIO_Init();
    I2S2_Peripheral_Init(sample_rate);
    I2S2_DMA_Init();
}

void I2S_Audio_Play(void)
{
    if (s_playing) return;
    s_playing = 1;

    if (s_callback)
    {
        s_callback(&dma_buf[0],              AUDIO_BUF_SIZE);
        s_callback(&dma_buf[AUDIO_BUF_SIZE], AUDIO_BUF_SIZE);
    }

    SPI_I2S_DMACmd(SPI2, SPI_I2S_DMAReq_Tx, ENABLE);
    DMA_Cmd(DMA1_Stream4, ENABLE);
    I2S_Cmd(SPI2, ENABLE);
}

void I2S_Audio_Stop(void)
{
    if (!s_playing) return;
    s_playing = 0;

    DMA_Cmd(DMA1_Stream4, DISABLE);
    I2S_Cmd(SPI2, DISABLE);
    SPI_I2S_DMACmd(SPI2, SPI_I2S_DMAReq_Tx, DISABLE);
}

uint8_t I2S_Audio_IsPlaying(void)
{
    return s_playing;
}

void I2S_Audio_DMA_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA1_Stream4, DMA_IT_HTIF4))
    {
        DMA_ClearITPendingBit(DMA1_Stream4, DMA_IT_HTIF4);
        if (s_callback && s_playing)
            s_callback(&dma_buf[0], AUDIO_BUF_SIZE);
    }

    if (DMA_GetITStatus(DMA1_Stream4, DMA_IT_TCIF4))
    {
        DMA_ClearITPendingBit(DMA1_Stream4, DMA_IT_TCIF4);
        if (s_callback && s_playing)
            s_callback(&dma_buf[AUDIO_BUF_SIZE], AUDIO_BUF_SIZE);
    }
}
