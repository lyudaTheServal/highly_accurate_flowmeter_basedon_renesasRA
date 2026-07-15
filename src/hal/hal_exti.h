/**
 * @file    hal_exti.h
 * @brief   RA6M5 ICU 外部中断封装 —— 兼容 STM32 HAL EXTI API
 *
 * 用输入捕获单元 (ICU) 模拟 STM32 EXTI 外部中断。
 * 5 个按键：
 *   - UP/DOWN/LEFT/RIGHT：上升沿触发
 *   - OK：双沿触发（用于长按检测）
 */

#ifndef HAL_EXTI_H
#define HAL_EXTI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  导出函数
 * ==================================================================== */

/**
 * @brief  初始化外部中断（ICU 通道）
 * @note   配置 5 路 ICU 作为按键中断输入。
 *         在 FSP Configurator 中完成 ICU Stack 配置后调用。
 */
void hal_exti_init(void);

/**
 * @brief  注册外部中断回调
 * @param  pin_mask  引脚掩码（用于区分按键，见 hal_gpio.h）
 * @param  callback  回调函数（兼容 HAL_GPIO_EXTI_Callback 签名）
 * @note   回调原型：void callback(uint16_t pin)
 */
void hal_exti_register_callback(uint16_t pin_mask,
                                 void (*callback)(uint16_t pin));

/**
 * @brief  外部中断分发处理（由 ISR 调用）
 * @param  pin  触发中断的引脚标识
 * @note   在 isr.c 的 ICU ISR 中调用此函数。
 */
void hal_exti_irq_handler(uint16_t pin);

#ifdef __cplusplus
}
#endif

#endif /* HAL_EXTI_H */
