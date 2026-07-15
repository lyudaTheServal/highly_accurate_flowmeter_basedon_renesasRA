/*
 * xtr111.c —— RA6M5 移植版
 *
 * XTR111 4-20mA 电流环输出。
 * 原 STM32 代码为桩（DAC 调用被注释掉）。
 * RA6M5 版本取消注释，替换为 FSP DAC12 API。
 */

#include "xtr111.h"

/* ====================================================================
 *  XTR111_Init — 初始化 DAC 输出通道
 *
 *  配置 DAC12 用于 4-20mA 输出。
 *  DAC Channel 2 用于初始化/校准，Channel 1 用于实际输出。
 * ==================================================================== */
void XTR111_Init(void)
{
    /*
     * RA6M5 DAC12: 先 Open，再 Start。
     * 注意：若 FSP 配置了自动打开，此处可省略 Open。
     */
    HAL_DAC_Start(&g_dac0_ctrl, DAC_CHANNEL_2);
}

/* ====================================================================
 *  XTR111_Out — 设置 4-20mA 输出值
 *
 *  Value: 12-bit DAC 值 (0~4095)
 *  DAC_CHANNEL_1 用于实际输出。
 *  DAC_ALIGN_12B_R: 12-bit 右对齐（与 HAL_DAC_SetValue 接口兼容）。
 * ==================================================================== */
void XTR111_Out(int Value)
{
    HAL_DAC_SetValue(&g_dac0_ctrl, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint32_t)Value);
    HAL_DAC_Start(&g_dac0_ctrl, DAC_CHANNEL_1);
}
