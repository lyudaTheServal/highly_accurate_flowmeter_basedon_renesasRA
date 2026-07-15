/**
 * @file    hal_dac.h
 * @brief   RA6M5 DAC12 封装 —— 兼容 STM32 HAL DAC API
 *
 * 用于 XTR111 4-20mA 电流环输出。
 * 原 STM32 项目中使用 DAC_CHANNEL_1, 12-bit 右对齐。
 */

#ifndef HAL_DAC_H
#define HAL_DAC_H

#include <stdint.h>
#include "hal_uart.h"   /* HAL_StatusTypeDef */

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  常量（兼容 STM32 HAL）
 * ==================================================================== */

#define DAC_CHANNEL_1     ((uint32_t)0x00000000U)
#define DAC_CHANNEL_2     ((uint32_t)0x00000010U)
#define DAC_ALIGN_12B_R   ((uint32_t)0x00000008U)

/* ====================================================================
 *  导出函数
 * ==================================================================== */

/**
 * @brief  启动 DAC（兼容 HAL_DAC_Start）
 * @param  handle   DAC 句柄
 * @param  channel  DAC 通道
 * @return HAL_OK / HAL_ERROR
 */
hal_status_t HAL_DAC_Start(void *handle, uint32_t channel);

/**
 * @brief  设置 DAC 输出值（兼容 HAL_DAC_SetValue）
 * @param  handle   DAC 句柄
 * @param  channel  DAC 通道
 * @param  align    对齐方式（DAC_ALIGN_12B_R）
 * @param  value    12-bit DAC 值 (0~4095)
 * @return HAL_OK / HAL_ERROR
 */
hal_status_t HAL_DAC_SetValue(void *handle, uint32_t channel,
                               uint32_t align, uint32_t value);

#ifdef __cplusplus
}
#endif

#endif /* HAL_DAC_H */
