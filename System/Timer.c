#include "Timer.h"

//每一秒进一次中断
void TIM2_Init(void)
{
    //1.开时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    //2.选择时钟源 内部时钟源，STM32F411CEU6的APB1时钟通常为50MHz（当系统时钟为100MHz时）
	TIM_InternalClockConfig(TIM2);

    //3.配置时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
	TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;//对输入到定时器的时钟信号做进一步分频，专用于输入捕获滤波器的采样时钟。做输入捕获时的滤波精度
	TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;//向上计数
	TIM_TimeBaseStruct.TIM_Period =  10000 -1 ;//ARR
	TIM_TimeBaseStruct.TIM_Prescaler = 10000 -1 ;//PSC，TIM2时钟=100MHz(APB1=50MHz但定时器x2)：100MHz/10000/10000=1Hz
	TIM_TimeBaseStruct.TIM_RepetitionCounter = 0x00;//高级定时器有效
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseStruct);

    //4.配置定时器的中断
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);  

    //5.NVIC - STM32F4系列需要先设置优先级分组
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    //6.启动定时器
    TIM_Cmd(TIM2, ENABLE);
}
