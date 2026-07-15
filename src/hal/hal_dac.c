/**
 * @file    hal_dac.c
 * @brief   RA6M5 DAC12 实现
 *
 * 用于 XTR111 4-20mA 电流环输出。
 * RA6M5 DAC12 是 12-bit 分辨率，与 STM32 DAC 兼容。
 *
 * 前提：FSP Configurator 中配置 DAC Stack。
 */

#include "hal_dac.h"

/* Renesas FSP */
#include "r_dac_api.h"

/* ====================================================================
 *  FSP DAC 控制块（由 ra_cfg/hal_data.c 生成）
 * ==================================================================== */

/*
 * 在 FSP Configurator 中配置：
 *   g_dac0 → DAC12 通道
 *
 * 以下 extern 为 FSP 生成的实例。
 */
extern const dac_cfg_t      g_dac0_cfg;
extern dac_instance_ctrl_t  g_dac0_ctrl;

/* ====================================================================
 *  实现
 * ==================================================================== */

hal_status_t HAL_DAC_Start(void *handle, uint32_t channel)
{
    (void)handle;
    (void)channel;

    fsp_err_t err = R_DAC_Open(&g_dac0_ctrl, &g_dac0_cfg);
    if (FSP_SUCCESS == err) {
        err = R_DAC_Start(&g_dac0_ctrl);
    }
    return (FSP_SUCCESS == err) ? HAL_OK : HAL_ERROR;
}

hal_status_t HAL_DAC_SetValue(void *handle, uint32_t channel,
                               uint32_t align, uint32_t value)
{
    (void)handle;
    (void)channel;
    (void)align;

    /*
     * STM32 DAC_SetValue 支持多种对齐方式 (8b/12b L/12b R)。
     * RA6M5 DAC_Write 接受 12-bit 原始值。
     *
     * 如果原代码传入 DAC_ALIGN_12B_R 的值（0~4095），直接写入即可。
     * 如果对齐方式不同，需要在此处移位。
     */
    uint16_t dac_value = (uint16_t)(value & 0x0FFFU);

    fsp_err_t err = R_DAC_Write(&g_dac0_ctrl, dac_value);
    return (FSP_SUCCESS == err) ? HAL_OK : HAL_ERROR;
}
