# MAX98357A I2S 音频驱动

基于 STM32F411CEU6 的 MAX98357A 数字功放驱动，通过 I2S2 + DMA 双缓冲实现低 CPU 占用的 PCM 音频播放。

## 硬件连接

| MAX98357A 引脚 | STM32F411 引脚 | 说明 |
|:-:|:-:|:-|
| BCLK | PB13 (I2S2_CK) | 位时钟 |
| LRC | PB12 (I2S2_WS) | 左右声道时钟 |
| DIN | PB15 (I2S2_SD) | 数据输入 |
| SD/GAIN | — | 由模块板载电阻处理，无需接 MCU |
| VCC | 5V | 电源 |
| GND | GND | 地 |
| OUT+/OUT- | 扬声器 | 极性随意 |

## 占用资源

- **外设**：SPI2 / I2S2（APB1）
- **DMA**：DMA1 Stream4 Channel 0
- **中断**：DMA1_Stream4_IRQn

## 支持的采样率

| 宏定义 | 采样率 |
|:-:|:-:|
| `AUDIO_SAMPLE_RATE_8K` | 8000 Hz |
| `AUDIO_SAMPLE_RATE_16K` | 16000 Hz |
| `AUDIO_SAMPLE_RATE_22K` | 22050 Hz |
| `AUDIO_SAMPLE_RATE_44K` | 44100 Hz |

## 快速上手

### 1. 引入驱动

将 `Hardware/I2S_Audio.c/.h` 和 `Hardware/AudioPlayer.c/.h` 加入 Keil 工程。

### 2. 播放 PCM 数据

```c
#include "AudioPlayer.h"

// 16bit 单声道 PCM，小端，16kHz
extern const uint8_t g_pcm_data[];
extern const uint32_t g_pcm_len;

// 开始播放
AudioPlayer_Start(g_pcm_data, g_pcm_len);

// 主循环等待播完
while (AudioPlayer_IsPlaying());

// 也可以提前停止
// AudioPlayer_Stop();
```

### 3. 注册 IRQ

在 `stm32f4xx_it.c` 中转发 DMA 中断：

```c
void DMA1_Stream4_IRQHandler(void)
{
    I2S_Audio_DMA_IRQHandler();
}
```

### 4. 底层直接使用

如需自定义填充回调（例如软件混音、实时合成），可绕过 `AudioPlayer` 直接调用底层接口：

```c
#include "I2S_Audio.h"

// 每次 DMA 半缓冲完成时调用，buf 中每两个 int16_t 为一对 L/R
void my_fill(int16_t *buf, uint16_t len)
{
    for (uint16_t i = 0; i < len; i += 2) {
        int16_t sample = /* 你的音频数据源 */;
        buf[i]     = sample;   // 左声道
        buf[i + 1] = sample;   // 右声道
    }
}

I2S_Audio_Init(AUDIO_SAMPLE_RATE_16K, my_fill);
I2S_Audio_Play();
```

## 技术说明

### STM32F411xE PLLI2S 分频 Bug 修复

STM32 SPL 的 `I2S_Init()` 用**主 PLL** 的 PLLM 计算 I2S 时钟分频，但 STM32F411xE 的 PLLI2S 有独立的 PLLI2SM（存储于 `PLLI2SCFGR`），导致分频值算错，I2S 输出静音。

驱动内部的修复方式：用 `I2S_AudioFreq_Default` 调用 `I2S_Init()`（仅配置模式位，跳过分频计算），然后手动读取 `PLLI2SCFGR` 重新计算正确的 `I2SPR` 并写入。

### DMA 双缓冲

`dma_buf` 被分成前后两个半区，DMA 以循环模式运行：
- **HT（半传输完成）**：填充前半区
- **TC（全传输完成）**：填充后半区

回调在中断上下文调用，应尽量短小，避免阻塞操作。

## 工程结构

```
MAX98357/
├── Hardware/
│   ├── I2S_Audio.c/h     # I2S2 + DMA 底层驱动
│   ├── AudioPlayer.c/h   # SRAM PCM 播放器（单声道→立体声扩展）
│   └── ...               # 其他外设驱动
├── Library/              # STM32F4xx 标准外设库
├── Start/                # 启动文件与系统初始化
├── System/               # 系统级配置
├── User/                 # 用户应用代码
├── doc/                  # 芯片数据手册与笔记
└── Project.uvprojx       # Keil MDK 工程文件
```

## 开发环境

- **IDE**：Keil MDK v5
- **MCU**：STM32F411CEU6
- **库**：STM32F4xx 标准外设库（SPL）
- **调试器**：J-Link

## License

MIT
