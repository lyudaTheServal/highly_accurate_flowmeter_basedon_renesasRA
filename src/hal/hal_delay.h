/**
 * @file    hal_delay.h
 * @brief   RA6M5 平台延时函数 —— 兼容 STM32 HAL API
 *
 * 使用 DWT 周期计数器实现微秒级延时，消除对 SysTick->VAL 的直接依赖。
 */

#ifndef HAL_DELAY_H
#define HAL_DELAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  导出宏（兼容 STM32 HAL）
 * ==================================================================== */

/** 无限等待超时值（与原 HAL_MAX_DELAY 兼容） */
#define HAL_MAX_DELAY  0xFFFFFFFFUL

/* ====================================================================
 *  导出函数
 * ==================================================================== */

/**
 * @brief  初始化 DWT 周期计数器（需在 main 中调用一次）
 * @note   使能 DWT->CYCCNT 用于 delay_us()。
 *         在 R_BSP_Init() 或 SystemCoreClock 设置之后调用。
 */
void hal_delay_init(void);

/**
 * @brief  微秒级阻塞延时（替代 STM32 的 SysTick->VAL 方案）
 * @param  udelay  延时微秒数
 * @note   基于 DWT->CYCCNT 实现，精度取决于 SystemCoreClock。
 *         最大安全延时 ≈ UINT32_MAX / (SystemCoreClock/1e6) 微秒（约 35 秒 @120MHz）。
 */
void delay_us(uint32_t udelay);

/**
 * @brief  毫秒级阻塞延时（兼容 HAL_Delay）
 * @param  ms  延时毫秒数
 * @note   内部调用 R_BSP_SoftwareDelay()，若不可用则回退到 uwTick 自旋。
 */
void HAL_Delay(uint32_t ms);

/**
 * @brief  获取系统毫秒计数值（兼容 HAL_GetTick）
 * @return 自 SysTick 初始化以来的毫秒数
 */
uint32_t HAL_GetTick(void);

/**
 * @brief  SysTick 中断处理（由 isr.c 中 SysTick_Handler 调用）
 */
void hal_inc_tick(void);

/* ====================================================================
 *  全局变量（兼容 STM32 HAL）
 * ==================================================================== */
extern volatile uint32_t uwTick;

#ifdef __cplusplus
}
#endif

#endif /* HAL_DELAY_H */
