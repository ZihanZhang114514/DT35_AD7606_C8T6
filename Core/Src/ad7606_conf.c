/**
  ******************************************************************************
  * @file    ad7606_conf.c
  * @brief   AD7606 采集节点的「参数实体定义」：
  *            - 每通道的传感器标定结构体实例  senser_1 … senser_8
  *            - 通道 → 传感器 查表 ad_senser_ch[]
  *            - 二进制帧的帧头 / 帧尾 / 分隔符字节
  *            - 多通道发送掩码 channels[]（由 AD7606_CH_EN_n 生成）
  *            - 编译期校验：启用通道必须有对应 senser_n，否则 #error
  *
  *          【新增一颗传感器 / 启用一个新通道】三步：
  *            ① ad7606_conf.h：把 AD7606_CH_EN_n 置 1
  *            ② 本文件：把下面「模板」整段取消注释，改名为 senser_n，填自己的系数，
  *               并保留那一行  #define SENSER_n_DEFINED 1
  *            ③ 本文件：ad_senser_ch[] 里把该槽位从 (AD_Sensor_t *)0 改成 &senser_n
  *          只做 ① 不做 ② → 编译期直接 #error（见文件末尾的检查）。
  ******************************************************************************
  */
#include "ad7606_conf.h"

/* ==========================================================================
 * 一、每通道的传感器标定系数
 *
 *   D(mm) = quadratic_coefficient·V² + linear_coefficient·V + constant_term
 *   输入 V 单位 mV，输出 D 单位 mm
 *
 *   命名规则：senser_<通道号>，与 AD7606_CH_EN_<通道号> 一一对应
 * ========================================================================== */

#if (AD7606_CH_EN_1)
/* V1 —— 二次拟合，区间约 V = −10.4 ~ 699.2 mV（系数来自 example.c 的 sensor1） */
AD_Sensor_t senser_1 = {
  4.37852495e-5f,   /* quadratic_coefficient : a2 */
  0.956544768f,     /* linear_coefficient    : a1 */
  62.8477975f       /* constant_term         : a0 */
};
#define SENSER_1_DEFINED 1
#endif

#if (AD7606_CH_EN_2)
/* V2 —— 一次拟合（二次项为 0），系数来自 example.c 的 sensor2 */
AD_Sensor_t senser_2 = {
  0.0f,             /* quadratic_coefficient : a2 = 0 → 退化为线性 */
  0.99837116f,      /* linear_coefficient    : a1 */
  50.90022347f      /* constant_term         : a0 */
};
#define SENSER_2_DEFINED 1
#endif

#if (AD7606_CH_EN_3)
/* V3 —— 一次拟合（二次项为 0） */
AD_Sensor_t senser_3 = {
    0.0f,      /* quadratic_coefficient : a2 */
    1.404133f, /* linear_coefficient    : a1 */
    71.594775f /* constant_term         : a0 */
};
#define SENSER_3_DEFINED 1
#endif

#if (AD7606_CH_EN_4)
/* V4 —— 一次拟合（二次项为 0） */
AD_Sensor_t senser_4 = {
    0.0f,       /* quadratic_coefficient : a2 */
    0.9958624f, /* linear_coefficient    : a1 */
    46.1549f    /* constant_term         : a0 */
};
#define SENSER_4_DEFINED 1
#endif

/* --------------------------------------------------------------------------
 * 【模板】要给 V3 ~ V8 加传感器，复制下面整段，把 3 换成对应通道号，
 *         再把 a2 / a1 / a0 换成实测拟合值，并同步 ad7606_conf.h 里的
 *         AD7606_CH_EN_n，以及本文件 ad_senser_ch[] 的对应槽位。
 *
 * #if (AD7606_CH_EN_3)
 * AD_Sensor_t senser_3 = {
 *   0.0f,             / * quadratic_coefficient : a2 * /
 *   0.99837116f,      / * linear_coefficient    : a1 * /
 *   50.90022347f      / * constant_term         : a0 * /
 * };
 * #define SENSER_3_DEFINED 1
 * #endif
 * -------------------------------------------------------------------------- */

/* ==========================================================================
 * 二、通道 → 传感器 查表
 *     多通道模式下 ad7606_put_one() 用 ad_senser_ch[通道下标] 取系数。
 *     未启用的通道填 0（NULL），永远不会被解引用，仅用于占位。
 * ========================================================================== */

AD_Sensor_t *const ad_senser_ch[AD7606_CH_NUM] = {
#if (AD7606_CH_EN_1)
  &senser_1,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_2)
  &senser_2,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_3)
  &senser_3,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_4)
  &senser_4,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_5)
  &senser_5,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_6)
  &senser_6,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_7)
  &senser_7,
#else
  (AD_Sensor_t *)0,
#endif
#if (AD7606_CH_EN_8)
  &senser_8
#else
  (AD_Sensor_t *)0
#endif
};

/* ==========================================================================
 * 三、默认传感器（单路 / 8 路模式共用的那条曲线）
 *     取「第一个被启用的通道」对应的 senser_n；
 *     若一个通道都没启用，则编译报错（没有任何标定曲线可用）。
 * ========================================================================== */

#if (AD7606_CH_EN_1)
AD_Sensor_t *ad_sensor = &senser_1;
#elif (AD7606_CH_EN_2)
AD_Sensor_t *ad_sensor = &senser_2;
#elif (AD7606_CH_EN_3)
AD_Sensor_t *ad_sensor = &senser_3;
#elif (AD7606_CH_EN_4)
AD_Sensor_t *ad_sensor = &senser_4;
#elif (AD7606_CH_EN_5)
AD_Sensor_t *ad_sensor = &senser_5;
#elif (AD7606_CH_EN_6)
AD_Sensor_t *ad_sensor = &senser_6;
#elif (AD7606_CH_EN_7)
AD_Sensor_t *ad_sensor = &senser_7;
#elif (AD7606_CH_EN_8)
AD_Sensor_t *ad_sensor = &senser_8;
#else
  #error "配置错误: AD7606_CH_EN_1..8 全为 0，没有任何传感器标定曲线可用"
#endif

/* ==========================================================================
 * 四、二进制帧的字节表（帧头 3 字节 / 帧尾 2 字节 / 分隔符 1 字节）
 * ========================================================================== */

#if (AD7606_SEND_HEX_DATA)
uint8_t hex_frame_head[3] = {0xAAu, 0x55u, 0xAAu};  /* 帧头 3 字节 */
uint8_t hex_frame_tail[2] = {0x0Du, 0x0Au};         /* 帧尾 2 字节（默认 CRLF，串口助手可按行显示） */
uint8_t hex_sep_byte      = 0xFAu;                  /* 数据块分隔符 1 字节 */
#endif

/* ==========================================================================
 * 五、多通道发送掩码：由 AD7606_CH_EN_n 生成，避免两处维护
 * ========================================================================== */

#if (AD7606_MULTI_CHANNEL && (AD7606_AIN_CHANNEL == 1))
uint8_t channels[AD7606_CH_NUM] = {
  AD7606_CH_EN_1, AD7606_CH_EN_2, AD7606_CH_EN_3, AD7606_CH_EN_4,
  AD7606_CH_EN_5, AD7606_CH_EN_6, AD7606_CH_EN_7, AD7606_CH_EN_8
};
#endif

/* ==========================================================================
 * 六、★ 编译期校验 ★
 *     多通道模式下：AD7606_CH_EN_n 置 1 的通道，必须有 senser_n 实例。
 *     缺了就在编译时报 #error（不是链接错误、也不会拖到运行期崩溃）。
 * ========================================================================== */

#if (AD7606_MULTI_CHANNEL && (AD7606_AIN_CHANNEL == 1))

  #if (AD7606_CH_EN_1) && !defined(SENSER_1_DEFINED)
    #error "配置错误: AD7606_CH_EN_1 = 1（启用 V1），但 ad7606_conf.c 里没有定义 senser_1"
  #endif

  #if (AD7606_CH_EN_2) && !defined(SENSER_2_DEFINED)
    #error "配置错误: AD7606_CH_EN_2 = 1（启用 V2），但 ad7606_conf.c 里没有定义 senser_2"
  #endif

  #if (AD7606_CH_EN_3) && !defined(SENSER_3_DEFINED)
    #error "配置错误: AD7606_CH_EN_3 = 1（启用 V3），但 ad7606_conf.c 里没有定义 senser_3"
  #endif

  #if (AD7606_CH_EN_4) && !defined(SENSER_4_DEFINED)
    #error "配置错误: AD7606_CH_EN_4 = 1（启用 V4），但 ad7606_conf.c 里没有定义 senser_4"
  #endif

  #if (AD7606_CH_EN_5) && !defined(SENSER_5_DEFINED)
    #error "配置错误: AD7606_CH_EN_5 = 1（启用 V5），但 ad7606_conf.c 里没有定义 senser_5"
  #endif

  #if (AD7606_CH_EN_6) && !defined(SENSER_6_DEFINED)
    #error "配置错误: AD7606_CH_EN_6 = 1（启用 V6），但 ad7606_conf.c 里没有定义 senser_6"
  #endif

  #if (AD7606_CH_EN_7) && !defined(SENSER_7_DEFINED)
    #error "配置错误: AD7606_CH_EN_7 = 1（启用 V7），但 ad7606_conf.c 里没有定义 senser_7"
  #endif

  #if (AD7606_CH_EN_8) && !defined(SENSER_8_DEFINED)
    #error "配置错误: AD7606_CH_EN_8 = 1（启用 V8），但 ad7606_conf.c 里没有定义 senser_8"
  #endif

#endif /* AD7606_MULTI_CHANNEL && (AD7606_AIN_CHANNEL == 1) */
