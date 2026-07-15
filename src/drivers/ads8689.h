/*
 * ADS8689.h —— RA6M5 移植版
 *
 * 原 STM32 版本于 2025-10-23 创建。
 * 适配 RA6M5: 替换 STM32 HAL GPIO 宏为 RA6M5 BSP 引脚。
 */

#ifndef ADS8689_H_
#define ADS8689_H_

/*
 *  RA6M5 替代头文件（替换 stm32f1xx_hal.h）
 */
#include "hal_gpio.h"       /* HAL_GPIO_WritePin, HAL_GPIO_ReadPin, GPIO_PIN_SET/RESET */
#include "hal_delay.h"      /* delay_us, HAL_Delay */
#include <stdio.h>          /* printf */
#include "main.h"           /* 应用层定义 */

/* ====================================================================
 *  全局变量
 * ==================================================================== */
extern unsigned char PoolFlag;
extern unsigned char receive[4];

/* ====================================================================
 *  ADS8689 GPIO 引脚宏（已映射到 EK-RA6M5）
 * ==================================================================== */

/* 软件 SPI 信号线 */
#define ADS8689_CLK_H  HAL_GPIO_WritePin(ADS8689_CLK_PORT,  ADS8689_CLK_PIN, GPIO_PIN_SET)
#define ADS8689_CLK_L  HAL_GPIO_WritePin(ADS8689_CLK_PORT,  ADS8689_CLK_PIN, GPIO_PIN_RESET)
#define ADS8689_CS_H   HAL_GPIO_WritePin(ADS8689_CS_PORT,   ADS8689_CS_PIN,  GPIO_PIN_SET)
#define ADS8689_CS_L   HAL_GPIO_WritePin(ADS8689_CS_PORT,   ADS8689_CS_PIN,  GPIO_PIN_RESET)
#define ADS8689_RST_H  HAL_GPIO_WritePin(ADS8689_RST_PORT,  ADS8689_RST_PIN, GPIO_PIN_SET)
#define ADS8689_RST_L  HAL_GPIO_WritePin(ADS8689_RST_PORT,  ADS8689_RST_PIN, GPIO_PIN_RESET)
#define ADS8689_DIN_H  HAL_GPIO_WritePin(ADS8689_DIN_PORT,  ADS8689_DIN_PIN, GPIO_PIN_SET)
#define ADS8689_DIN_L  HAL_GPIO_WritePin(ADS8689_DIN_PORT,  ADS8689_DIN_PIN, GPIO_PIN_RESET)

/* 状态/数据 输入 */
#define ADC_RVS_Status HAL_GPIO_ReadPin(ADS8689_RVS_PORT, ADS8689_RVS_PIN)
#define ADC_SDO_Status HAL_GPIO_ReadPin(ADS8689_SDO_PORT, ADS8689_SDO_PIN)

/* ====================================================================
 *  ADS8689 寄存器地址和 SPI 命令（平台无关，保持不变）
 * ==================================================================== */

/* 配置寄存器 */
#define ADS8689_DEVICE_ID_REG       0x00
#define ADS8689_RST_PWRCTL_REG      0x04
#define ADS8689_SDI_CTL_REG         0x08
#define ADS8689_SDO_CTL_REG         0x0C
#define ADS8689_DATAOUT_CTL_REG     0x10
#define ADS8689_RANGE_SEL_REG       0x14
#define ADS8689_ALARM_REG           0x20
#define ADS8689_ALARM_H_TH_REG      0x24
#define ADS8689_ALARM_L_TH_REG      0x28

/* SPI 命令 */
#define ADS8689_NOP             0x00
#define ADS8689_CLEAR_HWORD     (0xC0 >> 1)
#define ADS8689_READ_HWORD      (0xC8 >> 1)
#define ADS8689_READ            (0x48 >> 1)
#define ADS8689_WRITE_FULL      (0xD0 >> 1)
#define ADS8689_WRITE_MS        (0xD2 >> 1)
#define ADS8689_WRITE_LS        (0xD4 >> 1)
#define ADS8689_SET_HWORD       (0xD8 >> 1)

/* ====================================================================
 *  函数声明（与原版一致）
 * ==================================================================== */
void Ads8685_RESET(void);
void ReadDeviceID(void);
unsigned char *ADS8689_ReadWrite(unsigned char command, unsigned char address, unsigned int dat);
void delay_us(uint32_t udelay);
void Ads8689_SetUnipolarity(void);
void ADS8689_DEMO1(void);
void Ads8689_SetBipolarity(void);
void ADS8689_DEMO2(void);
float read_dianya(void);

#endif /* ADS8689_H_ */
