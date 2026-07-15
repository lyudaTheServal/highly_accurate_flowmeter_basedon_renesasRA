/*
 * keypad.h —— RA6M5 移植版
 *
 * 5 按键键盘驱动头文件。
 * 原 STM32 项目中 key.h 为空壳 —— 按键逻辑直接写在 main.c 的
 * HAL_GPIO_EXTI_Callback 中。
 *
 * RA6M5 版本提供按键状态接口（使用 hal_exti + hal_gpio）。
 */

#ifndef KEYPAD_H_
#define KEYPAD_H_

#include <stdint.h>
#include "hal_gpio.h"       /* 按键引脚定义 */
#include "hal_exti.h"       /* 外部中断注册 */

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  按键编号
 * ==================================================================== */
typedef enum {
    KEY_UP    = 0,
    KEY_DOWN  = 1,
    KEY_LEFT  = 2,
    KEY_RIGHT = 3,
    KEY_OK    = 4,
    KEY_NONE  = 0xFF
} key_id_t;

/* ====================================================================
 *  函数声明
 * ==================================================================== */

/**
 * @brief  初始化按键（注册 ICU 中断回调）
 * @note   调用 hal_exti_init() 并注册各按键回调。
 *         回调函数在 main.c 中实现（HAL_GPIO_EXTI_Callback）。
 */
void keypad_init(void (*exti_callback)(uint16_t pin));

/**
 * @brief  读取按键当前电平（去抖由外部处理）
 * @param  key  按键编号
 * @return GPIO_PIN_SET(按下) 或 GPIO_PIN_RESET(释放)
 */
uint8_t keypad_read(key_id_t key);

#ifdef __cplusplus
}
#endif

#endif /* KEYPAD_H_ */
