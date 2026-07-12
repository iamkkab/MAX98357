#include "Delay.h"

/**
 * @brief  延迟微秒函数
 * @param  us: 延迟的微秒数
 * @retval None
 * @note   基于SysTick定时器实现，适用于STM32F411CEU6 (100MHz系统时钟)
 */
void Delay_us(uint32_t us)
{
    // STM32F411CEU6系统时钟为100MHz，SysTick时钟也是100MHz
    // 每微秒需要100个时钟周期
    SysTick->LOAD = 100 * us;           // 设置重装寄存器
    SysTick->VAL = 0;                   // 清空计数器
    SysTick->CTRL = 0x00000005;         // 启用SysTick，使用处理器时钟，不使能中断
    
    // 等待COUNTFLAG位变成1，意味着计数器减到了0
    while(!(SysTick->CTRL & 0x00010000));
    
    SysTick->CTRL = 0x00000004;         // 关闭SysTick计数器
}

/**
 * @brief  延迟毫秒函数
 * @param  ms: 延迟的毫秒数
 * @retval None
 */
void Delay_ms(uint32_t ms)
{
    while(ms--)
    {
        Delay_us(1000);
    }
}

/**
 * @brief  延迟秒函数
 * @param  s: 延迟的秒数
 * @retval None
 */
void Delay_s(uint32_t s)
{
    while(s--)
    {
        Delay_ms(1000);
    }
}
