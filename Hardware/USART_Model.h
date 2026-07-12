#ifndef __USART_MODEL_H__
#define __USART_MODEL_H__

#include "stm32f4xx.h"
#include <stdio.h>

/*
 * 串口配置：USART1，PA9=TX，PA10=RX，921600 8N1
 * 接收方式：DMA2 Stream5 Channel4，两段式接收
 *   第一段：8 字节（帧头 + 长度）
 *   第二段：N 字节 PCM 数据
 *
 * 帧格式（PC -> MCU）：
 *   [0xAA 0xBB 0xCC 0xDD] [len 4字节小端 uint32] [PCM 字节流...]
 *   MCU 收完后回复 "OK\r\n"，出错回复 "ERR\r\n"
 */

#define AUDIO_FRAME_HEADER_0   0xAA
#define AUDIO_FRAME_HEADER_1   0xBB
#define AUDIO_FRAME_HEADER_2   0xCC
#define AUDIO_FRAME_HEADER_3   0xDD

#define AUDIO_MAX_SIZE         96000   /* 3秒 x 16kHz x 2字节 */

#define BufferSize             256
extern char             message[BufferSize];
extern volatile uint8_t flag;

typedef enum {
    AUDIO_RX_IDLE   = 0,
    AUDIO_RX_HEADER = 1,
    AUDIO_RX_DATA   = 2,
    AUDIO_RX_DONE   = 3,
    AUDIO_RX_ERROR  = 4
} AudioRxState;

typedef struct {
    AudioRxState  state;
    uint32_t      total_len;
    uint32_t      recv_cnt;
} AudioRxCtrl;

extern AudioRxCtrl  g_audio_rx;
extern uint8_t      g_audio_buf[AUDIO_MAX_SIZE];

void USART1_Init(void);
void USART1_RxReset(void);          /* 播放完成后调用，重启DMA等待下一帧 */
void USART1_DMA_IRQHandler(void);   /* 在 DMA2_Stream5_IRQHandler 里调用 */
void Send_Byte(uint8_t data);
void Send_Arr(uint8_t *arr, uint16_t len);
void Send_String(char *str);

#endif
