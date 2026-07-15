/**
 * @file    hal_gpio.h
 * @brief   RA6M5 EK-RA6M5 评估板 GPIO 映射
 *
 * 将 STM32 原项目的 GPIO 引脚名映射到 EK-RA6M5 Arduino / Pmod 排针。
 *
 * ==============================================================
 *  重要：以下引脚分配基于 EK-RA6M5 v1 原理图推断。
 *  拿到实际评估板后请对照原理图修正！
 * ==============================================================
 *
 * EK-RA6M5 Arduino Uno 接口（典型映射）：
 *   D0/RX  → P601     D8     → P215     A0     → P000
 *   D1/TX  → P602     D9     → P401     A1     → P001
 *   D2     → P105     D10/SS → P402     A2     → P002
 *   D3     → P106     D11/MO → P403     A3     → P003
 *   D4     → P107     D12/MI → P404     A4     → P004
 *   D5     → P108     D13/SCK→ P405     A5     → P005
 *   D6     → P109
 *   D7     → P110
 *
 * Pmod 1 (SPI) 典型引脚：
 *   SCK, MOSI, MISO, CS, 可通过 Pmod GPIO 额外接 4 根线
 *
 * Pmod 2 (I2C/UART/GPIO) 典型引脚：
 *   SCL, SDA 或 TX, RX，额外 GPIO 4 根
 */

#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include "bsp_api.h"            /* bsp_io_port_pin_t, bsp_io_level_t */

#ifdef __cplusplus
extern "C" {
#endif

/* ====================================================================
 *  BSP 电平常量（兼容 STM32 HAL）
 * ==================================================================== */

/** @brief 兼容 STM32 HAL GPIO_PIN_SET / GPIO_PIN_RESET */
#define GPIO_PIN_SET    BSP_IO_LEVEL_HIGH
#define GPIO_PIN_RESET  BSP_IO_LEVEL_LOW

/* ====================================================================
 *  ---- 引脚分组定义（按功能模块） ----
 * ==================================================================== */

/* ---------------------------------------------------------------
 *  1. ADS8689 ADC 接口（软件 bit-bang SPI）
 *
 *  原 STM32 引脚：PA0=DIN, PA1=RST, PC0=RVS, PC1=SDO,
 *                 PC2=SCLK, PC3=CS
 *
 *  EK-RA6M5 Arduino D2~D7 推荐分配：
 * --------------------------------------------------------------- */

/* ADS8689 DIN  (PA0) → Arduino D2  */
#define ADS8689_DIN_PIN         BSP_IO_PORT_01_PIN_05   /* P105 */
#define ADS8689_DIN_PORT        ((GPIO_TypeDef *)R_PORT1_BASE)

/* ADS8689 RST  (PA1) → Arduino D3  */
#define ADS8689_RST_PIN         BSP_IO_PORT_01_PIN_06   /* P106 */
#define ADS8689_RST_PORT        ((GPIO_TypeDef *)R_PORT1_BASE)

/* ADS8689 RVS  (PC0) → Arduino D4  */
#define ADS8689_RVS_PIN         BSP_IO_PORT_01_PIN_07   /* P107 */
#define ADS8689_RVS_PORT        ((GPIO_TypeDef *)R_PORT1_BASE)

/* ADS8689 SDO  (PC1) → Arduino D5  */
#define ADS8689_SDO_PIN         BSP_IO_PORT_01_PIN_08   /* P108 */
#define ADS8689_SDO_PORT        ((GPIO_TypeDef *)R_PORT1_BASE)

/* ADS8689 SCLK (PC2) → Arduino D6  */
#define ADS8689_CLK_PIN         BSP_IO_PORT_01_PIN_09   /* P109 */
#define ADS8689_CLK_PORT        ((GPIO_TypeDef *)R_PORT1_BASE)

/* ADS8689 CS   (PC3) → Arduino D7  */
#define ADS8689_CS_PIN          BSP_IO_PORT_01_PIN_10   /* P110 */
#define ADS8689_CS_PORT         ((GPIO_TypeDef *)R_PORT1_BASE)

/* ---------------------------------------------------------------
 *  2. OLED 控制引脚（SPI + GPIO）
 *
 *  原 STM32 引脚：PB0=RES, PB1=DC, PB12=CS
 *                 PB13=SCK, PB15=MOSI
 *
 *  EK-RA6M5 分配：
 *    OLED_SCK  → Pmod1 SCK
 *    OLED_MOSI → Pmod1 MOSI
 *    OLED_RES  → Arduino D8
 *    OLED_DC   → Arduino D9
 *    OLED_CS   → Arduino D10
 * --------------------------------------------------------------- */

/* OLED 硬件 SPI 引脚（Pmod1） */
#define OLED_SPI_SCK_PIN        BSP_IO_PORT_04_PIN_03   /* TODO: 对照 Pmod1 原理图修正 */
#define OLED_SPI_SCK_PORT       ((GPIO_TypeDef *)R_PORT4_BASE)
#define OLED_SPI_MOSI_PIN       BSP_IO_PORT_04_PIN_04   /* TODO: 对照 Pmod1 原理图修正 */
#define OLED_SPI_MOSI_PORT      ((GPIO_TypeDef *)R_PORT4_BASE)

/* OLED 软件控制引脚 */
#define OLED_RES_PIN            BSP_IO_PORT_02_PIN_15   /* P215 (Arduino D8) */
#define OLED_RES_PORT           ((GPIO_TypeDef *)R_PORT2_BASE)
#define OLED_RES_GPIO_Port      ((GPIO_TypeDef *)R_PORT2_BASE)   /* 兼容旧宏名 */

#define OLED_DC_PIN             BSP_IO_PORT_04_PIN_01   /* P401 (Arduino D9) */
#define OLED_DC_PORT            ((GPIO_TypeDef *)R_PORT4_BASE)
#define OLED_DC_GPIO_Port       ((GPIO_TypeDef *)R_PORT4_BASE)

#define OLED_CS_PIN             BSP_IO_PORT_04_PIN_02   /* P402 (Arduino D10) */
#define OLED_CS_PORT            ((GPIO_TypeDef *)R_PORT4_BASE)
#define OLED_CS_GPIO_Port       ((GPIO_TypeDef *)R_PORT4_BASE)

/* ---------------------------------------------------------------
 *  3. 励磁 PWM 输出（定时器 GPT0 / GPT1）
 *
 *  原 STM32 引脚：PE14=TIM1_CH4 (6.25Hz), PB9=TIM4_CH4 (12.5Hz)
 *
 *  EK-RA6M5 分配：Arduino D11/D12（PWM 输出）
 * --------------------------------------------------------------- */
#define PWM_EXCITATION_A_PIN    BSP_IO_PORT_04_PIN_03   /* P403 (Arduino D11, GPT0 GTIOC) */
#define PWM_EXCITATION_A_PORT   ((GPIO_TypeDef *)R_PORT4_BASE)
#define PWM_EXCITATION_B_PIN    BSP_IO_PORT_04_PIN_04   /* P404 (Arduino D12, GPT1 GTIOC) */
#define PWM_EXCITATION_B_PORT   ((GPIO_TypeDef *)R_PORT4_BASE)

/* ---------------------------------------------------------------
 *  4. 按键输入（外部中断 / ICU）
 *
 *  原 STM32 引脚：PE8=DOWN, PE9=RIGHT, PE10=OK,
 *                 PE11=LEFT, PE12=UP
 *
 *  EK-RA6M5 分配：Arduino A0~A4 + 板载用户按钮(S1)
 * --------------------------------------------------------------- */

/* DOWN  按键 → Arduino A0 */
#define KEY_DOWN_PIN            BSP_IO_PORT_00_PIN_00   /* P000 */
#define KEY_DOWN_PORT           ((GPIO_TypeDef *)R_PORT0_BASE)
#define down_Pin                KEY_DOWN_PIN            /* 兼容旧宏名 */
#define down_GPIO_Port          KEY_DOWN_PORT
#define down_EXTI_IRQn          ICU_IRQ0_IRQn           /* TODO: 确认 ICU 通道号 */

/* RIGHT 按键 → Arduino A1 */
#define KEY_RIGHT_PIN           BSP_IO_PORT_00_PIN_01   /* P001 */
#define KEY_RIGHT_PORT          ((GPIO_TypeDef *)R_PORT0_BASE)
#define right_Pin               KEY_RIGHT_PIN
#define right_GPIO_Port         KEY_RIGHT_PORT
#define right_EXTI_IRQn         ICU_IRQ1_IRQn

/* OK    按键 → Arduino A2 */
#define KEY_OK_PIN              BSP_IO_PORT_00_PIN_02   /* P002 */
#define KEY_OK_PORT             ((GPIO_TypeDef *)R_PORT0_BASE)
#define OK_Pin                  KEY_OK_PIN
#define OK_GPIO_Port            KEY_OK_PORT
#define OK_EXTI_IRQn            ICU_IRQ2_IRQn

/* LEFT  按键 → Arduino A3 */
#define KEY_LEFT_PIN            BSP_IO_PORT_00_PIN_03   /* P003 */
#define KEY_LEFT_PORT           ((GPIO_TypeDef *)R_PORT0_BASE)
#define left_Pin                KEY_LEFT_PIN
#define left_GPIO_Port          KEY_LEFT_PORT
#define left_EXTI_IRQn          ICU_IRQ3_IRQn

/* UP    按键 → Arduino A4 */
#define KEY_UP_PIN              BSP_IO_PORT_00_PIN_04   /* P004 */
#define KEY_UP_PORT             ((GPIO_TypeDef *)R_PORT0_BASE)
#define up_Pin                  KEY_UP_PIN
#define up_GPIO_Port            KEY_UP_PORT
#define up_EXTI_IRQn            ICU_IRQ4_IRQn

/* ---------------------------------------------------------------
 *  5. I2C EEPROM (AT24C02) 引脚
 *
 *  原 STM32 引脚：PB10=SCL, PB11=SDA (I2C2)
 *
 *  EK-RA6M5 分配：Pmod2 I2C
 * --------------------------------------------------------------- */
#define I2C_EEPROM_SCL_PIN      BSP_IO_PORT_05_PIN_11   /* TODO: 对照 Pmod2 原理图修正 */
#define I2C_EEPROM_SCL_PORT     ((GPIO_TypeDef *)R_PORT5_BASE)
#define I2C_EEPROM_SDA_PIN      BSP_IO_PORT_05_PIN_12   /* TODO: 对照 Pmod2 原理图修正 */
#define I2C_EEPROM_SDA_PORT     ((GPIO_TypeDef *)R_PORT5_BASE)

/* ---------------------------------------------------------------
 *  6. 调试 UART 引脚（printf 重定向）
 *
 *  原 STM32 引脚：PA9=TX, PA10=RX (USART1)
 *
 *  EK-RA6M5：使用板载 J-Link 虚拟串口
 *  ——通常通过 SCI0 或 SCI2 连接到调试器 VCOM
 * --------------------------------------------------------------- */
#define DEBUG_UART_TX_PIN       BSP_IO_PORT_06_PIN_02   /* P602 (Arduino D1/TX) */
#define DEBUG_UART_TX_PORT      ((GPIO_TypeDef *)R_PORT6_BASE)
#define DEBUG_UART_RX_PIN       BSP_IO_PORT_06_PIN_01   /* P601 (Arduino D0/RX) */
#define DEBUG_UART_RX_PORT      ((GPIO_TypeDef *)R_PORT6_BASE)

/* ---------------------------------------------------------------
 *  7. 未分配的备用 GPIO（原 STM32 项目中的 PA2-PA5, PB8, PC6-C9, PE13）
 *
 *  暂时映射到 Arduino / Pmod 剩余引脚或跳过
 * --------------------------------------------------------------- */
#define SPARE_IN_1_PIN          BSP_IO_PORT_00_PIN_05   /* A5 */
#define SPARE_IN_1_PORT         ((GPIO_TypeDef *)R_PORT0_BASE)

#define SPARE_OUT_1_PIN         BSP_IO_PORT_02_PIN_15   /* D8 (已用作 OLED_RES，此处仅作参考) */
#define SPARE_OUT_1_PORT        ((GPIO_TypeDef *)R_PORT2_BASE)

/* ====================================================================
 *  HAL GPIO 兼容函数声明
 * ==================================================================== */

/**
 * @brief  写 GPIO 引脚电平（兼容 HAL_GPIO_WritePin）
 * @param  port  端口基址（兼容 STM32 的 GPIOx 指针，但实际忽略）
 * @param  pin   BSP 引脚标识
 * @param  state GPIO_PIN_SET 或 GPIO_PIN_RESET
 */
void HAL_GPIO_WritePin(GPIO_TypeDef *port, bsp_io_port_pin_t pin,
                       bsp_io_level_t state);

/**
 * @brief  读 GPIO 引脚电平（兼容 HAL_GPIO_ReadPin）
 * @param  port  端口基址（兼容参数，实际忽略）
 * @param  pin   BSP 引脚标识
 * @return GPIO_PIN_SET 或 GPIO_PIN_RESET
 */
bsp_io_level_t HAL_GPIO_ReadPin(GPIO_TypeDef *port, bsp_io_port_pin_t pin);

/**
 * @brief  翻转 GPIO 引脚（兼容 HAL_GPIO_TogglePin）
 * @param  port  端口基址（兼容参数，实际忽略）
 * @param  pin   BSP 引脚标识
 */
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, bsp_io_port_pin_t pin);

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
