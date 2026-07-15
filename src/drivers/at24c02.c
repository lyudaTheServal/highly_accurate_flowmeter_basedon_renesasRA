/*
 * at24c02.c —— RA6M5 移植版
 *
 * AT24C02 EEPROM 读写驱动。
 * 适配 RA6M5: HAL_I2C_Mem_Write/Read 已通过 hal_i2c 封装。
 * 函数逻辑与原版一致。
 */

#include "at24c02.h"

uint8_t WriteBuffer[BufferSize];
uint8_t ReadBuffer[BufferSize];
uint16_t i;

/* ====================================================================
 *  AT24C02_write — 写满 256 字节
 *
 *  以 8 字节页为单位写入（AT24C02 页大小 = 8 字节）。
 *  共 32 页 = 256 字节。
 * ==================================================================== */
void AT24C02_write(void)
{
    for (i = 0; i < 256; i++)
        WriteBuffer[i] = i;

    printf("\r\n***************AT24C02测试*******************************\r\n");
    for (int j = 0; j < 32; j++)
    {
        if (HAL_I2C_Mem_Write(&g_i2c0_ctrl, AT24C02_Write,
                                (uint16_t)(8 * j), I2C_MEMADD_SIZE_8BIT,
                                WriteBuffer + 8 * j, 8, 1000) == HAL_OK)
        {
            printf("\r\n EEPROM 24C02 Write Test OK \r\n");
            HAL_Delay(20);
        }
        else
        {
            HAL_Delay(20);
            printf("\r\n EEPROM 24C02 Write Test False \r\n");
        }
    }
}

/* ====================================================================
 *  AT24C02_read — 读取全部 256 字节
 * ==================================================================== */
void AT24C02_read(void)
{
    HAL_I2C_Mem_Read(&g_i2c0_ctrl, AT24C02_Read, 0,
                     I2C_MEMADD_SIZE_8BIT,
                     ReadBuffer, BufferSize, 0xff);
    for (i = 0; i < 256; i++)
        printf("0x%02X  ", ReadBuffer[i]);
}
