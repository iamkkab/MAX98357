#ifndef __SPI_DRIVER_H
#define __SPI_DRIVER_H

#include "stm32f4xx.h"
#include <stdint.h>

void SPI_DriverInit(void);
void SPI_DriverStart(void);
void SPI_DriverStop(void);
uint8_t SPI_DriverSwapData(uint8_t sendData);
void WriteArr(uint32_t address ,uint8_t *arr, uint16_t len);
void ReadArr(uint32_t address,uint8_t *arr, uint16_t len);
#endif
