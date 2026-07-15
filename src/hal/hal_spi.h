/**
 * @file    hal_spi.h
 * @brief   RA6M5 SCI SPI 封装 —— 兼容 STM32 HAL SPI API
 *
 * OLED SSD1306 通过 SPI 通信。
 * SPI Mode 0 (CPOL=0, CPHA=0), MSB first, 8-bit data.
 *
 * 原 STM32 SPI2 配置：9 MHz, Mode 0.
 * RA6M5 SCI_SPI 应配置为接近的速率（SSD1306 可支持到 10 MHz）。
 */

#ifndef HAL_SPI_H
#define HAL_SPI_H

#include <stdint.h>
#include "hal_uart.h"   /* HAL_StatusTypeDef */

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  导出函数
 * ==================================================================== */

/**
 * @brief  SPI 阻塞发送（兼容 HAL_SPI_Transmit）
 *
 * @param  handle    SPI 句柄（RA6M5 用 void* 占位）
 * @param  data      数据缓冲区
 * @param  size      发送字节数
 * @param  timeout   超时（毫秒）
 * @return HAL_OK / HAL_ERROR
 */
hal_status_t HAL_SPI_Transmit(void *handle, uint8_t *data,
                               uint16_t size, uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* HAL_SPI_H */
