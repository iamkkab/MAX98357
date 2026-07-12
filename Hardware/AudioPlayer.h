#ifndef __AUDIO_PLAYER_H__
#define __AUDIO_PLAYER_H__

#include "stm32f4xx.h"
#include <stdint.h>

/*
 * SRAM 音频播放器
 *
 * 将 g_audio_buf 里的 16bit 单声道 PCM 数据通过 I2S2 DMA 播放
 * 回调里做单声道→立体声扩展（L/R 填同一个值）
 */

void AudioPlayer_Start(const uint8_t *pcm_data, uint32_t pcm_len);
void AudioPlayer_Stop(void);
uint8_t AudioPlayer_IsPlaying(void);

#endif
