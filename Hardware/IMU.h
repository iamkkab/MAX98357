#ifndef __IMU_H
#define __IMU_H

#include "stm32f4xx.h"
#include "math.h"
#include "MPU6050.h"
			
typedef struct{
	float AX;
	float AY;
	float AZ;
	float GX;
	float GY;
	float GZ;
	}param_imu;
			
typedef struct{
	float Pitch;
	float Roll;
	float Yaw;
}param_Angle;
			
extern param_Angle imu_Angle;
extern MPU6050_Data mpu6050;
							
							
void IMU_getEuleranAngles(void);
							


#endif

