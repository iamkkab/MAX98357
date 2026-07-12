#include "stm32f4xx.h"
#include "Delay.h"
#include "OLED.h"
#include "USART_Model.h"
#include "AudioPlayer.h"

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    OLED_Init();
    USART1_Init();

    OLED_ShowString(1, 1, "Audio Ready");
    OLED_ShowString(2, 1, "921600 baud");
    OLED_ShowString(3, 1, "Waiting data");

    while (1)
    {
        if (g_audio_rx.state == AUDIO_RX_DONE)
        {
            Send_String("OK\r\n");

            OLED_Clear();
            OLED_ShowString(1, 1, "Playing...");
            OLED_ShowNum(2, 1, g_audio_rx.total_len, 6);
            OLED_ShowString(2, 8, "bytes");

            AudioPlayer_Start(g_audio_buf, g_audio_rx.total_len);

            /* 显示 I2SPR 寄存器值，正常应为 25（DIV=25, ODD=0） */
            OLED_ShowString(3, 1, "I2SPR:");
            OLED_ShowNum(4, 7, SPI2->I2SPR, 5);

            while (AudioPlayer_IsPlaying()) {}

            AudioPlayer_Stop();
            USART1_RxReset();

            OLED_Clear();
            OLED_ShowString(1, 1, "Audio Ready");
            OLED_ShowString(2, 1, "921600 baud");
            OLED_ShowString(3, 1, "Waiting data");
        }
        else if (g_audio_rx.state == AUDIO_RX_ERROR)
        {
            Send_String("ERR\r\n");
            OLED_ShowString(4, 1, "RX Error!   ");
            USART1_RxReset();
        }
    }
}
