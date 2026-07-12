#ifndef _PWM_H
#define _PWM_H
#include "stm32f4xx.h"                  // Device header
void PWM_Init(void);
void PWM_SetCompare1(uint16_t Compare);
void PWM_SetPrescaler(uint16_t Prescaler);
void PWM_SetAutoReload(uint16_t AutoReload);

#endif
