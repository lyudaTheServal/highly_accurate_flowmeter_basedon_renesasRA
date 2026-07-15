/**
 * @file    hal_i2c.h
 * @brief   RA6M5 SCI I2C 封装 —— 兼容 STM32 HAL I2C Mem API
 *
 * AT24C02 EEPROM 通过 I2C 通信。
 * 100 kHz 标准模式，7-bit 寻址。
 *
 * 设备地址：0xA0 (写) / 0xA1 (读) → 7-bit 地址 0x50 << 1。
 */

#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stdint.h>
#include "hal_uart.h"   /* HAL_StatusTypeDef, HAL_OK, etc. */

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  常量（兼容 STM32 HAL）
 * ==================================================================== */

/** 8-bit 存储地址宽度（AT24C02 使用单字节地址） */
#define I2C_MEMADD_SIZE_8BIT    ((uint16_t)0x0001U)

/* ====================================================================
 *  导出函数
 * ==================================================================== */

/**
 * @brief  I2C 存储设备写入（兼容 HAL_I2C_Mem_Write）
 *
 * @param  handle        I2C 句柄
 * @param  dev_addr      设备地址（含 R/W 位，如 0xA0）
 * @param  mem_addr      存储地址（AT24C02 为 0~255）
 * @param  mem_addr_size 存储地址字节数（I2C_MEMADD_SIZE_8BIT）
 * @param  data          数据缓冲区
 * @param  size          写入字节数
 * @param  timeout       超时（毫秒）
 * @return HAL_OK / HAL_ERROR
 */
hal_status_t HAL_I2C_Mem_Write(void *handle, uint16_t dev_addr,
                                uint16_t mem_addr, uint16_t mem_addr_size,
                                uint8_t *data, uint16_t size,
                                uint32_t timeout);

/**
 * @brief  I2C 存储设备读取（兼容 HAL_I2C_Mem_Read）
 *
 * @param  handle        I2C 句柄
 * @param  dev_addr      设备地址（含 R/W 位，如 0xA1）
 * @param  mem_addr      存储地址
 * @param  mem_addr_size 存储地址字节数
 * @param  data          读出数据缓冲区
 * @param  size          读取字节数
 * @param  timeout       超时（毫秒）
 * @return HAL_OK / HAL_ERROR
 */
hal_status_t HAL_I2C_Mem_Read(void *handle, uint16_t dev_addr,
                               uint16_t mem_addr, uint16_t mem_addr_size,
                               uint8_t *data, uint16_t size,
                               uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* HAL_I2C_H */
