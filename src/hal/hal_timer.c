/**
 * @file    hal_timer.c
 * @brief   RA6M5 GPT 定时器实现 —— 兼容 STM32 HAL TIM API
 *
 * ============================================================
 *  定时器参数映射（以 PCLKD = 120MHz 为基准）：
 * ============================================================
 *
 *  TIM4/GPT0  (主时钟，PWM 12.5Hz)：
 *    PCLKD / (2999+1) = 40kHz,  period=3199  →  12.5Hz
 *
 *  TIM1/GPT1  (从定时器，PWM 6.25Hz)：
 *    PCLKD / (2999+1) = 40kHz,  period=6399  →  6.25Hz
 *
 *  TIM2/GPT2  (采样定时器，400Hz)：
 *    PCLKD / (1499+1) = 80kHz,  period=199   →  400Hz
 *
 *  TIM3/GPT3  (按键计时，100Hz)：
 *    PCLKD / (119+1)  = 1MHz,   period=9999  →  100Hz
 *
 * ============================================================
 *  中断优先级（与原 STM32 一致）：
 *    GPT2 = prio 0 (最高, 400Hz 采样)
 *    GPT1 = prio 1 (DSP 计算)
 *    GPT3 = prio 2 (按键计时)
 * ============================================================
 */

#include "hal_timer.h"
#include "hal_delay.h"

/* Renesas FSP 头文件 */
#include "r_gpt_api.h"          /* R_GPT_* */
#include "r_elc_api.h"          /* R_ELC_* (若可用) */
#include "bsp_api.h"

/* 系统时钟 */
extern uint32_t SystemCoreClock;

/* ====================================================================
 *  常量 —— 定时器配置参数（从 STM32 原值直接翻译）
 * ==================================================================== */

/*
 * 基准时钟选择说明：
 *
 * 原 STM32 使用 72MHz APB1/APB2 定时器时钟。
 * RA6M5 GPT 通常使用 PCLKD（Peripheral Module Clock D）。
 * PCLKD 默认 = PLL / 2 或 PLL / 4，取决于 CGC 配置。
 *
 * 这里假设 PCLKD = 120MHz（即 SystemCoreClock = 120MHz 且 PCLKD 未分频）。
 * 预分频值已按比例缩放以匹配原始定时器频率。
 */

/* ---- GPT0 = TIM4 (主定时器，12.5Hz PWM) ---- */
#define TIM4_PSC    2999U       /* PCLKD / 3000 = 40kHz */
#define TIM4_ARR    3199U       /* 40kHz / 3200 = 12.5Hz */
#define TIM4_PULSE  1599U       /* 50% 占空比 */

/* ---- GPT1 = TIM1 (从定时器，6.25Hz PWM) ---- */
#define TIM1_PSC    2999U       /* PCLKD / 3000 = 40kHz */
#define TIM1_ARR    6399U       /* 40kHz / 6400 = 6.25Hz */
#define TIM1_PULSE  3199U       /* 50% 占空比 */

/* ---- GPT2 = TIM2 (采样定时器，400Hz) ---- */
#define TIM2_PSC    1499U       /* PCLKD / 1500 = 80kHz */
#define TIM2_ARR    199U        /* 80kHz / 200 = 400Hz */

/* ---- GPT3 = TIM3 (按键计时，100Hz) ---- */
#define TIM3_PSC    119U        /* PCLKD / 120 = 1MHz */
#define TIM3_ARR    9999U       /* 1MHz / 10000 = 100Hz */

/* ====================================================================
 *  FSP GPT 控制块（由 ra_cfg/hal_data.c 生成）
 * ==================================================================== */

/*
 * 在 e2studio FSP Configurator 中需创建 4 个 GPT Stack：
 *   g_timer0 → GPT0 (TIM4), PWM 模式
 *   g_timer1 → GPT1 (TIM1), PWM 模式
 *   g_timer2 → GPT2 (TIM2), 周期模式
 *   g_timer3 → GPT3 (TIM3), 周期模式
 *
 * 以下 extern 声明指向 FSP 生成的实例。
 */
extern const timer_cfg_t    g_timer0_cfg;
extern timer_instance_ctrl_t g_timer0_ctrl;
extern const timer_cfg_t    g_timer1_cfg;
extern timer_instance_ctrl_t g_timer1_ctrl;
extern const timer_cfg_t    g_timer2_cfg;
extern timer_instance_ctrl_t g_timer2_ctrl;
extern const timer_cfg_t    g_timer3_cfg;
extern timer_instance_ctrl_t g_timer3_ctrl;

/* ====================================================================
 *  句柄导出（兼容 STM32 HAL）
 * ==================================================================== */

void *htim1 = NULL;   /* → GPT1 */
void *htim2 = NULL;   /* → GPT2 */
void *htim3 = NULL;   /* → GPT3 */
void *htim4 = NULL;   /* → GPT0 */

/* ====================================================================
 *  回调管理
 * ==================================================================== */

typedef struct {
    tim_callback_t period_elapsed;
    void         *context;
} timer_callback_entry_t;

static timer_callback_entry_t timer_callbacks[GPT_CH_MAX];

/* ====================================================================
 *  内部辅助函数
 * ==================================================================== */

/**
 * @brief  获取 GPT 句柄指针（对应通道）
 */
static inline timer_instance_ctrl_t *get_ctrl(gpt_channel_t ch)
{
    switch (ch) {
        case GPT_CH_TIM4: return &g_timer0_ctrl;
        case GPT_CH_TIM1: return &g_timer1_ctrl;
        case GPT_CH_TIM2: return &g_timer2_ctrl;
        case GPT_CH_TIM3: return &g_timer3_ctrl;
        default:          return NULL;
    }
}

/**
 * @brief  获取 GPT 配置指针
 */
static inline const timer_cfg_t *get_cfg(gpt_channel_t ch)
{
    switch (ch) {
        case GPT_CH_TIM4: return &g_timer0_cfg;
        case GPT_CH_TIM1: return &g_timer1_cfg;
        case GPT_CH_TIM2: return &g_timer2_cfg;
        case GPT_CH_TIM3: return &g_timer3_cfg;
        default:          return NULL;
    }
}

/* ====================================================================
 *  初始化
 * ==================================================================== */

/**
 * @brief  初始化所有 GPT 定时器
 *
 * 在 FSP 层面，各 GPT 的 .period_counts / .duty_cycle_counts 等
 * 参数已在 FSP Configurator 中设置。此函数只需打开各个通道。
 *
 * 若需要在代码中动态修改参数，可使用 R_GPT_PeriodSet() /
 * R_GPT_DutyCycleSet() 等 API。
 */
void hal_timer_init(void)
{
    /* 初始化句柄映射 */
    htim4 = &g_timer0_ctrl;
    htim1 = &g_timer1_ctrl;
    htim2 = &g_timer2_ctrl;
    htim3 = &g_timer3_ctrl;

    /* =
     *  注意：GPT 的 Open 通常在 BSP 初始化阶段由 FSP 自动完成。
     *  若项目配置为手动打开，则在此处依次调用 R_GPT_Open()：
     *
     *  R_GPT_Open(&g_timer0_ctrl, &g_timer0_cfg);
     *  R_GPT_Open(&g_timer1_ctrl, &g_timer1_cfg);
     *  R_GPT_Open(&g_timer2_ctrl, &g_timer2_cfg);
     *  R_GPT_Open(&g_timer3_ctrl, &g_timer3_cfg);
     * =
     */
    (void)get_ctrl; (void)get_cfg;  /* 抑制 "未使用" 警告 */
}

/* ====================================================================
 *  ELC 同步链路
 * ==================================================================== */

/**
 * @brief  建立 GPT 同步链路
 *
 * 尝试使用 ELC 硬件链接 GPT0 溢出事件 → GPT1/GPT2 复位。
 * 若 ELC 不支持所需链路，启用软件同步降级方案
 * （在 GPT0 ISR 中手动 R_GPT_Reset）。
 */
void hal_elc_init(void)
{
    /*
     * =============================================================
     *  ELC 配置示例（具体 API 取决于 FSP 版本）：
     * =============================================================
     *
     *  R_ELC_Open(&g_elc_ctrl, &g_elc_cfg);
     *
     *  // 链接 GPT0 溢出 → GPT1 计数器清零
     *  R_ELC_LinkSet(ELC_PERIPHERAL_GPT0, ELC_EVENT_GPT0_COUNTER_OVERFLOW,
     *                ELC_PERIPHERAL_GPT1, ELC_EVENT_GPT1_COUNTER_CLEAR);
     *
     *  // 链接 GPT0 溢出 → GPT2 计数器清零
     *  R_ELC_LinkSet(ELC_PERIPHERAL_GPT0, ELC_EVENT_GPT0_COUNTER_OVERFLOW,
     *                ELC_PERIPHERAL_GPT2, ELC_EVENT_GPT2_COUNTER_CLEAR);
     *
     *  R_ELC_Enable(&g_elc_ctrl);
     *
     * 注意：RA6M5 的 ELC 事件路由表有限，需查阅硬件手册
     * 确认 "GPT0 Overflow → GPT1/GPT2 Counter Clear" 是否在
     * 支持列表中。若不在，则使用下方的软件同步方案。
     * =============================================================
     */

    /*
     *  软件同步降级方案说明：
     *
     *  在 gpt0_overflow_isr() 中调用：
     *    R_GPT_Reset(&g_timer1_ctrl);   // 复位 GPT1 计数器
     *    R_GPT_Reset(&g_timer2_ctrl);   // 复位 GPT2 计数器
     *
     *  软件复位引入的抖动 ≈ 1~2 μs（ISR 进入延迟）。
     *  对于 12.5Hz (80ms) 的励磁周期，该抖动 < 0.003%，完全可接受。
     */
}

/* ====================================================================
 *  PWM 控制
 * ==================================================================== */

void HAL_TIM_PWM_Start(void *htim, uint32_t channel)
{
    timer_instance_ctrl_t *ctrl = (timer_instance_ctrl_t *)htim;
    (void)channel;  /* RA6M5 GPT 启动时整个通道一起启动 */

    R_GPT_Start(ctrl);
}

void HAL_TIM_PWM_Stop(void *htim, uint32_t channel)
{
    timer_instance_ctrl_t *ctrl = (timer_instance_ctrl_t *)htim;
    (void)channel;

    R_GPT_Stop(ctrl);
}

/* ====================================================================
 *  定时器中断控制
 * ==================================================================== */

void HAL_TIM_Base_Start_IT(void *htim)
{
    timer_instance_ctrl_t *ctrl = (timer_instance_ctrl_t *)htim;

    /* 注册回调后在启动定时器 */
    R_GPT_Start(ctrl);
}

void HAL_TIM_Base_Stop_IT(void *htim)
{
    timer_instance_ctrl_t *ctrl = (timer_instance_ctrl_t *)htim;

    R_GPT_Stop(ctrl);
}

/* ====================================================================
 *  软件同步：强制复位从定时器
 * ==================================================================== */

/**
 * @brief  强制复位 GPT1 和 GPT2 计数器（软件同步降级方案）
 * @note   在 GPT0 溢出 ISR 中调用，替代 ELC 硬件同步。
 */
void hal_timer_sync_reset_slaves(void)
{
    R_GPT_Reset(&g_timer1_ctrl);
    R_GPT_Reset(&g_timer2_ctrl);
}

/* ====================================================================
 *  回调管理
 * ==================================================================== */

void hal_timer_register_callback(gpt_channel_t channel,
                                  tim_callback_t cb, void *context)
{
    if (channel < GPT_CH_MAX) {
        timer_callbacks[channel].period_elapsed = cb;
        timer_callbacks[channel].context        = context;
    }
}

/**
 * @brief  定时器中断分发（由 isr.c 调用）
 *
 * 使用方式：在 isr.c 的 GPTx ISR 中调用：
 *   void gpt0_overflow_isr(void) {
 *       hal_timer_period_elapsed_handler(GPT_CH_TIM4);
 *   }
 */
void hal_timer_period_elapsed_handler(gpt_channel_t channel)
{
    if (channel >= GPT_CH_MAX) return;

    /*
     *  对于 GPT0（主定时器）：触发软件同步
     *  （如果 ELC 不可用）
     */
    if (channel == GPT_CH_TIM4) {
        hal_timer_sync_reset_slaves();
    }

    /* 分发回调 */
    if (timer_callbacks[channel].period_elapsed != NULL) {
        timer_callbacks[channel].period_elapsed(
            timer_callbacks[channel].context);
    }
}
