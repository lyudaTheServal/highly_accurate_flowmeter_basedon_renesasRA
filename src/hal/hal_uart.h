/**
 * @file    hal_uart.h
 * @brief   RA6M5 SCI UART 封装 —— 兼容 STM32 HAL UART API
 *
 * 使用 SCI 模块的 UART 模式。
 * 用于 printf 重定向和调试输出。
 *
 * 配置：115200 baud, 8 data bits, 1 stop bit, no parity.
 */

#ifndef HAL_UART_H
#define HAL_UART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  状态定义（兼容 STM32 HAL）
 * ==================================================================== */

typedef enum {
    HAL_OK       = 0x00U,
    HAL_ERROR    = 0x01U,
    HAL_BUSY     = 0x02U,
    HAL_TIMEOUT  = 0x03U
} HAL_StatusTypeDef;

/* 兼容类型定义 */
typedef HAL_StatusTypeDef hal_status_t;

/* ====================================================================
 *  导出函数
 * ==================================================================== */

/**
 * @brief  UART 阻塞发送（兼容 HAL_UART_Transmit）
 *
 * @param  handle    UART 句柄（RA6M5 用 void* 占位，实际忽略）
 * @param  data      数据缓冲区
 * @param  size      发送字节数
 * @param  timeout   超时（毫秒，HAL_MAX_DELAY = 无限等待）
 * @return HAL_OK / HAL_ERROR / HAL_TIMEOUT
 */
hal_status_t HAL_UART_Transmit(void *handle, uint8_t *data,
                                uint16_t size, uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* HAL_UART_H */
