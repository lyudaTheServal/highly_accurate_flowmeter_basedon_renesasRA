/**
 * @file    hal_timer.h
 * @brief   RA6M5 GPT 定时器抽象层 —— 兼容 STM32 HAL TIM API
 *
 * 将 STM32 的 TIM4(主)→TRGO→TIM1+TIM2(从) 同步架构
 * 映射为 RA6M5 的 GPT0+GPT1+GPT2 + ELC 同步方案。
 *
 * STM32 原定时器 → RA6M5 映射：
 * ─────────────────────────────────────────────
 *  TIM1 (APB2, Adv)  → GPT1  (PWM 6.25Hz)
 *  TIM2 (APB1, GP)   → GPT2  (400Hz周期中断)
 *  TIM3 (APB1, GP)   → GPT3  (100Hz周期中断)
 *  TIM4 (APB1, GP)   → GPT0  (PWM 12.5Hz, 主时钟)
 *
 * ============================================================
 *  ELC 同步架构：
 *
 *   GPT0 溢出 ──ELC──→ GPT1 计数器清0（周期同步）
 *   GPT0 溢出 ──ELC──→ GPT2 计数器清0（采样同步）
 *
 *  若 ELC 硬件链路不可用，降级为 GPT0 ISR 中软件复位 GPT1/GPT2。
 * ============================================================
 */

#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  类型定义（兼容 STM32 HAL）
 * ==================================================================== */

/** 定时器通道选择（兼容 STM32 HAL） */
#define TIM_CHANNEL_1    ((uint32_t)0x0000U)
#define TIM_CHANNEL_2    ((uint32_t)0x0004U)
#define TIM_CHANNEL_3    ((uint32_t)0x0008U)
#define TIM_CHANNEL_4    ((uint32_t)0x000CU)

/** 定时器句柄前向声明（兼容 STM32 HAL） */
typedef void TIM_HandleTypeDef;   /* RA6M5 下用 void* 占位 */

/** GPT 通道枚举 */
typedef enum {
    GPT_CH_TIM4 = 0,    /* GPT0 → TIM4 主定时器 */
    GPT_CH_TIM1 = 1,    /* GPT1 → TIM1 从定时器 */
    GPT_CH_TIM2 = 2,    /* GPT2 → TIM2 采样定时器 */
    GPT_CH_TIM3 = 3,    /* GPT3 → TIM3 按键定时器 */
    GPT_CH_MAX
} gpt_channel_t;

/** 定时器回调事件类型 */
typedef enum {
    TIM_EVT_PERIOD_ELAPSED = 0,   /* 溢出事件 */
    TIM_EVT_PWM_PULSE_FINISHED,   /* PWM 脉冲完成 */
} tim_event_t;

/** 定时器回调函数指针 */
typedef void (*tim_callback_t)(void *htim);

/* ====================================================================
 *  导出函数 —— 初始化
 * ==================================================================== */

/**
 * @brief  初始化所有 GPT 定时器
 * @note   必须在 FSP 配置生成后调用。
 *         依次打开 GPT0~GPT3，配置 ELC 链路。
 */
void hal_timer_init(void);

/**
 * @brief  初始化 ELC 链路
 * @note   建立 GPT0→GPT1 和 GPT0→GPT2 的 ELC 同步。
 *         若硬件不支持则降级为软件复位（由 ISR 实现）。
 */
void hal_elc_init(void);

/* ====================================================================
 *  导出函数 —— 定时器控制（兼容 STM32 HAL）
 * ==================================================================== */

/**
 * @brief  启动 PWM 输出
 * @param  htim     定时器句柄（RA6M5 用 gpt_channel_t 强转）
 * @param  channel  PWM 通道号
 */
void HAL_TIM_PWM_Start(void *htim, uint32_t channel);

/**
 * @brief  停止 PWM 输出
 * @param  htim     定时器句柄
 * @param  channel  PWM 通道号
 */
void HAL_TIM_PWM_Stop(void *htim, uint32_t channel);

/**
 * @brief  启动定时器（中断模式）
 * @param  htim     定时器句柄
 */
void HAL_TIM_Base_Start_IT(void *htim);

/**
 * @brief  停止定时器（中断模式）
 * @param  htim     定时器句柄
 */
void HAL_TIM_Base_Stop_IT(void *htim);

/* ====================================================================
 *  导出函数 —— 回调管理
 * ==================================================================== */

/**
 * @brief  注册定时器回调
 * @param  channel  定时器通道
 * @param  cb       回调函数
 * @param  context  回调上下文（即 htim 指针，用于兼容 HAL）
 */
void hal_timer_register_callback(gpt_channel_t channel,
                                  tim_callback_t cb, void *context);

/**
 * @brief  定时器溢出回调分发（由 ISR 调用）
 * @param  channel  触发中断的定时器通道
 * @note   在 isr.c 的 GPTx ISR 中调用此函数。
 */
void hal_timer_period_elapsed_handler(gpt_channel_t channel);

/* ====================================================================
 *  导出句柄（兼容 STM32 HAL 回调分发）
 * ==================================================================== */

extern void *htim1;   /* GPT1 */
extern void *htim2;   /* GPT2 */
extern void *htim3;   /* GPT3 */
extern void *htim4;   /* GPT0 */

#ifdef __cplusplus
}
#endif

#endif /* HAL_TIMER_H */
