/*
 * oled.h —— RA6M5 移植版
 *
 * SSD1306 128x64 OLED 驱动头文件。
 * 适配 RA6M5: 替换 STM32 HAL GPIO 宏为 RA6M5 BSP 引脚。
 */

#ifndef __OLED_H__
#define __OLED_H__

#include <stdint.h>
#include "hal_gpio.h"       /* HAL_GPIO_WritePin, GPIO_PIN_SET/RESET */
#include "hal_spi.h"        /* HAL_SPI_Transmit */
#include "hal_delay.h"      /* HAL_Delay */

/* ====================================================================
 *  OLED 控制引脚宏（已映射到 EK-RA6M5）
 * ==================================================================== */

#define OLED_RES_Clr()  HAL_GPIO_WritePin(OLED_RES_PORT, OLED_RES_PIN, GPIO_PIN_RESET)
#define OLED_RES_Set()  HAL_GPIO_WritePin(OLED_RES_PORT, OLED_RES_PIN, GPIO_PIN_SET)

#define OLED_DC_Clr()   HAL_GPIO_WritePin(OLED_DC_PORT,  OLED_DC_PIN,  GPIO_PIN_RESET)
#define OLED_DC_Set()   HAL_GPIO_WritePin(OLED_DC_PORT,  OLED_DC_PIN,  GPIO_PIN_SET)

#define OLED_CS_Clr()   HAL_GPIO_WritePin(OLED_CS_PORT,  OLED_CS_PIN,  GPIO_PIN_RESET)
#define OLED_CS_Set()   HAL_GPIO_WritePin(OLED_CS_PORT,  OLED_CS_PIN,  GPIO_PIN_SET)

/* ====================================================================
 *  RA6M5 SPI 句柄（FSP 生成）
 * ==================================================================== */
extern sci_spi_instance_ctrl_t  g_spi0_ctrl;    /* OLED SPI 实例 */
#define hspi2  (&g_spi0_ctrl)                   /* 兼容旧 SPI 句柄名 */

/* ====================================================================
 *  函数声明（与原版一致）
 * ==================================================================== */

void OLED_WR_CMD(uint8_t cmd);
void OLED_WR_DATA(uint8_t data);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Display_On(void);
void OLED_Display_Off(void);
void OLED_Set_Pos(uint8_t x, uint8_t y);
void OLED_On(void);
void OLED_ShowNum(uint8_t x, uint8_t y, unsigned int num, uint8_t len, uint8_t size2, uint8_t Color_Turn);
void OLED_Showdecimal(uint8_t x, uint8_t y, float num, uint8_t z_len, uint8_t f_len, uint8_t size2, uint8_t Color_Turn);
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t Char_Size, uint8_t Color_Turn);
void OLED_ShowString(uint8_t x, uint8_t y, char *chr, uint8_t Char_Size, uint8_t Color_Turn);
void OLED_ShowCHinese(uint8_t x, uint8_t y, uint8_t no, uint8_t Color_Turn);
void OLED_DrawBMP(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t *BMP, uint8_t Color_Turn);
void OLED_DrawGIF(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t k, int m, unsigned char GIF[][m]);
void OLED_HorizontalShift(uint8_t direction);
void OLED_Some_HorizontalShift(uint8_t direction, uint8_t start, uint8_t end);
void OLED_VerticalAndHorizontalShift(uint8_t direction);
void OLED_DisplayMode(uint8_t mode);
void OLED_IntensityControl(uint8_t intensity);

/* 以下函数在原 STM32 项目中声明但未实现 */
void OLED_DrawDot(uint8_t x, uint8_t y);
void OLED_Draw_XLine(uint8_t x, uint8_t y, int length);
void OLED_Draw_YLine(uint8_t x, uint8_t y, int length);

#endif /* __OLED_H__ */
