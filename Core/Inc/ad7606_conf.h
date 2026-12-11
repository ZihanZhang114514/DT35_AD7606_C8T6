/**
  ******************************************************************************
  * @file    ad7606_conf.h
  * @brief   AD7606 采集节点的「全部可调参数」：
  *            - 传感器标定系数结构体（struct Senser）及其实例
  *            - 采集 / 输出相关的所有宏
  *            - 二进制帧的帧头、帧尾、分隔符字节表与多通道掩码（数组）
  *
  *          设计原则：main.c 只放流程逻辑，所有「要改的数值」集中到本文件
  *          和 ad7606_conf.c 里，改参数不用翻 main.c。
  ******************************************************************************
  */
#ifndef __AD7606_CONF_H__
#define __AD7606_CONF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ==========================================================================
 * 一、传感器标定系数（结构体与数据来自 example.c）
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

/* 传感器实例（定义在 ad7606_conf.c） */
extern AD_Sensor_t sensor1;      /* 传感器 1：a2=4.3785e-5, a1=0.95654, a0=62.848 */
extern AD_Sensor_t sensor2;      /* 传感器 2：a2=0,        a1=0.99837, a0=50.900 */

/* 当前使用的传感器指针：改 ad7606_conf.c 里的 `ad_sensor = &sensorN;` 即可切换标定曲线 */
extern AD_Sensor_t *ad_sensor;

/* ==========================================================================
 * 二、AD7606 采集与输出配置
 * ========================================================================== */

#define AD7606_CH_NUM       8     /* AD7606 是 8 通道 */
#define AD7606_FS_MV        5000  /* ±5V 量程（RANGE=0）时满量程 5000mV */
#define AD7606_PERIOD_MS    10    /* 采样周期 10ms → 100Hz */

#define AD7606_PRINT_RAW    0     /* 1=串口打印原始码（调试用）；0=打印 mV
                                     —— 仅在 AD7606_PRINT_MM=0 时有效 */
#define AD7606_PRINT_MM     1     /* 0=按 AD7606_PRINT_RAW 打印（原始码 / mV）
                                     1=直接打印距离（mm，1 位小数） */

#define AD7606_WAVE_TEST    0     /* 1=开机先输出 3 秒测试波形：
                                     CONVST 1kHz 方波 + SCLK 持续输出，
                                     用万用表 DC 档量 CA / RD 脚应读到 ≈1.6V，
                                     读到 0V 说明这根线没接到 MCU */

#define AD7606_AIN_CHANNEL  1     /* 选择输入通道（1-8），串口只发送对应通道数据（0=全发送） */

#define AD7606_MULTI_CHANNEL 0    /* 是否使用多通道输出
                                     （只有 AD7606_AIN_CHANNEL 为 1 时才使能）
                                     （若使能，则按全局数组 channels[] 的 0/1 决定是否发送该通道）
                                     （十六进制模式下每块数据后跟 1 字节分隔符 hex_sep_byte）
                                     （ASCII 模式下各通道之间用半角逗号） */

#define AD7606_SEND_HEX_DATA 1    /* 1=串口发送十六进制帧（给达妙板）；0=发送 ASCII 数据 */

#define AD7606_HEX_CH_CNT    1    /* 1=帧头后加 1 字节「本帧通道数」（仅 HEX 模式）
                                     接收端据此自适应帧长：单路=01，8 路=08，多通道=掩码里 1 的个数 */

#define AD7606_BOOT_MSG      1    /* 1=开机打印 "AD7606 ready, clk=72MHz"
                                     0=不打印（纯二进制接收端建议设 0） */

/* ==========================================================================
 * 三、二进制帧字节表与通道掩码（实体定义在 ad7606_conf.c）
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
extern uint8_t channels[AD7606_CH_NUM];   /* 多通道掩码：channels[n]=1 → 发送 V(n+1) */
#endif

#ifdef __cplusplus
}
#endif

#endif /* __AD7606_CONF_H__ */
