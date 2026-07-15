/*
 * ADS8689.c —— RA6M5 移植版
 *
 * 核心 bit-bang SPI 逻辑完全保留，仅 HAL API 调用改为 RA6M5 封装。
 * 除 include 和 GPIO 宏外，所有算法代码不变。
 */

#include "ads8689.h"

/* ====================================================================
 *  全局变量（与原版一致）
 * ==================================================================== */
unsigned char receive[4] = {0};
const float reference_voltage = 4.096;
const unsigned char range = 5;
unsigned char PoolFlag;

/* ====================================================================
 *  Ads8685_RESET — 硬件复位
 * ==================================================================== */
void Ads8685_RESET(void)
{
    ADS8689_RST_L;
    HAL_Delay(30);
    ADS8689_RST_H;
    HAL_Delay(30);
}

/* ====================================================================
 *  ReadDeviceID — 读取芯片 ID
 * ==================================================================== */
void ReadDeviceID(void)
{
    ADS8689_CS_H;
    ADS8689_CLK_L;
    ADS8689_DIN_H;
    ADS8689_RST_L;
    HAL_Delay(10);
    ADS8689_RST_H;

    ADS8689_ReadWrite(ADS8689_READ_HWORD, ADS8689_DEVICE_ID_REG, 0x0000);

    printf("ID VAL 4: %3X\r\n", receive[0]);
    printf("ID VAL 3: %3X\r\n", receive[1]);
    printf("ID VAL 2: %3X\r\n", receive[2]);
    printf("ID VAL 1: %3X\r\n", receive[3]);
}

/* ====================================================================
 *  ADS8689_ReadWrite — 核心 SPI 读写（4 字节帧）
 *
 *  RA6M5 适配：替换硬编码的 GPIOC GPIO_PIN_0/1 为宏调用。
 *  其余 bit-bang 逻辑不变。
 * ==================================================================== */
unsigned char *ADS8689_ReadWrite(unsigned char command, unsigned char address, unsigned int dat)
{
    unsigned char buff[4] = {0};
    unsigned char rece_byte = 0;
    unsigned char i = 0, j = 0, byte = 0;
    unsigned int retry = 0;

    buff[0] = command;
    buff[1] = address;
    buff[2] = ((dat >> 8) & 0xff);
    buff[3] = (dat & 0xff);

    ADS8689_CS_L;

    /* 轮询 RVS 信号等到就绪（RA6M5: 使用宏替代硬编码端口） */
    while (ADC_RVS_Status == GPIO_PIN_SET)
    {
        retry++;
        if (retry >= 0xfffe)
        {
            break;
        }
    }

    for (i = 0; i < 4; i++)
    {
        byte = buff[i];
        for (j = 0; j < 8; j++)
        {
            if (byte & 0x80)
            {
                ADS8689_DIN_H;
            }
            else
            {
                ADS8689_DIN_L;
            }
            delay_us(2);
            byte <<= 1;

            ADS8689_CLK_H;
            rece_byte <<= 1;
            if (ADC_SDO_Status == GPIO_PIN_SET)    /* RA6M5: 使用宏替代硬编码 */
            {
                rece_byte |= 0X01;
            }
            delay_us(2);

            ADS8689_CLK_L;
            delay_us(2);
        }
        receive[i] = rece_byte;
    }

    ADS8689_CLK_L;
    ADS8689_CS_H;

    return receive;
}

/* ====================================================================
 *  Ads8689_SetUnipolarity — 配置单极性模式
 * ==================================================================== */
void Ads8689_SetUnipolarity(void)
{
    Ads8685_RESET();

    ADS8689_ReadWrite(0XD2, 0X14, 0x0000);
    ADS8689_ReadWrite(0XD4, 0X14, 0x000B);    /* 单极性 5.12V */
}

/* ====================================================================
 *  ADS8689_DEMO1 — 单极性测试（死循环，仅调试用）
 * ==================================================================== */
void ADS8689_DEMO1(void)
{
    static unsigned int temp;
    static float x;

    ADS8689_CS_H;
    ADS8689_CLK_L;
    ADS8689_DIN_H;
    Ads8685_RESET();

    ADS8689_ReadWrite(0XD2, 0X14, 0x0000);
    ADS8689_ReadWrite(0XD4, 0X14, 0x0008);    /* 单极性 12.288V */

    while (1)
    {
        ADS8689_ReadWrite(ADS8689_NOP, 0x00, 0x0000);
        ADS8689_ReadWrite(ADS8689_NOP, 0x00, 0x0000);
        printf("AD VAL H: %3x \r\n", receive[0]);
        printf("AD VAL L: %3x \r\n", receive[1]);
        temp = ((unsigned int)receive[0] << 8) + receive[1];
        x = (float)(temp * 187.5);             /* 单极性 12.288V */
        x = x / 1000000;

        printf("电压 dianya=-%10f v\r\n", x);
        HAL_Delay(250);
        HAL_Delay(250);
    }
}

/* ====================================================================
 *  Ads8689_SetBipolarity — 配置双极性模式（生产使用）
 * ==================================================================== */
void Ads8689_SetBipolarity(void)
{
    Ads8685_RESET();

    ADS8689_ReadWrite(0XD2, 0X14, 0x0000);
    ADS8689_ReadWrite(0XD4, 0X14, 0x0000);    /* 双极性 ±12.288V */
}

/* ====================================================================
 *  ADS8689_DEMO2 — 双极性测试（死循环，仅调试用）
 * ==================================================================== */
void ADS8689_DEMO2(void)
{
    static unsigned int temp;
    static float x;

    ADS8689_CS_H;
    ADS8689_CLK_L;
    ADS8689_DIN_H;
    Ads8685_RESET();

    ADS8689_ReadWrite(0XD2, 0X14, 0x0000);
    ADS8689_ReadWrite(0XD4, 0X14, 0x0000);    /* 双极性 ±12.288V */

    while (1)
    {
        ADS8689_ReadWrite(ADS8689_NOP, 0x00, 0x0000);
        ADS8689_ReadWrite(ADS8689_NOP, 0x00, 0x0000);
        temp = ((unsigned int)receive[0] << 8) + receive[1];

        if ((temp & 0x8000) == 0x8000)        /* 补码→原码 */
            temp = 65536 - temp;

        if (temp > 32768)
            temp = temp - 32768;
        else if (temp < 32768)
            temp = 32768 - temp;
        else
            temp = 0;

        x = (float)(temp * 0.375);            /* ±12.288V */
        x = x / 1000;

        HAL_Delay(250);
        HAL_Delay(250);
    }
}

/* ====================================================================
 *  read_dianya — 读取电压值（生产函数）
 *
 *  此函数在 TIM2 ISR 中调用（400Hz），每次读取一次 ADC 转换结果。
 *  RA6M5 适配：无代码变更，仅通过 ads8689.h 的宏映射。
 * ==================================================================== */
float read_dianya(void)
{
    unsigned int tempA;
    float dianya;

    ADS8689_ReadWrite(ADS8689_NOP, 0x00, 0x0000);
    ADS8689_ReadWrite(ADS8689_NOP, 0x00, 0x0000);

    tempA = ((unsigned int)receive[0] << 8) + receive[1];

    if ((tempA & 0x8000) == 0x8000)           /* 补码转换 */
    {
        tempA = 65536 - tempA;
        PoolFlag = 1;
    }
    else
    {
        PoolFlag = 0;
    }

    /* 距离中值(32768)的偏移量 */
    if (tempA > 32768)
        tempA = tempA - 32768;
    else if (tempA < 32768)
        tempA = 32768 - tempA;
    else
        tempA = 0;

    /* ±12.288V 量程: 12.288 / 32768 = 0.000375 = 0.375 / 1000 */
    dianya = (float)(tempA * 0.375);
    dianya = dianya / 1000.0;

    if (PoolFlag == 1)
        return -dianya;
    else
        return dianya;
}
