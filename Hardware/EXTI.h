#ifndef __EXTI_H__
#define __EXTI_H__
#include "stm32f4xx.h"
#include "stdio.h"
// 外部中断初始化函数
void EXTI_PA2_Init(void);

// 外部中断处理函数（在中断服务函数中调用）
void EXTI_Handler(void);


#endif

