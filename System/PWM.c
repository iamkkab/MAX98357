#include "PWM.h"

/**
	使用TIM2，生成一个频率1000Hz，占空比为0的PWM
	STM32F411CEU6适配版本
	TIM2_CH1-PWM :PA0 (AF01)
*/
void PWM_Init(void)
{
	//1.APB上外设的时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	
	//2.GPIO配置 - STM32F4xx使用GPIO_PinAFConfig配置引脚复用
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;        // 复用功能模式
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;           // 使用PA0作为TIM2_CH1
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;      // 推挽输出
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;    // 无上下拉
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	// 配置引脚复用功能
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_TIM2);
	
	//3.时钟源
	TIM_InternalClockConfig(TIM2);
	
	//4.时基单元 - STM32F411CEU6主频100MHz，APB1时钟50MHz  2000           
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
	TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStruct.TIM_Period = 1000 - 1 ;//ARR
	TIM_TimeBaseStruct.TIM_Prescaler = 100 - 1 ;//PSC (100MHz/100 = 1MHz)
	TIM_TimeBaseStruct.TIM_RepetitionCounter = 0x00;
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseStruct);
	
	//5.输出比较
	TIM_OCInitTypeDef TIM_OCInitStruct;
	TIM_OCStructInit(&TIM_OCInitStruct);
	TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;//CNT<CCR输出1  CNT>=CCR输出0
	TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStruct.TIM_Pulse = 0;//CCR
	TIM_OC1Init(TIM2,&TIM_OCInitStruct);
	
	//6.定时器启动
	TIM_Cmd(TIM2,ENABLE);
}

/**
 * @brief  设置PWM占空比
 * @param  Compare: 比较值 (0~ARR)
 * @retval 无
 */
void PWM_SetCompare1(uint16_t Compare)
{
	TIM_SetCompare1(TIM2, Compare);
}

/**
 * @brief  设置PWM预分频器
 * @param  Prescaler: 预分频器值
 * @retval 无
 */
void PWM_SetPrescaler(uint16_t Prescaler)
{
	TIM_PrescalerConfig(TIM2, Prescaler, TIM_PSCReloadMode_Immediate);
}

/**
 * @brief  设置PWM自动重装值
 * @param  AutoReload: 自动重装值
 * @retval 无
 */
void PWM_SetAutoReload(uint16_t AutoReload)
{
	TIM_SetAutoreload(TIM2, AutoReload);
}







