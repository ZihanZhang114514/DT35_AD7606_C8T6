/**
  ******************************************************************************
  * @file    ad7606_conf.h
  * @brief   AD7606 采集节点的「全部可调参数」：
  *            - 通道启用表（AD7606_CH_EN_n，预处理器可见）
  *            - 传感器标定结构体 struct Senser 与每通道实例 senser_n 的声明
  *            - 采集 / 输出相关的所有宏
  *            - 二进制帧的帧头、帧尾、分隔符字节表与通道掩码（数组）
  *
  *          设计原则：
  *            1) main.c 只放流程逻辑，所有「要改的数值」集中到本文件和 ad7606_conf.c；
  *            2) 多通道模式下，通道启用 → 必须有对应的 senser_n，否则 **编译报错**。
  ******************************************************************************
  */
#ifndef __AD7606_CONF_H__
#define __AD7606_CONF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ==========================================================================
 * 一、采集与输出配置
 * ========================================================================== */

#define AD7606_CH_NUM       8     /* AD7606 是 8 通道 */
#define AD7606_FS_MV        5000  /* ±5V 量程（RANGE=0）时满量程 5000mV */
#define AD7606_PERIOD_MS    10    /* 采样周期 10ms → 100Hz */

#define AD7606_PRINT_RAW    0     /* 1=串口打印原始码（调试用）；0=打印 mV
                                     —— 仅在 AD7606_PRINT_MM=0 时有效 */
#define AD7606_PRINT_MM     0     /* 0=按 AD7606_PRINT_RAW 打印（原始码 / mV）
                                     1=直接打印距离（mm，1 位小数） */

#define AD7606_WAVE_TEST    0     /* 1=开机先输出 3 秒测试波形：
                                     CONVST 1kHz 方波 + SCLK 持续输出，
                                     用万用表 DC 档量 CA / RD 脚应读到 ≈1.6V，
                                     读到 0V 说明这根线没接到 MCU */

#define AD7606_AIN_CHANNEL  1     /* 选择输入通道（1-8），串口只发送对应通道数据（0=全发送） */

#define AD7606_MULTI_CHANNEL 0    /* 是否使用多通道输出
                                     （只有 AD7606_AIN_CHANNEL 为 1 时才使能）
                                     （使能后按下面的 AD7606_CH_EN_n / channels[] 决定读哪些通道，
                                       且每个被启用的通道必须有对应的 senser_n 标定结构体，
                                       否则编译期直接 #error） */

#define AD7606_SEND_HEX_DATA 0    /* 1=串口发送十六进制帧（给达妙板）；0=发送 ASCII 数据 */

#define AD7606_HEX_CH_CNT    1    /* 1=帧头后加 1 字节「本帧通道数」（仅 HEX 模式）
                                     接收端据此自适应帧长：单路=01，8 路=08，多通道=启用通道个数 */

#define AD7606_BOOT_MSG      1    /* 1=开机打印 "AD7606 ready, clk=72MHz"
                                     0=不打印（纯二进制接收端建议设 0） */

/* ==========================================================================
 * 二、通道启用表（**唯一真相源**）
 *
 *   1 = 读取并发送该通道，0 = 跳过。
 *   下面的 channels[] 数组由这 8 个宏生成，因此预处理器也能读它们，
 *   从而可以做「通道启用 → 必须有 senser_n」的编译期检查。
 *
 *   例：只读 V1/V2/V3 → AD7606_CH_EN_1/2/3 = 1，其余 0
 * ========================================================================== */

#define AD7606_CH_EN_1      1     /* V1 */
#define AD7606_CH_EN_2      1     /* V2 */
#define AD7606_CH_EN_3      0     /* V3 */
#define AD7606_CH_EN_4      0     /* V4 */
#define AD7606_CH_EN_5      0     /* V5 */
#define AD7606_CH_EN_6      0     /* V6 */
#define AD7606_CH_EN_7      0     /* V7 */
#define AD7606_CH_EN_8      0     /* V8 */

/* 取值辅助宏：AD7606_CH_EN(n) 展开成 AD7606_CH_EN_n 的值 */
#define AD7606_CH_EN(n)     AD7606_CH_EN_##n

/* ==========================================================================
 * 三、传感器标定系数结构体（结构体与数据来自 MDK-ARM/example.c）
 * ========================================================================== */

/* 红外传感器：电压(V, mV) → 距离(D, mm) 的二次拟合系数
 *     D = quadratic_coefficient·V² + linear_coefficient·V + constant_term
 *     Horner 形式： D = (a2·V + a1)·V + a0
 */
struct Senser {
  float quadratic_coefficient;   /* 距离拟合函数二次项系数 */
  float linear_coefficient;      /* 距离拟合函数线性项系数（一次项） */
  float constant_term;           /* 距离拟合函数常数项系数（零次项） */
};

typedef struct Senser AD_Sensor_t;   /* 简写别名，便于声明指针/数组 */

/* ---- 每通道一个实例，命名统一为 senser_<通道号>（1~8） ----
 * 只在「该通道被启用」时才声明 extern：这样一旦忘记定义，编译期即报错。
 * 新增传感器：在 ad7606_conf.c 里照抄一段并改名即可（见该文件注释）。 */
#if (AD7606_CH_EN_1)
extern AD_Sensor_t senser_1;
#endif
#if (AD7606_CH_EN_2)
extern AD_Sensor_t senser_2;
#endif
#if (AD7606_CH_EN_3)
extern AD_Sensor_t senser_3;
#endif
#if (AD7606_CH_EN_4)
extern AD_Sensor_t senser_4;
#endif
#if (AD7606_CH_EN_5)
extern AD_Sensor_t senser_5;
#endif
#if (AD7606_CH_EN_6)
extern AD_Sensor_t senser_6;
#endif
#if (AD7606_CH_EN_7)
extern AD_Sensor_t senser_7;
#endif
#if (AD7606_CH_EN_8)
extern AD_Sensor_t senser_8;
#endif

/* 通道 → 传感器 查表（实体在 ad7606_conf.c）
 * 多通道模式下 ad7606_put_one() 用它：ad_senser_ch[通道下标]，未启用的槽位为 NULL */
extern AD_Sensor_t *const ad_senser_ch[AD7606_CH_NUM];

/* 单路 / 8 路模式共用的「当前传感器」：默认指向 senser_1，可改 */
extern AD_Sensor_t *ad_sensor;

/* ==========================================================================
 * 四、二进制帧字节表与通道掩码（实体定义在 ad7606_conf.c）
 *
 *   帧结构（单通道/多通道统一）：
 *     [帧头 3B][通道数 1B][数据 4B][分隔符 1B] … [帧尾 2B]
 *     L = 6 + 5N
 * ========================================================================== */

#if (AD7606_SEND_HEX_DATA)
extern uint8_t hex_frame_head[3];   /* 帧头 3 字节，默认 {0xAA, 0x55, 0xAA} */
extern uint8_t hex_frame_tail[2];   /* 帧尾 2 字节，默认 {0x0D, 0x0A}（CRLF） */
extern uint8_t hex_sep_byte;        /* 数据块分隔符 1 字节，默认 0xFA */
#endif

#if (AD7606_MULTI_CHANNEL && (AD7606_AIN_CHANNEL == 1))
extern uint8_t channels[AD7606_CH_NUM];   /* 多通道掩码，由 AD7606_CH_EN_n 生成 */
#endif

#ifdef __cplusplus
}
#endif

#endif /* __AD7606_CONF_H__ */
