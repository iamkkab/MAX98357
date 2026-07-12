#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f4xx.h"

/**
 * @brief  延迟微秒函数
 * @param  us: 延迟的微秒数
 * @retval None
 */
void Delay_us(uint32_t us);

/**
 * @brief  延迟毫秒函数
 * @param  ms: 延迟的毫秒数
 * @retval None
 */
void Delay_ms(uint32_t ms);

/**
 * @brief  延迟秒函数
 * @param  s: 延迟的秒数
 * @retval None
 */
void Delay_s(uint32_t s);

#endif
