#include "LED.h"

void LED_Init(void)
{   //初始化LED引脚 GPIOA的0和1引脚 为输出模式 推挽输出 50MHz 上拉
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

void LED1_On(void)
{   //LED1亮 设置GPIOA的0引脚为高电平
    GPIO_SetBits(GPIOA, GPIO_Pin_0);
}

void LED1_Off(void)
{   //LED1灭 设置GPIOA的0引脚为低电平
    GPIO_ResetBits(GPIOA, GPIO_Pin_0);
}

void LED1_Toggle(void)
{   //LED1闪烁 翻转GPIOA的0引脚
    GPIO_ToggleBits(GPIOA, GPIO_Pin_0);
}

void LED2_On(void)
{   //LED2亮 设置GPIOA的1引脚为高电平
    GPIO_SetBits(GPIOA, GPIO_Pin_1);
}
void LED2_Off(void)
{   //LED2灭 设置GPIOA的1引脚为低电平
    GPIO_ResetBits(GPIOA, GPIO_Pin_1);
}
void LED2_Toggle(void)
{
    GPIO_ToggleBits(GPIOA, GPIO_Pin_1);
}
