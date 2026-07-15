/**
 * @file    main.h
 * @brief   RA6M5 电磁流量计主程序头文件
 *
 * 替代原 STM32 项目 Core/Inc/main.h。
 * 汇总所有 HAL 抽象层和驱动层头文件。
 */

#ifndef MAIN_H
#define MAIN_H

/* ====================================================================
 *  CMSIS / FSP 基础
 * ==================================================================== */
#include "hal_data.h"           /* FSP 生成的硬件配置 */

/* ====================================================================
 *  HAL 抽象层
 * ==================================================================== */
#include "hal_delay.h"          /* delay_us, HAL_Delay, HAL_GetTick, HAL_MAX_DELAY */
#include "hal_gpio.h"           /* HAL_GPIO_WritePin, HAL_GPIO_ReadPin, 引脚定义 */
#include "hal_timer.h"          /* HAL_TIM_*, 定时器句柄, GPT 通道 */
#include "hal_uart.h"           /* HAL_UART_Transmit, HAL_StatusTypeDef */
#include "hal_spi.h"            /* HAL_SPI_Transmit */
#include "hal_i2c.h"            /* HAL_I2C_Mem_Write/Read, I2C_MEMADD_SIZE_8BIT */
#include "hal_exti.h"           /* hal_exti_init, hal_exti_irq_handler */
#include "hal_dac.h"            /* HAL_DAC_Start, HAL_DAC_SetValue */

/* ====================================================================
 *  外设驱动
 * ==================================================================== */
#include "ads8689.h"            /* read_dianya, Ads8689_SetBipolarity */
#include "oled.h"               /* OLED_*, hspi2 */
#include "at24c02.h"            /* AT24C02_write/read */
#include "xtr111.h"             /* XTR111_Init/Out, hdac */
#include "keypad.h"             /* keypad_init */

/* ====================================================================
 *  标准库
 * ==================================================================== */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* ====================================================================
 *  printf 重定向声明
 * ==================================================================== */
#ifdef __GNUC__
    #define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
    #define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

/* ====================================================================
 *  系统时钟变量
 * ==================================================================== */
extern uint32_t SystemCoreClock;

/* ====================================================================
 *  FSP 生成的外设实例（外部声明）
 * ==================================================================== */
extern sci_uart_instance_ctrl_t  g_uart0_ctrl;
#define huart1  (&g_uart0_ctrl)     /* 兼容 STM32 UART 句柄名 */

extern sci_spi_instance_ctrl_t  g_spi0_ctrl;   /* OLED SPI */
extern sci_i2c_instance_ctrl_t  g_i2c0_ctrl;   /* EEPROM I2C */
extern dac_instance_ctrl_t      g_dac0_ctrl;   /* XTR111 DAC */

/* ====================================================================
 *  全局函数声明
 * ==================================================================== */
void Error_Handler(void);
void SystemClock_Config(void);
void System_Init(void);

#ifdef __cplusplus
extern "C" {
#endif
#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
