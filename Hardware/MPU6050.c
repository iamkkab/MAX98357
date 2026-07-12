#include "MPU6050.h"
#include "Delay.h"

void MPU6050_WriteData(uint8_t registerAddress, uint8_t data)
{
    I2C_GenerateSTART(I2C2, ENABLE);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS); // EV5

    I2C_Send7bitAddress(I2C2, 0xD0, I2C_Direction_Transmitter);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != SUCCESS); // EV6

    I2C_SendData(I2C2, registerAddress);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTING) != SUCCESS); // EV8

    I2C_SendData(I2C2, data);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTED) != SUCCESS); // EV8_2

    I2C_GenerateSTOP(I2C2, ENABLE);
}

uint8_t MPU6050_ReadData(uint8_t registerAddress)
{
    uint8_t data = 0;

    I2C_GenerateSTART(I2C2, ENABLE);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS); // EV5

    I2C_Send7bitAddress(I2C2, 0xD0, I2C_Direction_Transmitter);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != SUCCESS); // EV6

    I2C_SendData(I2C2, registerAddress);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_BYTE_TRANSMITTED) != SUCCESS); // EV8

    I2C_GenerateSTART(I2C2, ENABLE);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS); // EV5

    I2C_Send7bitAddress(I2C2, 0xD0, I2C_Direction_Receiver);
    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) != SUCCESS); // EV6

    I2C_AcknowledgeConfig(I2C2, DISABLE);
    I2C_GenerateSTOP(I2C2, ENABLE);

    while (I2C_CheckEvent(I2C2, I2C_EVENT_MASTER_BYTE_RECEIVED) != SUCCESS); // EV7
    data = I2C_ReceiveData(I2C2);

    I2C_AcknowledgeConfig(I2C2, ENABLE);

    return data;
}

// 初始化 MPU6050（使用 I2C2）
void MPU6050_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    I2C_InitTypeDef I2C_InitStructure;

    /* 1. 开启时钟 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE);

    /* 2. 引脚复用配置 (PB10=SCL, PB3=SDA,或者PB9都可以) */
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_I2C2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF9_I2C2);
	//GPIO_PinAFConfig(GPIOB, GPIO_PinSource9, GPIO_AF9_I2C2);这样写也可以，把下面引脚改成9

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;   // 开漏输出
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;    // 上拉
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 3. I2C 配置 */
    I2C_DeInit(I2C2);
    I2C_InitStructure.I2C_ClockSpeed = 100000;      // 100kHz
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_OwnAddress1 = 0x00;
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C2, &I2C_InitStructure);
    I2C_Cmd(I2C2, ENABLE);

    Delay_ms(10); // 等待 I2C 稳定

    /* 4. MPU6050 初始化配置 */
    MPU6050_WriteData(PWR_MGMT_1, 0x01);
    MPU6050_WriteData(PWR_MGMT_2, 0x00);
    MPU6050_WriteData(SMPLRT_DIV, 0x02);
    MPU6050_WriteData(CONFIG, 0x06);
    MPU6050_WriteData(GYRO_CONFIG, 0x18);
    MPU6050_WriteData(ACCEL_CONFIG, 0x18);
}

// 读取 MPU6050 的六轴数据
void getMPU6050Data(MPU6050_Data *mpu6050Data)
{
    mpu6050Data->xAcce = (MPU6050_ReadData(ACCEL_XOUT_H) << 8) | MPU6050_ReadData(ACCEL_XOUT_L);
    mpu6050Data->yAcce = (MPU6050_ReadData(ACCEL_YOUT_H) << 8) | MPU6050_ReadData(ACCEL_YOUT_L);
    mpu6050Data->zAcce = (MPU6050_ReadData(ACCEL_ZOUT_H) << 8) | MPU6050_ReadData(ACCEL_ZOUT_L);
    mpu6050Data->xGyro = (MPU6050_ReadData(GYRO_XOUT_H) << 8) | MPU6050_ReadData(GYRO_XOUT_L);
    mpu6050Data->yGyro = (MPU6050_ReadData(GYRO_YOUT_H) << 8) | MPU6050_ReadData(GYRO_YOUT_L);
    mpu6050Data->zGyro = (MPU6050_ReadData(GYRO_ZOUT_H) << 8) | MPU6050_ReadData(GYRO_ZOUT_L);
}
