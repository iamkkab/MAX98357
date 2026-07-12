#ifndef __W25Q64_H
#define __W25Q64_H
#include "stm32f4xx.h"                  // Device header
#include "SPI_Driver.h"

#define Write_Enable 0x06 
#define Read_Status_Register1 0x05
#define Page_Program 0x02
#define Sector_Erase 0x20
#define JEDEC_ID 0x9F
#define Read_Data 0x03

#define W25Q64_PAGE_SIZE 256  // W25Q64每页256字节
#define W25Q64_SECTOR_SIZE 4096  // 每个扇区4KB

void W25Q64Init(void);
void SectorErase(uint32_t address);
void WriteData(uint32_t address ,uint8_t data);
uint8_t ReadData(uint32_t address);
uint32_t ReadJEDECID(void);
void WriteArr(uint32_t address ,uint8_t *arr, uint16_t len);
void ReadArr(uint32_t address,uint8_t *arr, uint16_t len);

// 新增功能：跨页写入和读取
void W25Q64_WriteString(uint32_t address, char *str, uint16_t len);
void W25Q64_ReadString(uint32_t address, char *str, uint16_t len);
void W25Q64_EraseMultiSector(uint32_t start_address, uint16_t len);

#endif
