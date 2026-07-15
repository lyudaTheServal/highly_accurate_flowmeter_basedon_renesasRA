/**
 * @file    hal_delay.c
 * @brief   RA6M5 平台延时实现
 *
 * - delay_us()  使用 Cortex-M33 DWT 周期计数器
 * - HAL_Delay() 使用 Renesas FSP R_BSP_SoftwareDelay()
 * - HAL_GetTick() 返回全局毫秒计数器
 */

#include "hal_delay.h"

/* ====================================================================
 *  包含
 * ==================================================================== */

/* Renesas FSP */
#include "bsp_api.h"           /* R_BSP_SoftwareDelay */
#include "core_cm33.h"         /* DWT, CoreDebug */

/* 系统时钟（在 system_config.c 中定义，由 CGC 初始化后设置） */
extern uint32_t SystemCoreClock;

/* ====================================================================
 *  全局变量
 * ==================================================================== */

/** 毫秒计数器（兼容 STM32 HAL 的 uwTick） */
volatile uint32_t uwTick = 0U;

/* ====================================================================
 *  DWT 延时实现
 * ==================================================================== */

/**
 * @brief  初始化 DWT 周期计数器
 */
void hal_delay_init(void)
{
    /* 若 DWT 不存在则跳过（安全回退：CPU 启动时 DWT 始终存在） */
    if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk) == 0U)
    {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    }

    /* 使能并复位 DWT 周期计数器 */
    DWT->CYCCNT = 0U;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
 * @brief  微秒级阻塞延时
 *
 * 计算方式：cycles = udelay * (SystemCoreClock / 1000000)
 * - 120 MHz → udelay * 120
 * - 200 MHz → udelay * 200
 *
 * 最大安全值：UINT32_MAX / (SystemCoreClock/1e6) 微秒
 *   120 MHz → ~35.8 秒
 *   200 MHz → ~21.5 秒
 */
void delay_us(uint32_t udelay)
{
    if (udelay == 0U) return;

    uint32_t cycles_per_us = SystemCoreClock / 1000000U;
    uint32_t cycles = udelay * cycles_per_us;

    uint32_t start = DWT->CYCCNT;
    while ((DWT->CYCCNT - start) < cycles)
    {
        /* 自旋等待 */
    }
}

/* ====================================================================
 *  毫秒级延时
 * ==================================================================== */

/**
 * @brief  毫秒级阻塞延时
 *
 * 优先使用 FSP R_BSP_SoftwareDelay()。
 * 若 FSP 不可用（如早期初始化阶段），回退到 uwTick 自旋。
 */
void HAL_Delay(uint32_t ms)
{
    if (ms == 0U) return;

#if defined(FSP_VERSION_MAJOR) || 1
    /* FSP 可用时使用官方 API（单位：毫秒） */
    R_BSP_SoftwareDelay(ms, BSP_DELAY_UNITS_MILLISECONDS);
#else
    /* 回退：基于 uwTick 的自旋等待 */
    uint32_t tickstart = uwTick;
    while ((uwTick - tickstart) < ms)
    {
        /* 自旋 */
    }
#endif
}

/**
 * @brief  获取系统毫秒计数值
 */
uint32_t HAL_GetTick(void)
{
    return uwTick;
}

/**
 * @brief  SysTick 中断回调
 * @note   由 isr.c 中 SysTick_Handler 调用
 */
void hal_inc_tick(void)
{
    uwTick++;
}
