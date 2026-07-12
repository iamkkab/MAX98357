#include "ADC_Convert.h"

/**
 * @brief ADC转换结果存储数组
 * @note  DMA会将ADC转换结果依次存储到此数组中
 *        convertValueArr[0] - ADC_IN0 (PA0)的转换结果
 *        convertValueArr[1] - ADC_IN1 (PA1)的转换结果  
 *        convertValueArr[2] - ADC_IN2 (PA2)的转换结果
 */
uint16_t convertValueArr[ADC_CHANNEL_COUNT] = {0x00};

/**
 * @brief  配置DMA2用于ADC1数据传输
 * @param  None
 * @retval None
 * @note   STM32F411CEU6的ADC1连接到DMA2_Stream0或DMA2_Stream4
 *         这里使用DMA2_Stream0_Channel0
 */
void ADC_DMAConfig(void)
{
    DMA_InitTypeDef DMA_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;
    
    /* 使能DMA2时钟 - STM32F4xx系列ADC1连接到DMA2 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
    
    /* 复位DMA2_Stream0 */
    DMA_DeInit(DMA2_Stream0);
    
    /* 等待DMA2_Stream0复位完成 */
    while (DMA_GetCmdStatus(DMA2_Stream0) != DISABLE);
    
    /* 配置DMA2_Stream0 */
    
    DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;        // 外设地址：ADC1数据寄存器
    DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;       // 外设地址不递增
    DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord; // 外设数据宽度：16位
    
    DMA_InitStruct.DMA_Memory0BaseAddr = (uint32_t)convertValueArr;      // 内存地址：转换结果数组
    DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;                // 内存地址递增
    DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;    // 内存数据宽度：16位

    DMA_InitStruct.DMA_Channel = DMA_Channel_0;                          // 通道0
    DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralToMemory;                // 传输方向：外设到内存
    DMA_InitStruct.DMA_BufferSize = ADC_CHANNEL_COUNT;                   // 缓冲区大小：3个通道

    DMA_InitStruct.DMA_Mode = DMA_Mode_Circular;                        // 循环模式
    DMA_InitStruct.DMA_Priority = DMA_Priority_High;                    // 高优先级

    DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;                // 禁用FIFO模式
    DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;     // FIFO阈值（虽然禁用了）
    DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;           // 内存突发传输：单次
    DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;   // 外设突发传输：单次
    
    /* 初始化DMA */
    DMA_Init(DMA2_Stream0, &DMA_InitStruct);
    
    /* 配置DMA中断 */
    DMA_ITConfig(DMA2_Stream0, DMA_IT_TC | DMA_IT_HT, ENABLE);         // 使能传输完成和半传输中断
    
    /* 配置NVIC中断优先级 */
    NVIC_InitStruct.NVIC_IRQChannel = DMA2_Stream0_IRQn;               // DMA2_Stream0中断
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;             // 抢占优先级1
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;                    // 子优先级0
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;                       // 使能中断
    NVIC_Init(&NVIC_InitStruct);
    
    /* 使能DMA2_Stream0 */
    DMA_Cmd(DMA2_Stream0, ENABLE);
}

/**
 * @brief  DMA2_Stream0中断服务函数
 * @param  None
 * @retval None
 * @note   处理DMA传输完成和半传输中断
 */
void DMA2_Stream0_IRQHandler(void)
{
    /* 半传输中断处理 */
    if(DMA_GetITStatus(DMA2_Stream0, DMA_IT_HTIF0))
    {
        DMA_ClearITPendingBit(DMA2_Stream0, DMA_IT_HTIF0);
        /* 可在此处添加半传输完成后的处理代码 */
        /* 例如：处理前半部分数据 */
    }
    
    /* 传输完成中断处理 */
    if(DMA_GetITStatus(DMA2_Stream0, DMA_IT_TCIF0))
    {
        DMA_ClearITPendingBit(DMA2_Stream0, DMA_IT_TCIF0);
        /* 可在此处添加传输完成后的处理代码 */
        /* 例如：数据处理、滤波等 */
    }
}

/**
 * @brief  初始化ADC1多通道转换
 * @param  None
 * @retval None
 * @note   配置ADC1的3个通道进行连续转换，使用DMA传输数据
 */
void ADC_ConvertInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;
    ADC_CommonInitTypeDef ADC_CommonInitStruct;
    
    /* 1. 使能时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);               // 使能ADC1时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);             // 使能GPIOA时钟
    
    /* 2. 配置GPIO为模拟输入模式 */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2;   // PA0, PA1, PA2
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;                          // 模拟输入模式
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;                     // 无上下拉
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    /* 3. 配置ADC公共参数 */
    ADC_CommonInitStruct.ADC_Mode = ADC_Mode_Independent;              // 独立模式
    ADC_CommonInitStruct.ADC_Prescaler = ADC_Prescaler_Div4;          // 4分频 (84MHz/4=21MHz)
    ADC_CommonInitStruct.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled; // 这是“多ADC模式下的DMA访问模式”配置，仅当多个ADC协同工作时才有意义。DMA访问模式禁用
    ADC_CommonInitStruct.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles; // 两次采样间隔
    ADC_CommonInit(&ADC_CommonInitStruct);
    
    /* 4. 配置ADC规则组通道 */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_84Cycles); // PA0->ADC_IN0, 序列1
    ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 2, ADC_SampleTime_84Cycles); // PA1->ADC_IN1, 序列2  
    ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 3, ADC_SampleTime_84Cycles); // PA2->ADC_IN2, 序列3
    
    /* 5. 配置ADC参数 */
    ADC_InitStruct.ADC_Resolution = ADC_Resolution_12b;                // 12位分辨率
    ADC_InitStruct.ADC_ScanConvMode = ENABLE;                         // 扫描模式使能（多通道）
    ADC_InitStruct.ADC_ContinuousConvMode = ENABLE;                   // 连续转换模式
    ADC_InitStruct.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None; // 无外部触发
    ADC_InitStruct.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T1_CC1; // 外部触发源（未使用）
    ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right;               // 数据右对齐
    ADC_InitStruct.ADC_NbrOfConversion = ADC_CHANNEL_COUNT;           // 转换通道数量：3
    ADC_Init(ADC1, &ADC_InitStruct);
    
    /* 6. 配置DMA */
    ADC_DMAConfig();
    
    /* 7. 使能ADC的DMA请求 多通道下扫描模式，如果扫描最后一个，连续转换模式还在继续，DMA请求可能不会被自动发出，所以要强制ADC在扫描最后一个通道转换完成后，也产生一次DMA请求。*/
    ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE);                 // 最后一次传输后DMA请求
    ADC_DMACmd(ADC1, ENABLE);                                         // 使能ADC DMA
    
    /* 8. 使能ADC */
    ADC_Cmd(ADC1, ENABLE);
    
    /* 9. 开始转换 */
    ADC_SoftwareStartConv(ADC1);                                      // 软件启动转换
}

/**
 * @brief  获取指定通道的ADC转换值
 * @param  channel: 通道索引 (0-2)
 * @retval 转换后的ADC值 (0-4095)
 */
uint16_t ADC_GetChannelValue(uint8_t channel)
{
    if(channel < ADC_CHANNEL_COUNT)
    {
        return convertValueArr[channel];
    }
    return 0;
}

/**
 * @brief  将ADC值转换为电压值(毫伏)
 * @param  adcValue: ADC转换值 (0-4095)
 * @retval 电压值 (单位: mV, 0-3300)
 * @note   使用整数运算，精度约0.8mV
 */
uint16_t ADC_ConvertToVoltage_mV(uint16_t adcValue)
{
    return (uint16_t)((adcValue * 3300) / 4095);
}

/**
 * @brief  将ADC值转换为电压值(浮点数)
 * @param  adcValue: ADC转换值 (0-4095)
 * @retval 电压值 (单位: V, 0.0-3.3)
 * @note   使用浮点运算，精度更高但占用更多资源
 */
float ADC_ConvertToVoltage_Float(uint16_t adcValue)
{
    return (float)adcValue * 3.3f / 4095.0f;
}

/**
 * @brief  将ADC值转换为电压值(扩大1000倍的整数)
 * @param  adcValue: ADC转换值 (0-4095)
 * @retval 电压值*1000 (例如：3.3V返回3300)
 * @note   便于整数运算和显示，精度约0.0008V
 */
uint32_t ADC_ConvertToVoltage_x1000(uint16_t adcValue)
{
    return (uint32_t)((adcValue * 3300UL) / 4095UL);
}
