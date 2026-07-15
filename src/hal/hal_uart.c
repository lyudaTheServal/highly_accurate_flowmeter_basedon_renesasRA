/**
 * @file    hal_uart.c
 * @brief   RA6M5 SCI UART 实现
 *
 * 前提：FSP Configurator 中配置 SCI 通道为 UART 模式。
 *       通过 J-Link VCOM 或 Arduino D0/D1 输出。
 */

#include "hal_uart.h"
#include "hal_delay.h"

/* Renesas FSP */
#include "r_sci_uart_api.h"

/* ====================================================================
 *  FSP UART 控制块（由 ra_cfg/hal_data.c 生成）
 * ==================================================================== */

/*
 * 在 FSP Configurator 中配置：
 *   g_uart0 → SCI 通道 (115200, 8N1)
 *
 * 以下 extern 为 FSP 生成的实例。
 */
extern const uart_cfg_t          g_uart0_cfg;
extern sci_uart_instance_ctrl_t  g_uart0_ctrl;

/* ====================================================================
 *  实现
 * ==================================================================== */

/**
 * @brief  UART 阻塞发送
 *
 * FSP SCI UART Write API 是阻塞的（同步模式），直到所有数据发送完成
 * 或出错才会返回。timeout 参数用于兼容 STM32 HAL 签名但在此实现中
 * 未直接使用（FSP API 内部有超时机制）。
 */
hal_status_t HAL_UART_Transmit(void *handle, uint8_t *data,
                                uint16_t size, uint32_t timeout)
{
    (void)handle;

    fsp_err_t err = R_SCI_UART_Write(&g_uart0_ctrl, data, size);
    if (FSP_SUCCESS == err) {
        return HAL_OK;
    }

    /* R_SCI_UART_Write 在同步模式下是阻塞的，
     * 超时在 FSP 配置的 callback 中处理 */
    (void)timeout;
    return HAL_ERROR;
}
