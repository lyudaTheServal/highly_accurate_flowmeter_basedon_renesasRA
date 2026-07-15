/**
 * @file    isr.c
 * @brief   RA6M5 中断服务例程集合
 *
 * 替代 STM32 项目的 stm32f1xx_it.c。
 *
 * 中断向量表由 FSP 自动生成（ra_gen/vector_table.c）。
 * 本文件提供各外设 ISR 中调用的用户逻辑。
 *
 * RA6M5 FSP 架构：
 *   硬件 ISR → FSP 驱动内部处理 → 用户回调 (user_callback)
 * 因此多数中断不需要手动编写裸 ISR，只需实现 FSP 回调函数。
 *
 * 本文件也提供 SysTick 中断处理（传统方式）。
 */

#include "main.h"
#include "hal_delay.h"
#include "hal_timer.h"
#include "hal_exti.h"

/* ====================================================================
 *  SysTick 中断（1ms 间隔）
 *
 *  若 FSP 未提供 SysTick 回调，则在 SysTick_Handler 中直接调用。
 *  注意：FSP 的 R_BSP_Init 默认配置 SysTick，需确认是否有冲突。
 * ==================================================================== */
void SysTick_Handler(void)
{
    hal_inc_tick();
}

/* ====================================================================
 *  GPT 定时器 FSP 用户回调
 *
 *  由各 GPT 的 ISR (FSP 内部) 调用。
 *  回调函数名遵循 FSP 约定：<instance_name>_callback。
 *
 *  前提：在 FSP Configurator 中为每个 GPT Stack 启用 "Callback"。
 *  回调事件：TIMER_EVENT_CYCLE_END（溢出事件）。
 * ==================================================================== */

/**
 * @brief  GPT0 回调（TIM4 等效，12.5Hz 励磁主定时器）
 *
 *  若 ELC 硬件同步不可用，在此 ISR 中执行软件同步：
 *     hal_timer_sync_reset_slaves();
 */
void g_timer0_callback(timer_callback_args_t *p_args)
{
    if (p_args->event == TIMER_EVENT_CYCLE_END)
    {
        hal_timer_period_elapsed_handler(GPT_CH_TIM4);
    }
}

/**
 * @brief  GPT1 回调（TIM1 等效，6.25Hz DSP 计算定时器）
 */
void g_timer1_callback(timer_callback_args_t *p_args)
{
    if (p_args->event == TIMER_EVENT_CYCLE_END)
    {
        hal_timer_period_elapsed_handler(GPT_CH_TIM1);
    }
}

/**
 * @brief  GPT2 回调（TIM2 等效，400Hz ADC 采样）
 */
void g_timer2_callback(timer_callback_args_t *p_args)
{
    if (p_args->event == TIMER_EVENT_CYCLE_END)
    {
        hal_timer_period_elapsed_handler(GPT_CH_TIM2);
    }
}

/**
 * @brief  GPT3 回调（TIM3 等效，100Hz 按键计时）
 */
void g_timer3_callback(timer_callback_args_t *p_args)
{
    if (p_args->event == TIMER_EVENT_CYCLE_END)
    {
        hal_timer_period_elapsed_handler(GPT_CH_TIM3);
    }
}

/* ====================================================================
 *  ICU 外部中断 FSP 用户回调
 *
 *  5 个按键的 ICU 通道触发时调用。
 *  回调函数名遵循 FSP 约定。
 * ==================================================================== */

/**
 * @brief  ICU0 回调 — DOWN 按键 (P000)
 */
void g_external_irq0_callback(external_irq_callback_args_t *p_args)
{
    (void)p_args;
    hal_exti_irq_handler(KEY_DOWN_PIN);
}

/**
 * @brief  ICU1 回调 — RIGHT 按键 (P001)
 */
void g_external_irq1_callback(external_irq_callback_args_t *p_args)
{
    (void)p_args;
    hal_exti_irq_handler(KEY_RIGHT_PIN);
}

/**
 * @brief  ICU2 回调 — OK 按键 (P002, 双沿)
 */
void g_external_irq2_callback(external_irq_callback_args_t *p_args)
{
    (void)p_args;
    hal_exti_irq_handler(KEY_OK_PIN);
}

/**
 * @brief  ICU3 回调 — LEFT 按键 (P003)
 */
void g_external_irq3_callback(external_irq_callback_args_t *p_args)
{
    (void)p_args;
    hal_exti_irq_handler(KEY_LEFT_PIN);
}

/**
 * @brief  ICU4 回调 — UP 按键 (P004)
 */
void g_external_irq4_callback(external_irq_callback_args_t *p_args)
{
    (void)p_args;
    hal_exti_irq_handler(KEY_UP_PIN);
}

/* ====================================================================
 *  硬件错误中断
 * ==================================================================== */

/**
 * @brief  硬件错误（HardFault / NMI / MemManage / BusFault / UsageFault）
 *
 * Cortex-M33 共享一个 HardFault 入口（可配置为细分）。
 * 在此处无限循环，调试器可在此设置断点。
 */
void HardFault_Handler(void)
{
    while (1) { }
}

void NMI_Handler(void)
{
    while (1) { }
}
