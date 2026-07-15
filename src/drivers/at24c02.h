/*
 * at24c02.h —— RA6M5 移植版
 *
 * AT24C02 256-byte I2C EEPROM 驱动头文件。
 * 适配 RA6M5: 替换 STM32 HAL I2C 调用为 FSP 封装。
 */

#ifndef AT24C02_H_
#define AT24C02_H_

#include <stdint.h>
#include <stdio.h>
#include "hal_i2c.h"        /* HAL_I2C_Mem_Write, HAL_I2C_Mem_Read, I2C_MEMADD_SIZE_8BIT */
#include "hal_delay.h"      /* HAL_Delay */

/* I2C 设备地址 */
#define AT24C02_Write  0xA0   /* 7-bit 地址 0x50 << 1 | R/W=0 */
#define AT24C02_Read   0xA1   /* 7-bit 地址 0x50 << 1 | R/W=1 */
#define BufferSize     256

/* RA6M5 I2C 控制块（FSP 生成的外部声明） */
extern sci_i2c_instance_ctrl_t  g_i2c0_ctrl;
#define hi2c2  (&g_i2c0_ctrl)   /* 兼容旧 I2C 句柄名 */

/* 读写缓冲区 */
extern uint8_t WriteBuffer[BufferSize];
extern uint8_t ReadBuffer[BufferSize];

/* 函数声明 */
void AT24C02_write(void);
void AT24C02_read(void);

#endif /* AT24C02_H_ */
