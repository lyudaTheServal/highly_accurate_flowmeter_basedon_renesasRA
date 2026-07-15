/*
 * xtr111.h —— RA6M5 移植版
 *
 * XTR111 4-20mA 电流环输出驱动。
 * 适配 RA6M5: 使用 DAC12 外设替代 STM32 DAC。
 */

#ifndef XTR111_H_
#define XTR111_H_

#include "hal_dac.h"        /* HAL_DAC_Start, HAL_DAC_SetValue, DAC_CHANNEL_1, DAC_ALIGN_12B_R */

/* RA6M5 DAC 控制块（FSP 生成的外部声明） */
extern dac_instance_ctrl_t  g_dac0_ctrl;
#define hdac  (&g_dac0_ctrl)   /* 兼容旧 DAC 句柄名 */

/* 函数声明 */
void XTR111_Init(void);
void XTR111_Out(int Value);

#endif /* XTR111_H_ */
