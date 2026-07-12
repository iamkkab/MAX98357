#ifndef __ADC_CONVERT_H__
#define __ADC_CONVERT_H__
#include "stm32f4xx.h"
#include "Delay.h"

/* ADC通道数量定义 */
#define ADC_CHANNEL_COUNT   3

/* ADC采样通道定义 */
#define ADC_CHANNEL_0       ADC_Channel_0   // PA0
#define ADC_CHANNEL_1       ADC_Channel_1   // PA1  
#define ADC_CHANNEL_2       ADC_Channel_2   // PA2

/* 外部变量声明 - 存储ADC转换结果的数组 */
extern uint16_t convertValueArr[ADC_CHANNEL_COUNT];

void ADC_DMAConfig(void);

void ADC_ConvertInit(void);

uint16_t ADC_GetChannelValue(uint8_t channel);

uint16_t ADC_ConvertToVoltage_mV(uint16_t adcValue);

float ADC_ConvertToVoltage_Float(uint16_t adcValue);

uint32_t ADC_ConvertToVoltage_x1000(uint16_t adcValue);
#endif

