#include "stm32f4xx.h"                  // Device header
#include "SPI_Driver.h"

//硬件：SS线软件控制   SCK  MOSI  MISO都由SPI外设来控制
void WriteSS(uint8_t data)
{
	GPIO_WriteBit(GPIOA,GPIO_Pin_4,(BitAction)data);
}

//软件：SS-PA4  片上外设[SCK-PA5 MOSI-PA7]  MISO-PA6
void SPI_DriverInit(void)
{
	// 使能GPIOA和SPI1时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
	
    	// 配置GPIO复用功能为SPI1
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource5, GPIO_AF_SPI1); // SCK
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource6, GPIO_AF_SPI1); // MISO  
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_SPI1); // MOSI
    
	//1.配置GPIO结构体
	GPIO_InitTypeDef GPIO_InitStruct;
	
	// 3. SS引脚配置 (PA4) - 推挽输出, 上拉
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP; // 保持CS空闲为高
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    // 4. SCK (PA5) 和 MOSI (PA7) - 复用推挽, 下拉 (配合 CPOL=Low)
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_7; 
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_DOWN; 
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 5. MISO (PA6) - 复用推挽, 建议上拉 (空闲读出 0xFF)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP; 
    GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	//2.配置SPI结构体
	SPI_InitTypeDef SPI_InitStruct;
	SPI_InitStruct.SPI_Mode = SPI_Mode_Master;//主模式
	SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;//100M/4=25M bit (STM32F411的APB2时钟为100MHz)
	SPI_InitStruct.SPI_CPOL = SPI_CPOL_Low; //SCK以低电平开始
	SPI_InitStruct.SPI_CPHA = SPI_CPHA_1Edge;//第一个边沿捕获
	SPI_InitStruct.SPI_CRCPolynomial = 7; // STM32F4xx默认CRC多项式
	SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
	SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;
	SPI_InitStruct.SPI_NSS = SPI_NSS_Soft;//软件实现片选
	SPI_Init(SPI1, &SPI_InitStruct);
	
	SPI_Cmd(SPI1, ENABLE);
	
	//3.初始化
	WriteSS(1);//初始是高电平
}

void SPI_DriverStart(void)
{
	WriteSS(0);
}

void SPI_DriverStop(void)
{
	WriteSS(1);
}

uint8_t SPI_DriverSwapData(uint8_t sendData)
{
	//SPI_I2S_FLAG_TXE: Transmit buffer empty flag.
	while(SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_TXE) == RESET);
	SPI_I2S_SendData(SPI1,sendData);//TXE，才能写入数据
	
	//SPI_I2S_FLAG_RXNE: Receive buffer not empty flag.
	while(SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_RXNE) == RESET);
	return SPI_I2S_ReceiveData(SPI1);
}



