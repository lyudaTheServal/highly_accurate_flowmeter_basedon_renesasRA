/**
 * @file    hal_exti.c
 * @brief   RA6M5 ICU 外部中断实现
 *
 * 使用 ICU (Input Capture Unit) 检测按键边沿。
 * RA6M5 每个 ICU 通道可独立配置触发沿。
 *
 * 前提：FSP Configurator 中为每个按键配置 ICU Stack。
 *       触发模式：Rising（上/下/左/右），Both（OK）。
 */

#include "hal_exti.h"
#include "hal_gpio.h"

/* Renesas FSP */
#include "r_icu_api.h"

/* ====================================================================
 *  FSP ICU 控制块（由 ra_cfg/hal_data.c 生成）
 * ==================================================================== */

/*
 * 在 FSP Configurator 中配置 5 个 ICU Stack：
 *   g_external_irq0 → ICU0  (P000, DOWN 按键)
 *   g_external_irq1 → ICU1  (P001, RIGHT 按键)
 *   g_external_irq2 → ICU2  (P002, OK 按键, 双沿)
 *   g_external_irq3 → ICU3  (P003, LEFT 按键)
 *   g_external_irq4 → ICU4  (P004, UP 按键)
 */
extern const external_irq_cfg_t  g_external_irq0_cfg;
extern external_irq_ctrl_t       g_external_irq0_ctrl;
extern const external_irq_cfg_t  g_external_irq1_cfg;
extern external_irq_ctrl_t       g_external_irq1_ctrl;
extern const external_irq_cfg_t  g_external_irq2_cfg;
extern external_irq_ctrl_t       g_external_irq2_ctrl;
extern const external_irq_cfg_t  g_external_irq3_cfg;
extern external_irq_ctrl_t       g_external_irq3_ctrl;
extern const external_irq_cfg_t  g_external_irq4_cfg;
extern external_irq_ctrl_t       g_external_irq4_ctrl;

/* ====================================================================
 *  回调管理
 * ==================================================================== */

#define MAX_EXTI_CALLBACKS   8

typedef struct {
    uint16_t pin_mask;
    void   (*callback)(uint16_t pin);
} exti_callback_entry_t;

static exti_callback_entry_t exti_callbacks[MAX_EXTI_CALLBACKS];
static uint8_t exti_callback_count = 0;

/* ====================================================================
 *  实现
 * ==================================================================== */

void hal_exti_init(void)
{
    /*
     * ICU 通道通常在 BSP 初始化阶段由 FSP 自动打开。
     * 若需要手动打开：
     *
     *  R_ICU_ExternalIrqOpen(&g_external_irq0_ctrl, &g_external_irq0_cfg);
     *  R_ICU_ExternalIrqOpen(&g_external_irq1_ctrl, &g_external_irq1_cfg);
     *  ...
     *
     * 各通道的中断使能在 Open 时自动完成。
     */
    exti_callback_count = 0;
}

void hal_exti_register_callback(uint16_t pin_mask,
                                 void (*callback)(uint16_t pin))
{
    if (exti_callback_count < MAX_EXTI_CALLBACKS && callback != NULL) {
        exti_callbacks[exti_callback_count].pin_mask = pin_mask;
        exti_callbacks[exti_callback_count].callback = callback;
        exti_callback_count++;
    }
}

/**
 * @brief  外部中断分发
 *
 * 使用方式（在 isr.c 中）：
 *   void icu_irq0_isr(void) {
 *       R_ICU_ExternalIrqOpen 回调会自动调用 hal_exti_irq_handler
 *       或者在此 ISR 中直接调用 hal_exti_irq_handler(KEY_DOWN_PIN);
 *   }
 */
void hal_exti_irq_handler(uint16_t pin)
{
    for (uint8_t i = 0; i < exti_callback_count; i++) {
        if (exti_callbacks[i].pin_mask == pin) {
            if (exti_callbacks[i].callback != NULL) {
                exti_callbacks[i].callback(pin);
            }
            return;
        }
    }
}
