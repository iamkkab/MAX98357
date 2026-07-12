#include "W25Q64.h"

void W25Q64Init(void)
{
	SPI_DriverInit();
}

//写使能
void WriteEnable(void)
{
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Write_Enable);
	
	//3.处理逻辑
	
	//4.结束
	SPI_DriverStop();
}
	

//等待忙完成
void waitBusy(void)
{
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Read_Status_Register1);
	
	//3.处理逻辑
	while((SPI_DriverSwapData(0x00) & 0x01) == 0x01);
	
	//4.结束
	SPI_DriverStop();
}

//擦除删除
void SectorErase(uint32_t address)
{
	WriteEnable();
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Sector_Erase);
	
	//3.处理逻辑
	SPI_DriverSwapData(address>>16);
	SPI_DriverSwapData(address>>8);
	SPI_DriverSwapData(address);
	
	//4.结束
	SPI_DriverStop();
	
	waitBusy();
}


//写入数据
//页编程指令允许在先前已擦除 (FFh) 的存储位置写入 1 字节到 256 字节（一页）的数据。必须先执行写入使能指令，
void WriteData(uint32_t address ,uint8_t data)
{	
	WriteEnable();
	
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Page_Program);
	
	//3.处理逻辑
	SPI_DriverSwapData(address>>16);
	SPI_DriverSwapData(address>>8);
	SPI_DriverSwapData(address);
	SPI_DriverSwapData(data);
	
	//4.结束
	SPI_DriverStop();
	
	waitBusy();
}

//写入数组的数据
void WriteArr(uint32_t address ,uint8_t *arr, uint16_t len)
{	
	WriteEnable();
	
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Page_Program);
	
	//3.处理逻辑
	SPI_DriverSwapData(address>>16);
	SPI_DriverSwapData(address>>8);
	SPI_DriverSwapData(address);
	
	for(uint8_t i = 0 ; i< len; i++)
    {
    	SPI_DriverSwapData(arr[i]);
    }
	
	//4.结束
	SPI_DriverStop();
	
	waitBusy();
}


//读取数据
uint8_t ReadData(uint32_t address)
{

	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Read_Data);
	
	//3.处理逻辑
	SPI_DriverSwapData(address>>16);
	SPI_DriverSwapData(address>>8);
	SPI_DriverSwapData(address);
	
	uint8_t receiveData = SPI_DriverSwapData(0x00);
	//4.结束
	SPI_DriverStop();
	
	return receiveData;
}


//读取一批数据
void ReadArr(uint32_t address,uint8_t *arr, uint16_t len)
{
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Read_Data);
	
	//3.处理逻辑
	SPI_DriverSwapData(address>>16);
	SPI_DriverSwapData(address>>8);
	SPI_DriverSwapData(address);
	
	for(uint8_t i = 0 ; i< len; i++)
    {
    	arr[i] = SPI_DriverSwapData(0x00);
    }
	
	//4.结束
	SPI_DriverStop();
	
}

//读取JEDEC ID
uint32_t ReadJEDECID(void)
{
	uint32_t jedecID = 0;
	
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(JEDEC_ID);
	
	//3.处理逻辑 - 读取3字节JEDEC ID
	jedecID |= (uint32_t)SPI_DriverSwapData(0x00) << 16;  // Manufacturer ID
	jedecID |= (uint32_t)SPI_DriverSwapData(0x00) << 8;   // Memory Type
	jedecID |= (uint32_t)SPI_DriverSwapData(0x00);        // Capacity
	
	//4.结束
	SPI_DriverStop();
	
	return jedecID;
}

/**
  * @brief  擦除多个扇区（根据数据长度自动计算需要擦除的扇区数）
  * @param  start_address 起始地址
  * @param  len 数据长度
  * @retval 无
  */
void W25Q64_EraseMultiSector(uint32_t start_address, uint16_t len)
{
	// 计算起始扇区地址（对齐到4KB边界）
	uint32_t sector_start = (start_address / W25Q64_SECTOR_SIZE) * W25Q64_SECTOR_SIZE;
	
	// 计算需要擦除的扇区数量
	uint32_t end_address = start_address + len;
	uint32_t sector_count = ((end_address - sector_start) + W25Q64_SECTOR_SIZE - 1) / W25Q64_SECTOR_SIZE;
	
	// 擦除所有需要的扇区
	for(uint32_t i = 0; i < sector_count; i++)
	{
		SectorErase(sector_start + i * W25Q64_SECTOR_SIZE);
	}
}

/**
  * @brief  跨页写入字符串（自动处理页边界）
  * @param  address 起始地址
  * @param  str 要写入的字符串
  * @param  len 字符串长度
  * @retval 无
  * @note   W25Q64每页256字节，写入时不能跨页，此函数自动分页写入
  */
void W25Q64_WriteString(uint32_t address, char *str, uint16_t len)
{
	uint16_t remaining = len;
	uint16_t offset = 0;
	
	while(remaining > 0)
	{
		// 计算当前页还能写入多少字节
		uint16_t page_offset = address % W25Q64_PAGE_SIZE;
		uint16_t page_remain = W25Q64_PAGE_SIZE - page_offset;
		
		// 确定本次写入的字节数
		uint16_t write_len = (remaining < page_remain) ? remaining : page_remain;
		
		// 写入数据
		WriteEnable();
		
		//1.开始
		SPI_DriverStart();
		
		//2.发指令
		SPI_DriverSwapData(Page_Program);
		
		//3.发送地址
		SPI_DriverSwapData(address >> 16);
		SPI_DriverSwapData(address >> 8);
		SPI_DriverSwapData(address);
		
		//4.发送数据
		for(uint16_t i = 0; i < write_len; i++)
		{
			SPI_DriverSwapData(str[offset + i]);
		}
		
		//5.结束
		SPI_DriverStop();
		
		waitBusy();
		
		// 更新参数
		address += write_len;
		offset += write_len;
		remaining -= write_len;
	}
}

/**
  * @brief  跨页读取字符串
  * @param  address 起始地址
  * @param  str 存储读取数据的缓冲区
  * @param  len 要读取的长度
  * @retval 无
  * @note   读取操作可以跨页，但为了保持一致性，也实现为分段读取
  */
void W25Q64_ReadString(uint32_t address, char *str, uint16_t len)
{
	//1.开始
	SPI_DriverStart();
	
	//2.发指令
	SPI_DriverSwapData(Read_Data);
	
	//3.发送地址
	SPI_DriverSwapData(address >> 16);
	SPI_DriverSwapData(address >> 8);
	SPI_DriverSwapData(address);
	
	//4.读取数据
	for(uint16_t i = 0; i < len; i++)
	{
		str[i] = SPI_DriverSwapData(0x00);
	}
	
	//5.结束
	SPI_DriverStop();
}

