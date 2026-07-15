/**
 * @file    hal_spi.c
 * @brief   RA6M5 SCI SPI 实现
 *
 * 前提：FSP Configurator 中配置 SCI 通道为 Simple SPI 模式。
 *       CPOL=0, CPHA=0 (Mode 0), MSB first, 8-bit.
 */

#include "hal_spi.h"

/* Renesas FSP */
#include "r_sci_spi_api.h"

/* ====================================================================
 *  FSP SPI 控制块（由 ra_cfg/hal_data.c 生成）
 * ==================================================================== */

/*
 * 在 FSP Configurator 中配置：
 *   g_spi0 → SCI SPI 通道 (CPOL=0, CPHA=0, ~9 MHz)
 *
 * 以下 extern 为 FSP 生成的实例。
 */
extern const spi_cfg_t          g_spi0_cfg;
extern sci_spi_instance_ctrl_t  g_spi0_ctrl;

/* ====================================================================
 *  实现
 * ==================================================================== */

hal_status_t HAL_SPI_Transmit(void *handle, uint8_t *data,
                               uint16_t size, uint32_t timeout)
{
    (void)handle;
    (void)timeout;  /* SCI_SPI Write 为同步阻塞 */

    fsp_err_t err = R_SCI_SPI_Write(&g_spi0_ctrl, data, size,
                                     SPI_BIT_WIDTH_8_BITS);
    if (FSP_SUCCESS == err) {
        return HAL_OK;
    }
    return HAL_ERROR;
}
