/*
 * keypad.c —— RA6M5 移植版
 *
 * 5 按键键盘驱动实现。
 * 原 STM32 项目中 key.c 为空文件 —— 所有按键处理在 main.c 的
 * HAL_GPIO_EXTI_Callback 中完成。
 *
 * RA6M5 版本提供薄封装：注册外部中断回调 + 电平读取。
 */

#include "keypad.h"

/* ====================================================================
 *  引脚查表（按键编号 → 引脚常量）
 * ==================================================================== */
static const bsp_io_port_pin_t key_pins[] = {
    KEY_UP_PIN,      /* KEY_UP    → P004 */
    KEY_DOWN_PIN,    /* KEY_DOWN  → P000 */
    KEY_LEFT_PIN,    /* KEY_LEFT  → P003 */
    KEY_RIGHT_PIN,   /* KEY_RIGHT → P001 */
    KEY_OK_PIN       /* KEY_OK    → P002 */
};

static const GPIO_TypeDef *key_ports[] = {
    KEY_UP_PORT,
    KEY_DOWN_PORT,
    KEY_LEFT_PORT,
    KEY_RIGHT_PORT,
    KEY_OK_PORT
};

/* ====================================================================
 *  实现
 * ==================================================================== */

/**
 * @brief  初始化按键中断
 *
 * 注册所有 5 个按键的 EXTI 回调到同一个处理函数。
 * 回调函数即 main.c 中的 HAL_GPIO_EXTI_Callback(uint16_t pin)。
 */
void keypad_init(void (*exti_callback)(uint16_t pin))
{
    hal_exti_init();

    hal_exti_register_callback(KEY_UP_PIN,    exti_callback);
    hal_exti_register_callback(KEY_DOWN_PIN,  exti_callback);
    hal_exti_register_callback(KEY_LEFT_PIN,  exti_callback);
    hal_exti_register_callback(KEY_RIGHT_PIN, exti_callback);
    hal_exti_register_callback(KEY_OK_PIN,    exti_callback);
}

/**
 * @brief  读取按键当前电平
 */
uint8_t keypad_read(key_id_t key)
{
    if (key >= sizeof(key_pins) / sizeof(key_pins[0]))
        return GPIO_PIN_RESET;

    return (uint8_t)HAL_GPIO_ReadPin(
        (GPIO_TypeDef *)key_ports[key],
        key_pins[key]);
}
