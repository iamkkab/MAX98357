#include "USART_Model.h"
#include <string.h>

char             message[BufferSize];
volatile uint8_t flag = 0;

AudioRxCtrl  g_audio_rx;
uint8_t      g_audio_buf[AUDIO_MAX_SIZE];

static uint8_t s_header_buf[8];

static void DMA2_RxStart(uint8_t *buf, uint32_t len)
{
    DMA_Cmd(DMA2_Stream5, DISABLE);
    while (DMA_GetCmdStatus(DMA2_Stream5) != DISABLE);

    DMA_ClearFlag(DMA2_Stream5,
        DMA_FLAG_TCIF5 | DMA_FLAG_HTIF5 |
        DMA_FLAG_TEIF5 | DMA_FLAG_DMEIF5 | DMA_FLAG_FEIF5);

    DMA_InitTypeDef d;
    d.DMA_Channel            = DMA_Channel_4;
    d.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR;
    d.DMA_Memory0BaseAddr    = (uint32_t)buf;
    d.DMA_DIR                = DMA_DIR_PeripheralToMemory;
    d.DMA_BufferSize         = len;
    d.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    d.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    d.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    d.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    d.DMA_Mode               = DMA_Mode_Normal;
    d.DMA_Priority           = DMA_Priority_High;
    d.DMA_FIFOMode           = DMA_FIFOMode_Disable;
    d.DMA_FIFOThreshold      = DMA_FIFOThreshold_HalfFull;
    d.DMA_MemoryBurst        = DMA_MemoryBurst_Single;
    d.DMA_PeripheralBurst    = DMA_PeripheralBurst_Single;
    DMA_Init(DMA2_Stream5, &d);

    DMA_ITConfig(DMA2_Stream5, DMA_IT_TC, ENABLE);
    DMA_Cmd(DMA2_Stream5, ENABLE);
}

void USART1_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,  ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,   ENABLE);

    GPIO_InitTypeDef g;
    g.GPIO_Pin   = GPIO_Pin_9 | GPIO_Pin_10;
    g.GPIO_Mode  = GPIO_Mode_AF;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_OType = GPIO_OType_PP;
    g.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &g);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9,  GPIO_AF_USART1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);

    USART_InitTypeDef u;
    u.USART_BaudRate            = 921600;
    u.USART_WordLength          = USART_WordLength_8b;
    u.USART_StopBits            = USART_StopBits_1;
    u.USART_Parity              = USART_Parity_No;
    u.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    u.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART1, &u);

    USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);

    NVIC_InitTypeDef n;
    n.NVIC_IRQChannel                   = DMA2_Stream5_IRQn;
    n.NVIC_IRQChannelPreemptionPriority = 1;
    n.NVIC_IRQChannelSubPriority        = 0;
    n.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&n);

    USART_Cmd(USART1, ENABLE);

    memset(&g_audio_rx, 0, sizeof(g_audio_rx));
    g_audio_rx.state = AUDIO_RX_HEADER;
    DMA2_RxStart(s_header_buf, 8);
}

void USART1_RxReset(void)
{
    memset(&g_audio_rx, 0, sizeof(g_audio_rx));
    g_audio_rx.state = AUDIO_RX_HEADER;
    DMA2_RxStart(s_header_buf, 8);
}

void Send_Byte(uint8_t data)
{
    USART_SendData(USART1, data);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}

void Send_Arr(uint8_t *arr, uint16_t len)
{
    uint16_t i;
    for (i = 0; i < len; i++) Send_Byte(arr[i]);
}

void Send_String(char *str)
{
    while (*str) Send_Byte((uint8_t)*str++);
}

int fputc(int ch, FILE *f)
{
    Send_Byte((uint8_t)ch);
    return ch;
}

void USART1_DMA_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA2_Stream5, DMA_IT_TCIF5) == RESET) return;
    DMA_ClearITPendingBit(DMA2_Stream5, DMA_IT_TCIF5);

    if (g_audio_rx.state == AUDIO_RX_HEADER)
    {
        if (s_header_buf[0] != AUDIO_FRAME_HEADER_0 ||
            s_header_buf[1] != AUDIO_FRAME_HEADER_1 ||
            s_header_buf[2] != AUDIO_FRAME_HEADER_2 ||
            s_header_buf[3] != AUDIO_FRAME_HEADER_3)
        {
            g_audio_rx.state = AUDIO_RX_ERROR;
            return;
        }

        g_audio_rx.total_len =
            (uint32_t)s_header_buf[4]         |
            ((uint32_t)s_header_buf[5] << 8)  |
            ((uint32_t)s_header_buf[6] << 16) |
            ((uint32_t)s_header_buf[7] << 24);

        if (g_audio_rx.total_len == 0 ||
            g_audio_rx.total_len > AUDIO_MAX_SIZE)
        {
            g_audio_rx.state = AUDIO_RX_ERROR;
            return;
        }

        g_audio_rx.state    = AUDIO_RX_DATA;
        g_audio_rx.recv_cnt = 0;
        DMA2_RxStart(g_audio_buf, g_audio_rx.total_len);
    }
    else if (g_audio_rx.state == AUDIO_RX_DATA)
    {
        /* 数据接收完成，只设标志，由主循环发 OK 并播放 */
        g_audio_rx.recv_cnt = g_audio_rx.total_len;
        g_audio_rx.state    = AUDIO_RX_DONE;
    }
}
