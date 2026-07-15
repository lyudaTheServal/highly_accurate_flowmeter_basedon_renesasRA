/*
 * oled.c —— RA6M5 移植版
 *
 * SSD1306 128x64 OLED 显示驱动。
 * 原 STM32 HAL SPI/HAL_Delay 调用已替换为 RA6M5 封装。
 * 显示逻辑（字体渲染、定位、滚动等）完全保留不变。
 */

#include "oled.h"
#include "oledfont.h"

/* ====================================================================
 *  初始化命令序列（SSD1306 标准，与原版一致）
 * ==================================================================== */
uint8_t OLED_Init_CMD_Data[] = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
    0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1,
    0xDB, 0x40, 0xA4, 0xA6, 0x8D, 0x14, 0xAF
};

/* ====================================================================
 *  OLED_Init — 初始化 OLED
 * ==================================================================== */
void OLED_Init(void)
{
    OLED_RES_Clr();
    HAL_Delay(200);
    OLED_RES_Set();

    uint8_t i = 0;
    for (i = 0; i < 23; i++)
    {
        OLED_WR_CMD(OLED_Init_CMD_Data[i]);
    }
}

/* ====================================================================
 *  OLED_WR_CMD — 写命令字节
 *
 *  RA6M5 适配：hspi2 已定义为 SPI 控制块指针。
 *  原代码 `&hspi2` 改为直接传 `hspi2`。
 * ==================================================================== */
void OLED_WR_CMD(uint8_t cmd)
{
    OLED_DC_Clr();
    OLED_CS_Clr();
    HAL_SPI_Transmit(hspi2, &cmd, 1, 100);
    OLED_CS_Set();
    OLED_DC_Set();
}

/* ====================================================================
 *  OLED_WR_DATA — 写数据字节
 * ==================================================================== */
void OLED_WR_DATA(uint8_t data)
{
    OLED_DC_Set();
    OLED_CS_Clr();
    HAL_SPI_Transmit(hspi2, &data, 1, 100);
    OLED_CS_Set();
    OLED_DC_Set();
}

/* ====================================================================
 *  OLED_On — 全屏点亮（测试用）
 * ==================================================================== */
void OLED_On(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++)
    {
        OLED_WR_CMD(0xb0 + i);    /* 页地址 0~7 */
        OLED_WR_CMD(0x00);        /* 列低地址 */
        OLED_WR_CMD(0x10);        /* 列高地址 */
        for (n = 0; n < 128; n++)
            OLED_WR_DATA(1);
    }
}

/* ====================================================================
 *  OLED_Clear — 清屏
 * ==================================================================== */
void OLED_Clear(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++)
    {
        OLED_WR_CMD(0xb0 + i);
        OLED_WR_CMD(0x00);
        OLED_WR_CMD(0x10);
        for (n = 0; n < 132; n++)
            OLED_WR_DATA(0);
    }
}

/* ====================================================================
 *  OLED_Display_On / _Off
 * ==================================================================== */
void OLED_Display_On(void)
{
    OLED_WR_CMD(0X8D);    /* DCDC 命令 */
    OLED_WR_CMD(0X14);    /* DCDC ON */
    OLED_WR_CMD(0XAF);    /* 显示开 */
}

void OLED_Display_Off(void)
{
    OLED_WR_CMD(0X8D);
    OLED_WR_CMD(0X10);    /* DCDC OFF */
    OLED_WR_CMD(0XAE);    /* 显示关 */
}

/* ====================================================================
 *  OLED_Set_Pos — 设置光标位置
 * ==================================================================== */
void OLED_Set_Pos(uint8_t x, uint8_t y)
{
    OLED_WR_CMD(0xb0 + y);
    OLED_WR_CMD(((x & 0xf0) >> 4) | 0x10);
    OLED_WR_CMD(x & 0x0f);
}

/* ====================================================================
 *  oled_pow — m^n 整数次幂
 * ==================================================================== */
unsigned int oled_pow(uint8_t m, uint8_t n)
{
    unsigned int result = 1;
    while (n--) result *= m;
    return result;
}

/* ====================================================================
 *  OLED_ShowChar — 显示单个 ASCII 字符
 * ==================================================================== */
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr,
                   uint8_t Char_Size, uint8_t Color_Turn)
{
    unsigned char c = 0, i = 0;
    c = chr - ' ';
    if (x > 128 - 1) { x = 0; y = y + 2; }

    if (Char_Size == 16)
    {
        OLED_Set_Pos(x, y);
        for (i = 0; i < 8; i++)
        {
            if (Color_Turn)
                OLED_WR_DATA(~F8X16[c * 16 + i]);
            else
                OLED_WR_DATA(F8X16[c * 16 + i]);
        }
        OLED_Set_Pos(x, y + 1);
        for (i = 0; i < 8; i++)
        {
            if (Color_Turn)
                OLED_WR_DATA(~F8X16[c * 16 + i + 8]);
            else
                OLED_WR_DATA(F8X16[c * 16 + i + 8]);
        }
    }
    else
    {
        OLED_Set_Pos(x, y);
        for (i = 0; i < 6; i++)
        {
            if (Color_Turn)
                OLED_WR_DATA(~F6x8[c][i]);
            else
                OLED_WR_DATA(F6x8[c][i]);
        }
    }
}

/* ====================================================================
 *  OLED_ShowString — 显示字符串（自动换行）
 * ==================================================================== */
void OLED_ShowString(uint8_t x, uint8_t y, char *chr,
                     uint8_t Char_Size, uint8_t Color_Turn)
{
    uint8_t j = 0;
    while (chr[j] != '\0')
    {
        OLED_ShowChar(x, y, chr[j], Char_Size, Color_Turn);
        if (Char_Size == 12)
            x += 6;
        else
            x += 8;

        if (x > 122 && Char_Size == 12) { x = 0; y++; }
        if (x > 120 && Char_Size == 16) { x = 0; y++; }
        j++;
    }
}

/* ====================================================================
 *  OLED_ShowNum — 显示无符号整数（前导零消隐）
 * ==================================================================== */
void OLED_ShowNum(uint8_t x, uint8_t y, unsigned int num,
                  uint8_t len, uint8_t size2, uint8_t Color_Turn)
{
    uint8_t t, temp;
    uint8_t enshow = 0;
    for (t = 0; t < len; t++)
    {
        temp = (num / oled_pow(10, len - t - 1)) % 10;
        if (enshow == 0 && t < (len - 1))
        {
            if (temp == 0)
            {
                OLED_ShowChar(x + (size2 / 2) * t, y, ' ', size2, Color_Turn);
                continue;
            }
            else enshow = 1;
        }
        OLED_ShowChar(x + (size2 / 2) * t, y, temp + '0', size2, Color_Turn);
    }
}

/* ====================================================================
 *  OLED_Showdecimal — 显示带符号浮点数
 * ==================================================================== */
void OLED_Showdecimal(uint8_t x, uint8_t y, float num,
                      uint8_t z_len, uint8_t f_len,
                      uint8_t size2, uint8_t Color_Turn)
{
    uint8_t t, temp, i = 0;       /* i = 负数标志 */
    uint8_t enshow;
    int z_temp, f_temp;

    if (num < 0) { z_len += 1; i = 1; num = -num; }
    z_temp = (int)num;

    /* 整数部分 */
    for (t = 0; t < z_len; t++)
    {
        temp = (z_temp / oled_pow(10, z_len - t - 1)) % 10;
        if (enshow == 0 && t < (z_len - 1))
        {
            if (temp == 0)
            {
                OLED_ShowChar(x + (size2 / 2) * t, y, ' ', size2, Color_Turn);
                continue;
            }
            else enshow = 1;
        }
        OLED_ShowChar(x + (size2 / 2) * t, y, temp + '0', size2, Color_Turn);
    }

    /* 小数点 */
    OLED_ShowChar(x + (size2 / 2) * (z_len), y, '.', size2, Color_Turn);

    /* 小数部分 */
    f_temp = (int)((num - z_temp) * (oled_pow(10, f_len)));
    for (t = 0; t < f_len; t++)
    {
        temp = (f_temp / oled_pow(10, f_len - t - 1)) % 10;
        OLED_ShowChar(x + (size2 / 2) * (t + z_len) + 5, y,
                      temp + '0', size2, Color_Turn);
    }

    /* 负号 */
    if (i == 1)
    {
        OLED_ShowChar(x, y, '-', size2, Color_Turn);
        i = 0;
    }
}

/* ====================================================================
 *  OLED_ShowCHinese — 显示 16×16 汉字
 * ==================================================================== */
void OLED_ShowCHinese(uint8_t x, uint8_t y, uint8_t no, uint8_t Color_Turn)
{
    uint8_t t = 0;
    OLED_Set_Pos(x, y);
    for (t = 0; t < 16; t++)
    {
        if (Color_Turn)
            OLED_WR_DATA(~Hzk[2 * no][t]);
        else
            OLED_WR_DATA(Hzk[2 * no][t]);
    }

    OLED_Set_Pos(x, y + 1);
    for (t = 0; t < 16; t++)
    {
        if (Color_Turn)
            OLED_WR_DATA(~Hzk[2 * no + 1][t]);
        else
            OLED_WR_DATA(Hzk[2 * no + 1][t]);
    }
}

/* ====================================================================
 *  OLED_DrawBMP — 显示位图
 * ==================================================================== */
void OLED_DrawBMP(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,
                  uint8_t *BMP, uint8_t Color_Turn)
{
    uint32_t j = 0;
    uint8_t x = 0, y = 0;

    if (y1 % 8 == 0) y = y1 / 8;
    else             y = y1 / 8 + 1;

    for (y = y0; y < y1; y++)
    {
        OLED_Set_Pos(x0, y);
        for (x = x0; x < x1; x++)
        {
            if (Color_Turn)
                OLED_WR_DATA(~BMP[j++]);
            else
                OLED_WR_DATA(BMP[j++]);
        }
    }
}

/* ====================================================================
 *  OLED_DrawGIF — 显示动图（多帧循环）
 * ==================================================================== */
void OLED_DrawGIF(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,
                  uint8_t k, int m, unsigned char GIF[][m])
{
    unsigned int j = 0;
    unsigned char x, y, i;

    if (y1 % 8 == 0) y = y1 / 8;
    else             y = y1 / 8 + 1;

    for (i = 0; i < k; i++)
    {
        j = 0;
        for (y = y0; y < y1; y++)
        {
            OLED_Set_Pos(x0, y);
            for (x = x0; x < x1; x++)
            {
                OLED_WR_DATA(GIF[i][j++]);
            }
        }
    }
}

/* ====================================================================
 *  滚动控制函数
 * ==================================================================== */

void OLED_HorizontalShift(uint8_t direction)
{
    OLED_WR_CMD(0x2e);    /* 停止滚动 */
    OLED_WR_CMD(direction);
    OLED_WR_CMD(0x00);
    OLED_WR_CMD(0x00);    /* 开始页 */
    OLED_WR_CMD(0x07);    /* 帧频 */
    OLED_WR_CMD(0x07);    /* 结束页 */
    OLED_WR_CMD(0x00);
    OLED_WR_CMD(0xff);
    OLED_WR_CMD(0x2f);    /* 开启滚动 */
}

void OLED_Some_HorizontalShift(uint8_t direction, uint8_t start, uint8_t end)
{
    OLED_WR_CMD(0x2e);
    OLED_WR_CMD(direction);
    OLED_WR_CMD(0x00);
    OLED_WR_CMD(start);
    OLED_WR_CMD(0x07);
    OLED_WR_CMD(end);
    OLED_WR_CMD(0x00);
    OLED_WR_CMD(0xff);
    OLED_WR_CMD(0x2f);
}

void OLED_VerticalAndHorizontalShift(uint8_t direction)
{
    OLED_WR_CMD(0x2e);
    OLED_WR_CMD(direction);
    OLED_WR_CMD(0x01);
    OLED_WR_CMD(0x00);
    OLED_WR_CMD(0x07);
    OLED_WR_CMD(0x07);
    OLED_WR_CMD(0x01);    /* 垂直偏移量 */
    OLED_WR_CMD(0x00);
    OLED_WR_CMD(0xff);
    OLED_WR_CMD(0x2f);
}

/* ====================================================================
 *  显示模式 / 亮度控制
 * ==================================================================== */

void OLED_DisplayMode(uint8_t mode)
{
    OLED_WR_CMD(mode);
}

void OLED_IntensityControl(uint8_t intensity)
{
    OLED_WR_CMD(0x81);
    OLED_WR_CMD(intensity);
}

/* ====================================================================
 *  未实现的桩函数
 * ==================================================================== */
void OLED_DrawDot(uint8_t x, uint8_t y)     { (void)x; (void)y; }
void OLED_Draw_XLine(uint8_t x, uint8_t y, int length) { (void)x; (void)y; (void)length; }
void OLED_Draw_YLine(uint8_t x, uint8_t y, int length) { (void)x; (void)y; (void)length; }
