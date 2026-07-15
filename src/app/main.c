/**
 * @file    main.c —— RA6M5 移植版
 *
 * 电磁流量计主程序。
 * 测量算法、DSP 管线、UI 逻辑完全保留。
 * MCU 初始化调用已替换为 RA6M5 FSP 等效。
 */

#include "main.h"

/* ====================================================================
 *  参数 / 配置（与原版完全一致）
 * ==================================================================== */

char units[][5] = {"L/s","L/m","L/h","m3/s","m3/m","m3/h",
                   "uk/s","uk/m","uk/h","us/s","us/m","us/h",
                   "kg/s","kg/m","kg/h","t/s","t/m","t/h"};
int units_index = 0;
int communication_address = 1;
int caliber[] = {
    3,4,5,6,7,8,9,10,12,15,20,25,32,40,45,50,55,60,65,70,
    75,80,85,90,95,100,125,150,200,250,300,320,350,400,450,500,
    550,600,650,700,750,800,850,900,950,1000,1050,1100,1150,1200,
    1250,1300,1350,1400,1450,1500,1550,1600,1650,1700,1750,1800,1850,
    1900,1950,2000,2050,2100,2150,2200,2250,2300,2350,2400,2450,2500,
    2550,2600,2650,2700,2750,2800,2850,2900,2950,3000
};
int caliber_index = 0;

int baud_rate[] = {300,600,1200,2400,4800,9600,14400,19200,38400};
int baud_rate_index = 0;

int filtering_time[] = {1,2,3,4,6,8,10,15,30,50,60};
int filtering_index = 0;

int position[5][2] = {{8,0}, {64,0}, {8,2}, {72,2}, {8,4}};

/* ====================================================================
 *  测量 / DSP 全局变量（与原版一致）
 * ==================================================================== */

#define N 10
float value_buffer[N] = {0};

float a = 0.2;                  /* 低通滤波系数 */
float k = 1;                    /* 比例常数 */
float S = 1;                    /* 管道截面积 */
volatile int t;

int direction = 1;              /* 1=正向, -1=反向 */

float instantaneous_flow;
double total_flow;
volatile float flow_rate;
char buff[16];

int page = 0;                   /* 0=测量页面, 1=参数设置页面 */
int flag = 0;                   /* 0=流速, 1=累计流量 */
int parameter_num = 0;          /* 当前编辑参数编号 */

int mode_flag = 0;
int key_time = 0;

int add_flag = 0;
int subtract_flag = 0;
int OLEDclear_flag = 0;

/* 采样缓冲 + DSP */
float caiyang[64] = {0};
int caiyang_i = 0;

/* 移动平均滤波器 */
#define WINDOW_SIZE 10
typedef struct {
    float buffer[WINDOW_SIZE];
    float sum;
    int   index;
    int   count;
} MovingMeanFilter;

MovingMeanFilter rate;

float MovingMean_Update(MovingMeanFilter *filter, float new_value);
void  MovingMean_Init(MovingMeanFilter *filter);

/* DSP 中间变量 */
volatile float qian_caiyang, hou_caiyang, original_data = 0, flow_current = 0;
volatile float x, y, z = 0;

/* ====================================================================
 *  printf 重定向到 UART
 * ==================================================================== */
PUTCHAR_PROTOTYPE
{
    HAL_UART_Transmit(&g_uart0_ctrl, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

/* ====================================================================
 *  移动平均滤波器（与原版一致）
 * ==================================================================== */
void MovingMean_Init(MovingMeanFilter *filter)
{
    for (int i = 0; i < WINDOW_SIZE; i++) {
        filter->buffer[i] = 0;
    }
    filter->sum   = 0;
    filter->index = 0;
    filter->count = 0;
}

float MovingMean_Update(MovingMeanFilter *filter, float new_value)
{
    if (filter->count >= WINDOW_SIZE) {
        filter->sum -= filter->buffer[filter->index];
    } else {
        filter->count++;
    }
    filter->buffer[filter->index] = new_value;
    filter->sum += new_value;
    filter->index = (filter->index + 1) % WINDOW_SIZE;
    return (filter->sum / filter->count);
}

/* ====================================================================
 *  HAL 兼容回调 — 按键外部中断
 *
 *  原 STM32 版使用 GPIO_Pin 标识按键。
 *  RA6M5 版通过 hal_exti 分发，pin 参数等同原值。
 * ==================================================================== */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    static int key_mode = 0;    /* 0=松开, 1=按下 (OK键) */

    if (GPIO_Pin == up_Pin) {
        add_flag = 1;
    }
    else if (GPIO_Pin == down_Pin) {
        subtract_flag = 1;
    }
    else if (GPIO_Pin == right_Pin) {
        if (page == 0) {
            if (flag == 1) flag = 0;
            else           flag += 1;
        }
        else if (page == 1) {
            if (parameter_num == 4) parameter_num = 4;
            else                    parameter_num += 1;
        }
    }
    else if (GPIO_Pin == left_Pin) {
        if (page == 0) {
            if (flag == 0) flag = 1;
            else           flag -= 1;
        }
        else if (page == 1) {
            if (parameter_num == 0) parameter_num = 0;
            else                    parameter_num -= 1;
        }
    }
    else if (GPIO_Pin == OK_Pin) {
        if ((HAL_GPIO_ReadPin(OK_GPIO_Port, OK_Pin) == GPIO_PIN_RESET) && key_mode == 1) {
            key_mode = 0;
            HAL_TIM_Base_Stop_IT(htim3);
        }
        else if ((HAL_GPIO_ReadPin(OK_GPIO_Port, OK_Pin) == GPIO_PIN_SET) && key_mode == 0) {
            key_mode = 1;
            key_time = 0;
            HAL_TIM_Base_Start_IT(htim3);
        }
    }
}

/* ====================================================================
 *  HAL 兼容回调 — 定时器溢出（DSP 管线 + 按键计时）
 *
 *  RA6M5 适配：htim 参数为 hal_timer 传递的 context 指针。
 *  通过比较 htim 与 htim1/htim2/htim3 来分发。
 *  所有 DSP 代码与原版完全一致。
 * ==================================================================== */
void HAL_TIM_PeriodElapsedCallback(void *htim)
{
    /* ---- TIM2 (GPT2): ADC 采样 @ 400Hz ---- */
    if (htim == htim2) {
        t += 1;
        caiyang[caiyang_i] = read_dianya();
        caiyang_i += 1;
    }

    /* ---- TIM1 (GPT1): DSP 帧处理 @ ~6.25Hz ---- */
    if (htim == htim1) {
        static int cishu = 0;
        qian_caiyang = 0;
        hou_caiyang  = 0;
        caiyang_i    = 0;

        for (int i = 18; i < 28; i++) {
            qian_caiyang += caiyang[i];
        }
        for (int i = 50; i < 60; i++) {
            hou_caiyang += caiyang[i];
        }
        original_data = (qian_caiyang - hou_caiyang);

        /* 双指数非线性补偿 */
        x = exp(-3.257f * fabsf(original_data));
        y = exp(-0.0117f * fabsf(original_data));
        z = 1.0637f * x;
        z = z + 0.9689f * y;
        flow_current = direction * (1.0637f * x + 0.9689f * y) * original_data;

        /* 死区 */
        if (flow_current <= 0.001f && flow_current >= -0.001f) {
            flow_current = 0;
        }

        /* 移动平均 + IIR 低通滤波 */
        flow_rate = a * MovingMean_Update(&rate, flow_current) + (1 - a) * flow_rate;

        /* 二次死区 */
        if (flow_rate <= 0.001f && flow_rate >= -0.001f) {
            flow_rate = 0;
        }

        instantaneous_flow = flow_rate * S;
        total_flow += instantaneous_flow * 0.2;
        cishu += 1;
    }

    /* ---- TIM3 (GPT3): 按键长按计时 @ 100Hz ---- */
    if (htim == htim3) {
        key_time += 1;
        if (key_time >= 200) {
            key_time     = 0;
            mode_flag    = 1;
            OLEDclear_flag = 1;
            HAL_TIM_Base_Stop_IT(htim3);
        }
    }
}

/* ====================================================================
 *  主函数入口
 * ==================================================================== */
int main(void)
{
    /* ---- RA6M5 系统初始化 ---- */
    System_Init();              /* HAL_Init + SystemClock_Config + GPIO */
    SystemClock_Config();

    /* ---- HAL 抽象层初始化 ---- */
    hal_delay_init();           /* DWT 周期计数器（delay_us 依赖） */
    hal_timer_init();           /* GPT 定时器 */
    hal_elc_init();             /* ELC 同步链路 */
    hal_exti_init();            /* ICU 外部中断 */
    keypad_init(HAL_GPIO_EXTI_Callback);  /* 注册按键回调 */

    /* ---- 外设驱动初始化 ---- */
    /* XTR111 4-20mA（可选） */
    /* XTR111_Init(); */
    /* XTR111_Out(2048); */

    MovingMean_Init(&rate);

    OLED_Init();
    OLED_Clear();
    OLED_ShowString(8, 3, "Welcome to use!", 16, 0);
    HAL_Delay(1000);
    OLED_Clear();

    /* EEPROM 参数写入（原代码注释掉） */
    /* AT24C02_write(); */

    Ads8689_SetBipolarity();    /* ADC 配置：双极性 ±12.288V */
    ReadDeviceID();             /* 打印芯片 ID */

    /* ---- 启动定时器 ---- */
    /* 注册回调 */
    hal_timer_register_callback(GPT_CH_TIM4, NULL, NULL);        /* GPT0: 仅 PWM，无回调 */
    hal_timer_register_callback(GPT_CH_TIM1, HAL_TIM_PeriodElapsedCallback, htim1);
    hal_timer_register_callback(GPT_CH_TIM2, HAL_TIM_PeriodElapsedCallback, htim2);
    hal_timer_register_callback(GPT_CH_TIM3, HAL_TIM_PeriodElapsedCallback, htim3);

    /* 启动 PWM 和中断 */
    HAL_TIM_PWM_Start(htim1, TIM_CHANNEL_4);     /* GPT1: 6.25Hz 励磁 PWM */
    HAL_TIM_PWM_Start(htim4, TIM_CHANNEL_4);     /* GPT0: 12.5Hz 励磁 PWM (先启从后启主) */
    HAL_TIM_Base_Start_IT(htim2);                /* GPT2: 400Hz 采样 */
    HAL_TIM_Base_Start_IT(htim1);                /* GPT1: DSP 计算 */
    HAL_Delay(100);

    /* EEPROM 参数读取 */
    /* AT24C02_read(); */

    /* =================================================================
     *  主循环：OLED UI
     * ================================================================= */
    while (1)
    {
        /* ---- 页面切换 ---- */
        if (mode_flag == 1) {
            mode_flag = 0;
            OLED_Clear();
            if (page == 0) {
                page = 1;
                parameter_num = 0;
            }
            else if (page == 1) {
                page = 0;
            }
        }

        if (OLEDclear_flag == 1) {
            OLEDclear_flag = 0;
            OLED_Clear();
        }

        /* ---- 测量页面 ---- */
        if (page == 0) {
            /* 瞬时流量 */
            OLED_ShowString(32, 0, "+", 16, 0);
            sprintf(buff, "%08.4f", instantaneous_flow);
            OLED_ShowString(48, 0, buff, 16, 0);
            OLED_ShowString(0, 2, "@", 16, 0);
            OLED_ShowString(8, 2, "...", 16, 0);
            OLED_ShowString(48, 2, ":00", 16, 0);
            OLED_ShowString(96, 2, "m3/h", 16, 0);

            /* 流速 / 累计 */
            if (flag == 0) {
                OLED_ShowString(0, 4, "FLS", 16, 0);
                sprintf(buff, "%08.4f", flow_rate);
                OLED_ShowString(32, 4, buff, 16, 0);
                OLED_ShowString(96, 4, "m3/h", 16, 0);
            }
            else if (flag == 1) {
                OLED_ShowString(0, 4, "ACC", 16, 0);
                sprintf(buff, "%010.2f", total_flow);
                OLED_ShowString(32, 4, buff, 16, 0);
                OLED_ShowString(112, 4, "m3", 16, 0);
            }

            /* 运行时间 */
            sprintf(buff, "%02d:%02d:%02d",
                    (t / 200) / 3600,
                    ((t / 200) % 3600) / 60,
                    (t / 200) % 60);
            OLED_ShowString(56, 6, buff, 16, 0);
        }

        /* ---- 参数设置页面 ---- */
        else if (page == 1) {
            /* UP 键 → 递增 */
            if (add_flag == 1) {
                add_flag = 0;
                switch (parameter_num) {
                    case 0:
                        if (communication_address == 254) communication_address = 1;
                        else communication_address += 1;
                        break;
                    case 1:
                        if (baud_rate_index == 8) baud_rate_index = 0;
                        else baud_rate_index += 1;
                        break;
                    case 2:
                        if (caliber_index == 85) caliber_index = 0;
                        else caliber_index += 1;
                        break;
                    case 3:
                        if (units_index == 17) units_index = 0;
                        else units_index += 1;
                        break;
                    case 4:
                        if (filtering_index == 10) filtering_index = 0;
                        else filtering_index += 1;
                        break;
                }
            }

            /* DOWN 键 → 递减 */
            if (subtract_flag == 1) {
                subtract_flag = 0;
                switch (parameter_num) {
                    case 0:
                        if (communication_address == 1) communication_address = 254;
                        else communication_address -= 1;
                        break;
                    case 1:
                        if (baud_rate_index == 0) baud_rate_index = 8;
                        else baud_rate_index -= 1;
                        break;
                    case 2:
                        if (caliber_index == 0) caliber_index = 85;
                        else caliber_index -= 1;
                        break;
                    case 3:
                        if (units_index == 0) units_index = 17;
                        else units_index -= 1;
                        break;
                    case 4:
                        if (filtering_index == 0) filtering_index = 10;
                        else filtering_index -= 1;
                        break;
                }
            }

            /* 渲染参数 */
            OLED_ShowString(position[parameter_num][0], position[parameter_num][1],
                           "      ", 16, 0);
            OLED_ShowNum(8, 0, communication_address, 3, 16, 0);
            OLED_ShowNum(64, 0, baud_rate[baud_rate_index], 5, 16, 0);
            OLED_ShowNum(8, 2, caliber[caliber_index], 4, 16, 0);
            OLED_ShowString(72, 2, units[units_index], 16, 0);
            OLED_ShowNum(8, 4, filtering_time[filtering_index], 2, 16, 0);
        }
    }
}

/* ====================================================================
 *  系统初始化函数
 * ==================================================================== */

/**
 * @brief  替代 HAL_Init + 外设初始化
 *
 * RA6M5 使用 FSP 的 R_BSP_Init() 完成 SysTick / NVIC / CGC 初始化。
 * 所有外设的 Open 在 FSP 自动生成的 hal_data.c 中完成。
 */
void System_Init(void)
{
    /* R_BSP_Init 配置 SysTick, NVIC 优先级分组, CGC */
    /* 由 FSP 自动生成，在此处调用 */
    /* R_BSP_Init(); -- 若 FSP 未自动调用则取消注释 */
}

/**
 * @brief  系统时钟配置（替代 STM32 SystemClock_Config）
 *
 * RA6M5 CGC 由 FSP Configurator 配置。
 * SystemCoreClock 由 R_BSP_Init / CGC 初始化后设置。
 * 默认目标：120MHz（可配 HOCO / 外部晶振）。
 */
void SystemClock_Config(void)
{
    /*
     * RA6M5 CGC 配置在 FSP Configurator -> Clocks 标签页中完成。
     *
     * 典型设置：
     *   主时钟源：HOCO (内部高速振荡器) 或 外部晶振
     *   PLL 分频/倍频 → 120MHz
     *   SystemCoreClock = 120000000
     *
     * 代码层面无需额外操作（FSP CGC Stack 自动处理）。
     */
}

/* ====================================================================
 *  错误处理
 * ==================================================================== */
void Error_Handler(void)
{
    __disable_irq();
    while (1) { }
}
