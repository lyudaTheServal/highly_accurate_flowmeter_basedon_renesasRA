/**
 * @file    system_config.c
 * @brief   RA6M5 板级初始化 —— 替代 STM32 的 MX_*_Init() 系列函数
 *
 * 在 e2studio + FSP 项目中，外设初始化由 FSP Configurator
 * 生成的 hal_data.c / pin_data.c 自动完成。
 *
 * 本文件仅提供手动打开外设的备用入口（用于需要显式控制的场景）。
 */

#include "main.h"

/**
 * @brief  手动初始化所有外设（备用）
 *
 * 若未启用 FSP "Auto Initialize" 选项，在此处依次 Open 各外设：
 *
 *   R_IOPORT_Open(&g_ioport_ctrl, &g_ioport_cfg);
 *   R_SCI_UART_Open(&g_uart0_ctrl, &g_uart0_cfg);
 *   R_SCI_SPI_Open(&g_spi0_ctrl, &g_spi0_cfg);
 *   R_SCI_I2C_Open(&g_i2c0_ctrl, &g_i2c0_cfg);
 *   R_GPT_Open(&g_timer0_ctrl, &g_timer0_cfg);   // GPT0 = TIM4
 *   R_GPT_Open(&g_timer1_ctrl, &g_timer1_cfg);   // GPT1 = TIM1
 *   R_GPT_Open(&g_timer2_ctrl, &g_timer2_cfg);   // GPT2 = TIM2
 *   R_GPT_Open(&g_timer3_ctrl, &g_timer3_cfg);   // GPT3 = TIM3
 *   R_DAC_Open(&g_dac0_ctrl, &g_dac0_cfg);
 *   R_ICU_ExternalIrqOpen(&g_external_irq0_ctrl, &g_external_irq0_cfg);
 *   ...
 *
 * 注意：若 FSP "Auto Initialize" 已启用，此函数无需调用。
 */
void MX_Peripheral_Init(void)
{
    /*
     * 实际项目中外设 Open 由 FSP 自动完成。
     * 此处留空，仅作说明用。
     */
}
