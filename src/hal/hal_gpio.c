/**
 * @file    hal_gpio.c
 * @brief   RA6M5 GPIO 读写封装（兼容 STM32 HAL API）
 *
 * STM32 HAL 使用 GPIOx 端口 + 引脚号的方式操作 IO。
 * RA6M5 FSP 使用 ioport 单引脚访问。
 * 本层通过忽略 port 参数（仅用 pin）来适配旧 API。
 *
 * 前提：引脚已在 FSP Configurator 中配置为 GPIO 模式。
 *       调用顺序：先 R_IOPORT_Open(&g_ioport_ctrl, &g_ioport_cfg)
 *                然后这些函数即可正常工作。
 */

#include "hal_gpio.h"
#include "r_ioport_api.h"       /* R_IOPORT_PinWrite / R_IOPORT_PinRead */

/* ====================================================================
 *  全局 IOPORT 控制块（由 FSP Configurator 生成）
 * ==================================================================== */

/** FSP IOPORT 实例，在 ra_cfg/hal_data.c 中定义 */
extern ioport_instance_ctrl_t g_ioport_ctrl;

/* ====================================================================
 *  公开 API
 * ==================================================================== */

/**
 * @brief  写 GPIO 引脚
 *
 * STM32 原型的 port 参数被忽略；FSP 仅通过 pin 标识唯一引脚。
 */
void HAL_GPIO_WritePin(GPIO_TypeDef *port, bsp_io_port_pin_t pin,
                       bsp_io_level_t state)
{
    (void)port;  /* RA6M5 的 BSP pin 常量自带端口信息 */
    R_IOPORT_PinWrite(&g_ioport_ctrl, pin, state);
}

/**
 * @brief  读 GPIO 引脚
 */
bsp_io_level_t HAL_GPIO_ReadPin(GPIO_TypeDef *port, bsp_io_port_pin_t pin)
{
    bsp_io_level_t level = BSP_IO_LEVEL_LOW;

    (void)port;
    R_IOPORT_PinRead(&g_ioport_ctrl, pin, &level);

    return level;
}

/**
 * @brief  翻转 GPIO 引脚
 */
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, bsp_io_port_pin_t pin)
{
    bsp_io_level_t current;

    (void)port;
    R_IOPORT_PinRead(&g_ioport_ctrl, pin, &current);

    bsp_io_level_t next = (current == BSP_IO_LEVEL_HIGH)
                        ? BSP_IO_LEVEL_LOW
                        : BSP_IO_LEVEL_HIGH;

    R_IOPORT_PinWrite(&g_ioport_ctrl, pin, next);
}
