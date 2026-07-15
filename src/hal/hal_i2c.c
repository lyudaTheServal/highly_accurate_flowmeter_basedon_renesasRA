/**
 * @file    hal_i2c.c
 * @brief   RA6M5 SCI I2C 实现
 *
 * 实现 HAL_I2C_Mem_Write/Read，用于 AT24C02 EEPROM。
 *
 * RA6M5 FSP SCI I2C 不直接提供 "Mem_Write/Read"。
 * 需手动构造：
 *   Mem_Write: START → 写设备地址 → 写存储地址 → 写数据 → STOP
 *   Mem_Read:  START → 写设备地址 → 写存储地址 → RESTART → 读数据 → STOP
 *
 * 前提：FSP Configurator 中配置 SCI 通道为 Simple I2C 模式。
 *       100 kHz, 7-bit 寻址。
 */

#include "hal_i2c.h"
#include "hal_delay.h"

/* Renesas FSP */
#include "r_sci_i2c_api.h"

/* ====================================================================
 *  FSP I2C 控制块（由 ra_cfg/hal_data.c 生成）
 * ==================================================================== */

/*
 * 在 FSP Configurator 中配置：
 *   g_i2c0 → SCI I2C 通道 (100 kHz, 7-bit)
 *
 * 以下 extern 为 FSP 生成的实例。
 */
extern const i2c_cfg_t          g_i2c0_cfg;
extern sci_i2c_instance_ctrl_t  g_i2c0_ctrl;

/* ====================================================================
 *  实现
 * ==================================================================== */

/**
 * @brief  I2C 存储设备写入
 *
 * AT24C02 写时序：
 *   1. START
 *   2. 发设备地址 (0xA0, R/W=0)
 *   3. 发存储地址 (1 字节, 0~255)
 *   4. 发数据 (最多 8 字节 / 页)
 *   5. STOP
 *
 * 注意：AT24C02 页大小为 8 字节，超出需分页。
 *       此函数假设调用者已处理分页逻辑（与原 AT24C02_write 一致）。
 */
hal_status_t HAL_I2C_Mem_Write(void *handle, uint16_t dev_addr,
                                uint16_t mem_addr, uint16_t mem_addr_size,
                                uint8_t *data, uint16_t size,
                                uint32_t timeout)
{
    (void)handle;
    (void)mem_addr_size;  /* AT24C02 只用 1 字节地址 */
    (void)timeout;

    /*
     * RA6M5 SCI I2C Master Write 流程：
     *
     * 将设备地址 + 存储地址 + 数据打包为一个连续发送帧。
     * SCI I2C Master Write 在同步模式下是阻塞的。
     *
     * 构造帧：
     *   buffer[0]     = 7-bit 设备地址 + W
     *   buffer[1]     = 存储地址（低字节）
     *   buffer[2..N]  = 数据
     *
     *  设备地址 (dev_addr) 已经是 8-bit 格式 (7-bit << 1 | R/W)。
     */

    /* 打包发送帧 */
    uint8_t send_buf[258];   /* 1(dev_addr) + 1(mem_addr) + max 256(data) */

    send_buf[0] = (uint8_t)(dev_addr & 0xFE);   /* 确保 R/W=0（写） */
    send_buf[1] = (uint8_t)(mem_addr & 0xFF);

    for (uint16_t i = 0; i < size; i++) {
        send_buf[2 + i] = data[i];
    }

    fsp_err_t err = R_SCI_I2C_Write(&g_i2c0_ctrl, send_buf,
                                     (uint32_t)(size + 2), false);
    if (FSP_SUCCESS == err) {
        /* AT24C02 写周期最大 5ms，等待完成 */
        HAL_Delay(6);
        return HAL_OK;
    }
    return HAL_ERROR;
}

/**
 * @brief  I2C 存储设备读取
 *
 * AT24C02 读时序：
 *   1. START
 *   2. 发设备地址 + W (0xA0)
 *   3. 发存储地址
 *   4. RESTART
 *   5. 发设备地址 + R (0xA1)
 *   6. 读数据
 *   7. STOP
 */
hal_status_t HAL_I2C_Mem_Read(void *handle, uint16_t dev_addr,
                               uint16_t mem_addr, uint16_t mem_addr_size,
                               uint8_t *data, uint16_t size,
                               uint32_t timeout)
{
    (void)handle;
    (void)mem_addr_size;
    (void)timeout;

    /*
     * RA6M5 SCI I2C Master Read 流程：
     *
     * 对于 EEPROM 式读取，需要先发送存储地址再重新启动读。
     * 这需要两次 I2C 事务：
     *
     *   事务 1: 写设备地址(0xA0) + 存储地址（带 RESTART 标记）
     *   事务 2: 读设备地址(0xA1) + 读取数据（带 STOP 标记）
     *
     * 使用 SCI I2C Master Write 发送地址帧（带 restart=true），
     * 然后使用 SCI I2C Master Read 读取数据。
     */

    /* 1. 发送存储地址（写设备地址 + 存储地址，RESTART 而非 STOP） */
    uint8_t addr_frame[2];
    addr_frame[0] = (uint8_t)(dev_addr & 0xFE);  /* R/W=0（写地址） */
    addr_frame[1] = (uint8_t)(mem_addr & 0xFF);

    fsp_err_t err = R_SCI_I2C_Write(&g_i2c0_ctrl, addr_frame, 2, true);
    if (FSP_SUCCESS != err) {
        return HAL_ERROR;
    }

    /* 短暂延时确保 RESTART 条件建立 */
    HAL_Delay(1);

    /* 2. 读取数据（读设备地址） */
    /*    构造读设备地址帧 */
    uint8_t read_dev_addr = (uint8_t)(dev_addr | 0x01);  /* R/W=1（读） */

    err = R_SCI_I2C_Read(&g_i2c0_ctrl, &read_dev_addr, 1, false);
    if (FSP_SUCCESS != err) {
        return HAL_ERROR;
    }

    /* 3. 实际读取数据 */
    err = R_SCI_I2C_Read(&g_i2c0_ctrl, data, size, false);
    if (FSP_SUCCESS == err) {
        return HAL_OK;
    }
    return HAL_ERROR;
}
