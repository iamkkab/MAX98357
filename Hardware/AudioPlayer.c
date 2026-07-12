#include "AudioPlayer.h"
#include "I2S_Audio.h"

/*
 * PCM 数据源指针和长度，由 AudioPlayer_Start 设置
 * 数据格式：16bit 单声道，小端，每个采样点 2 字节
 */
static const uint8_t *s_pcm_data  = 0;
static uint32_t       s_pcm_len   = 0;   /* 字节数 */
static uint32_t       s_pcm_pos   = 0;   /* 当前读取字节位置 */
static uint8_t        s_playing   = 0;

/*
 * I2S DMA 回调：从 SRAM PCM 数据中取样，扩展为立体声填入 buf
 * buf 里每两个 int16_t 是一对 L/R，len = AUDIO_BUF_SIZE
 */
static void AudioPlayer_Fill(int16_t *buf, uint16_t len)
{
    uint16_t i;
    int16_t  sample;

    for (i = 0; i < len; i += 2)
    {
        if (s_pcm_pos + 1 < s_pcm_len)
        {
            /* 小端 16bit：低字节在前 */
            sample = (int16_t)(s_pcm_data[s_pcm_pos] |
                               ((uint16_t)s_pcm_data[s_pcm_pos + 1] << 8));
            s_pcm_pos += 2;
        }
        else
        {
            /* 数据播完，填静音，主循环检测到后停止 */
            sample = 0;
            s_playing = 0;
        }

        buf[i]     = sample;   /* 左声道 */
        buf[i + 1] = sample;   /* 右声道 */
    }
}

void AudioPlayer_Start(const uint8_t *pcm_data, uint32_t pcm_len)
{
    s_pcm_data = pcm_data;
    s_pcm_len  = pcm_len;
    s_pcm_pos  = 0;
    s_playing  = 1;

    I2S_Audio_Init(AUDIO_SAMPLE_RATE_16K, AudioPlayer_Fill);
    I2S_Audio_Play();
}

void AudioPlayer_Stop(void)
{
    s_playing = 0;
    I2S_Audio_Stop();
}

uint8_t AudioPlayer_IsPlaying(void)
{
    return s_playing;
}
