#ifndef __MPU6050_H
#define __MPU6050_H
#include "stm32f4xx.h"

typedef struct{
	int16_t xAcce;
	int16_t yAcce;
	int16_t zAcce;
	int16_t xGyro;
	int16_t yGyro;
	int16_t zGyro;

}MPU6050_Data ;


#define WHO_AM_I 0x75

//config registers
#define SMPLRT_DIV 0x19
#define CONFIG 0x1A
#define GYRO_CONFIG 0x1B
#define ACCEL_CONFIG 0x1C
#define PWR_MGMT_1 0x6B
#define PWR_MGMT_2 0x6C

//Sensor register
#define ACCEL_XOUT_H 0x3B
#define ACCEL_XOUT_L 0x3C
#define ACCEL_YOUT_H 0x3D
#define ACCEL_YOUT_L 0x3E
#define ACCEL_ZOUT_H 0x3F
#define ACCEL_ZOUT_L 0x40

#define GYRO_XOUT_H 0x43
#define GYRO_XOUT_L 0x44
#define GYRO_YOUT_H 0x45
#define GYRO_YOUT_L 0x46
#define GYRO_ZOUT_H 0x47
#define GYRO_ZOUT_L 0x48

void MPU6050_WriteData(uint8_t registerAddress,uint8_t data);
uint8_t MPU6050_ReadData(uint8_t registerAddress);

void MPU6050_Init(void);
void getMPU6050Data(MPU6050_Data *mpu6050Data);


#endif
