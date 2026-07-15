# RA6M5 电磁流量计 移植项目

基于 STM32F103VET6 电磁流量计固件 → Renesas RA6M5 平台完整移植。

## 项目结构

```
ra6m5_flowmeter/
├── README.md                     # 本文件
├── src/
│   ├── hal/                      # HAL 抽象层（兼容 STM32 HAL API）
│   │   ├── hal_delay.h/c         #   delay_us(DWT) + HAL_Delay + HAL_GetTick
│   │   ├── hal_gpio.h/c          #   GPIO 引脚映射 + 读写封装
│   │   ├── hal_timer.h/c         #   GPT 定时器 + ELC 同步 + 回调分发
│   │   ├── hal_uart.h/c          #   SCI UART (printf 重定向)
│   │   ├── hal_spi.h/c           #   SCI SPI (OLED 显示)
│   │   ├── hal_i2c.h/c           #   SCI I2C (AT24C02 EEPROM)
│   │   ├── hal_exti.h/c          #   ICU 外部中断 (按键)
│   │   └── hal_dac.h/c           #   DAC12 (XTR111 4-20mA)
│   ├── app/                      # 应用层
│   │   ├── main.h                #   汇总头文件
│   │   ├── main.c                #   主程序 (DSP 管线 + UI)
│   │   ├── isr.c                 #   中断服务例程集合
│   │   └── system_config.c       #   板级初始化
│   └── drivers/                  # 外设驱动 (从 STM32 移植)
│       ├── ads8689.h/c           #   ADS8689 ADC (bit-bang SPI)
│       ├── oled.h/c              #   SSD1306 OLED 显示
│       ├── oledfont.h            #   字库 (纯数据，无修改)
│       ├── at24c02.h/c           #   AT24C02 EEPROM
│       ├── xtr111.h/c            #   XTR111 4-20mA 输出
│       └── keypad.h/c            #   5 按键键盘驱动
└── ra_cfg/                       # FSP 配置 (e2studio 生成)
    ├── hal_data.c/h              #   硬件配置数据
    └── pin_data.c/h              #   引脚配置数据
```

## 开发环境搭建

### 前置条件

- e2studio IDE (2024-07 或更新版本)
- FSP 5.x (Flexible Software Package)
- EK-RA6M5 评估板 (或其他 RA6M5 硬件)
- 外部模块：ADS8689 模块、SSD1306 OLED、AT24C02 EEPROM、5 键键盘、XTR111 模块

### 创建项目步骤

1. **在 e2studio 中创建新项目**
   - File → New → Renesas C/C++ Project → Renesas RA
   - 选择器件型号 (如 R7FA6M5BH3CFC)
   - Project Type: Bare Metal
   - FSP Version: 5.x

2. **导入源代码**
   - 将 `src/` 下的 hal/、app/、drivers/ 目录复制到项目 src 中
   - 将本项目文件添加到 e2studio 的编译路径

3. **FSP Configurator 配置外设**

   **必须配置的 Stack**:
   | Stack | 用途 | 通道/模式 |
   |---|---|---|
   | g_uart0 | 调试串口 | SCI UART, 115200-8N1 |
   | g_spi0 | OLED SPI | SCI SPI, Mode 0 |
   | g_i2c0 | EEPROM I2C | SCI I2C, 100kHz |
   | g_timer0 | 励磁主定时器 (TIM4) | GPT PWM, 12.5Hz |
   | g_timer1 | 励磁从定时器 (TIM1) | GPT PWM, 6.25Hz |
   | g_timer2 | ADC 采样定时器 (TIM2) | GPT 周期模式, 400Hz |
   | g_timer3 | 按键计时 (TIM3) | GPT 周期模式, 100Hz |
   | g_external_irq0~4 | 5 按键外部中断 | ICU, 上升沿/双沿 |
   | g_dac0 | XTR111 4-20mA | DAC12 |
   | g_ioport | GPIO | IOPORT |

4. **引脚分配**
   - 根据 `hal_gpio.h` 中的引脚定义，在 FSP Pin Configurator 中分配各信号
   - 对照 EK-RA6M5 原理图确认 Arduino/Pmod 引脚映射

5. **构建和烧录**
   - Project → Build All
   - Run → Debug (通过板载 J-Link)

## 定时器同步架构

```
GPT0 (12.5Hz PWM)  ──ELC──→ GPT1 (6.25Hz PWM, 计数器清零)
                    ──ELC──→ GPT2 (400Hz 周期, 计数器清零)
GPT3 (100Hz, 独立) → 按键长按计时
```

若 ELC 不支持直接 GPT→GPT 链路，自动降级为 GPT0 ISR 中软件复位。

## 关键移植变更点

| 组件 | STM32 原方案 | RA6M5 方案 |
|---|---|---|
| 平台 | STM32F103VET6, 72MHz | RA6M5, 120~200MHz |
| HAL 库 | STM32 HAL | Renesas FSP 5.x |
| 定时器 | TIM1/2/3/4 + ITR 互联 | GPT0/1/2/3 + ELC 互联 |
| GPIO | HAL_GPIO_WritePin | R_IOPORT_PinWrite |
| SPI | HAL_SPI_Transmit | R_SCI_SPI_Write |
| I2C | HAL_I2C_Mem_Write | R_SCI_I2C_Write (手动构造帧) |
| UART | HAL_UART_Transmit | R_SCI_UART_Write |
| 外部中断 | EXTI + HAL_GPIO_EXTI_Callback | ICU + callback |
| DAC | HAL_DAC_SetValue | R_DAC_Write |
| 微秒延时 | SysTick->VAL | DWT->CYCCNT |
| IDE | STM32CubeIDE | e2studio |
| 调试器 | ST-Link | J-Link (板载) |

## 验证清单

- [ ] 阶段一：LED 闪烁 + printf 输出
- [ ] 阶段三：示波器验证 PWM 12.5Hz / 6.25Hz / 400Hz 中断
- [ ] 阶段四：OLED 显示正常、I2C 扫描到 AT24C02
- [ ] 阶段五：5 个按键全部响应
- [ ] 阶段六：ADS8689 读取正常、DSP 管线输出与 STM32 版一致
- [ ] 阶段七：连续运行 1+ 小时，累计流量无漂移
