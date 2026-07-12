#ifndef __I2S_AUDIO_H
#define __I2S_AUDIO_H

#include "stm32f4xx.h"
#include <stdint.h>

/*
 * MAX98357A I2S 音频驱动
 *
 * 硬件连接：
 *   PB13 -> BCLK  (I2S2_CK,  位时钟)
 *   PB12 -> LRC   (I2S2_WS,  左右声道时钟)
 *   PB15 -> DIN   (I2S2_SD,  数据输入)
 *   SD/GAIN 引脚由模块板载电阻处理，不接 MCU
 *   VCC  -> 5V，GND -> GND
 *   喇叭 -> 两个螺丝端子（正负随意）
 *
 * 占用资源：
 *   SPI2/I2S2 (APB1)，DMA1 Stream4 Channel0
 *
 * 数据格式：
 *   16bit 立体声交错 PCM
 *   回调 buf 里每两个 int16_t 是一对 L/R，步进 i+=2
 *   实际采样点数 = AUDIO_BUF_SIZE / 2
 *
 * STM32F411xE 特别说明：
 *   SPL 的 I2S_Init 用主 PLL 的 PLLM 计算分频，但 F411 的
 *   PLLI2S 有独立的 PLLI2SM，导致分频算错输出静音。
 *   驱动内部已绕过此 bug，手动读 PLLI2SCFGR 重新计算 I2SPR。
 */

#define AUDIO_SAMPLE_RATE_8K    8000
#define AUDIO_SAMPLE_RATE_16K   16000
#define AUDIO_SAMPLE_RATE_22K   22050
#define AUDIO_SAMPLE_RATE_44K   44100

/* 每个 DMA 半缓冲的 int16_t 个数（含 L/R 交错，实际采样点 = 一半）
   16kHz 下 512 个半字 = 256 个采样点 = 16ms 每次回调             */
#define AUDIO_BUF_SIZE  512

/* DMA 半传输/全传输完成时调用，buf 指向待填充区，len = AUDIO_BUF_SIZE */
typedef void (*AudioFillCallback)(int16_t *buf, uint16_t len);

void    I2S_Audio_Init(uint32_t sample_rate, AudioFillCallback callback);
void    I2S_Audio_Play(void);
void    I2S_Audio_Stop(void);
uint8_t I2S_Audio_IsPlaying(void);
void    I2S_Audio_DMA_IRQHandler(void);

#endif
