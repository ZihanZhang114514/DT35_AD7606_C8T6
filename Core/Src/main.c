/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define AD7606_CH_NUM       8     /* AD7606 是 8 通道 */
#define AD7606_FS_MV        5000  /* ±5V 量程（RANGE=0）时满量程 5000mV */
#define AD7606_PERIOD_MS    10    /* 采样周期 10ms → 100Hz */
#define AD7606_PRINT_RAW    0     /* 1=串口打印原始码（调试用）；0=打印 mV
                                     —— 仅在 AD7606_PRINT_MM=0 时有效 */
#define AD7606_PRINT_MM     1     /* 0=按 AD7606_PRINT_RAW 打印（原始码 / mV）
                                     1=直接打印距离（mm，1 位小数） */
/* 标定系数（最小二乘拟合，见下方 ad7606_put_one 注释） */
#define AD7606_CAL_A        (0.99f)    /* V(mV) = A × D(mm) + B 的斜率 */
#define AD7606_CAL_B        (-46.5f)   /* 截距 */
#define AD7606_WAVE_TEST    0    /* 1=开机先输出 3 秒测试波形：
                                     CONVST 1kHz 方波 + SCLK 持续输出，
                                     用万用表 DC 档量 CA / RD 脚应读到 ≈1.6V，
                                     读到 0V 说明这根线没接到 MCU */
#define AD7606_AIN_CHANNEL 1  /* 选择输入通道（1-8）,串口会只发送对应通道数据 （0是全发送）*/
#define AD7606_SEND_HEX_DATA 0 /* 1=串口发送十六进制帧（给达妙板）；0=发送ASCII数据 */

/* ---- 二进制帧的头 / 字段分隔符 / 帧尾（仅 AD7606_SEND_HEX_DATA=1 时编译） ---- */
#define AD7606_HEX_HEAD      1       /* 1=每帧最前面发 2 字节帧头 0xAA 0x55 */
#define AD7606_HEX_SEP       1       /* 1=每个通道的数据后面跟 1 字节分隔符 */
#define AD7606_HEX_SEP_BYTE  0xFAu   /* 分隔符字节值（每通道后面都发） */
#define AD7606_HEX_TAIL      0       /* 1=整帧最后再补 1 字节帧尾（已有分隔符时一般不需要） */
#define AD7606_HEX_TAIL_BYTE 0xFAu   /* 帧尾字节值 */

/* ---- 开机文本 ---- */
#define AD7606_BOOT_MSG      1       /* 1=开机打印 "AD7606 ready, clk=72MHz"
                                        0=不打印（纯二进制接收端建议设 0） */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;

PCD_HandleTypeDef hpcd_USB_FS;

/* USER CODE BEGIN PV */
int16_t  adc_spi_data[8] = {0};   /* 8 通道原始码（二进制补码） */
static char     tx_line[80];      /* 串口输出行缓冲 */
static uint32_t t_next;           /* 下一个采样时刻 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USB_PCD_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* ============================================================================
 * AD7606 采集驱动（GPIO 模拟 SPI，主机只读，CS 为软件片选）
 *
 * 一帧 = CS 低电平期间的 8 个通道 × 16bit = 128 个 SCLK：
 *   - 通道顺序 V1 → V8（靠位置区分，帧里没有通道号/地址/校验）
 *   - 每个字 MSB 在前，16 位二进制补码（DB15 是符号位）
 *   - V1 的 MSB 由 CS 下降沿送出，之后每个 SCLK 上升沿送出下一位
 *   - 时钟空闲高，下降沿采样（与模式 2 的采样边沿一致）
 *   - 电压(mV) = 码值 × 5000 / 32768
 *
 * SCLK 由 PB14 软件翻转，MISO 从 IOC 标签 AD_MISO 对应的 PB12 读取。
 * ========================================================================== */

#define AD_CS_LOW()      HAL_GPIO_WritePin(AD_CS_GPIO_Port, AD_CS_Pin, GPIO_PIN_RESET)
#define AD_CS_HIGH()     HAL_GPIO_WritePin(AD_CS_GPIO_Port, AD_CS_Pin, GPIO_PIN_SET)
#define AD_CONVST_LOW()  HAL_GPIO_WritePin(AD_CONVST_GPIO_Port, AD_CONVST_Pin, GPIO_PIN_RESET)
#define AD_CONVST_HIGH() HAL_GPIO_WritePin(AD_CONVST_GPIO_Port, AD_CONVST_Pin, GPIO_PIN_SET)
#define AD_SCLK_LOW()    HAL_GPIO_WritePin(AD_SCLK_GPIO_Port, AD_SCLK_Pin, GPIO_PIN_RESET)
#define AD_SCLK_HIGH()   HAL_GPIO_WritePin(AD_SCLK_GPIO_Port, AD_SCLK_Pin, GPIO_PIN_SET)
#define AD_MISO_READ()   HAL_GPIO_ReadPin(AD_MISO_GPIO_Port, AD_MISO_Pin)

/* 硬件复位：RESET 高电平有效，脉宽 ≥50ns */
static void ad7606_reset(void)
{
  volatile uint8_t i;

  HAL_GPIO_WritePin(AD_RESET_GPIO_Port, AD_RESET_Pin, GPIO_PIN_SET);
  for (i = 0; i < 20u; i++) { }        /* ≈0.8µs @72MHz，远大于 50ns */
  HAL_GPIO_WritePin(AD_RESET_GPIO_Port, AD_RESET_Pin, GPIO_PIN_RESET);
  HAL_Delay(1);
}

/* 过采样设置：0=不过采样 1=×2 2=×4 3=×8 4=×16 5=×32 6=×64（OS2/OS1/OS0 二进制码） */
static void ad7606_set_os(uint8_t os)
{
  HAL_GPIO_WritePin(AD_OS0_GPIO_Port, AD_OS0_Pin, (os & 0x01u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(AD_OS1_GPIO_Port, AD_OS1_Pin, (os & 0x02u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(AD_OS2_GPIO_Port, AD_OS2_Pin, (os & 0x04u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* GPIO software SPI, mode 2: idle high and sample on the falling edge. */
static uint16_t ad7606_read_word(void)
{
  uint16_t value = 0u;
  uint8_t bit;

  for (bit = 0u; bit < 16u; bit++)
  {
    AD_SCLK_LOW();
    value = (uint16_t)((value << 1) | (AD_MISO_READ() == GPIO_PIN_SET ? 1u : 0u));
    AD_SCLK_HIGH();
  }
  return value;
}

/* 粗延时（只用于等 ADC 转换）：72MHz 下每次循环约 5 个周期，误差 ±50%，
   这里给 10µs 余量（实际 >5µs），足够覆盖无过采样时 tCONV 最大 4.15µs */
static void ad_delay_us(uint32_t us)
{
  volatile uint32_t n = us * 14u;
  while (n) { n--; }
}

/* 采集一次：CONVST 脉冲 → 等转换完成 → CS 低读 128 个 SCLK → CS 高
   返回 1 = 成功 */
static uint8_t ad7606_read(int16_t *dst)
{
  uint8_t i;

  /* ① 启动转换：CONVST 低电平 ≥25ns，上升沿开始转换 */
  AD_CONVST_LOW();
  __NOP(); __NOP(); __NOP(); __NOP();
  AD_CONVST_HIGH();

  /* ② 等转换结束 */
  ad_delay_us(20u);  /* 当前 IOC 没有 BUSY 引脚，固定等待转换完成 */

  /* ③ 一帧：CS 低 → 8 × 16bit = 128 个 SCLK → CS 高 */
  AD_CS_LOW();
  for (i = 0u; i < AD7606_CH_NUM; i++)
  {
    dst[i] = (int16_t)ad7606_read_word();  /* V1…V8，补码 */
  }
  AD_CS_HIGH();

  return 1u;
}

/* 线序自检（AD7606_WAVE_TEST=1 时用）：让 CA 出 1kHz 方波、SCLK 连续跑，
   没有示波器时用万用表 DC 档量模块上的 CA / RD 脚：
     读到 ≈1.6V  → 这根线通了
     读到 ≈0V    → 这根线没接/接错                              */
#if (AD7606_WAVE_TEST)
static void ad7606_wave_test(uint32_t ms)
{
  uint32_t t0 = HAL_GetTick();
  uint8_t  i;

  HAL_UART_Transmit(&huart1, (uint8_t *)"WAVE TEST 3s: measure CA and RD\r\n", 34u, 200u);
  while ((HAL_GetTick() - t0) < ms)
  {
    AD_CONVST_HIGH();
    ad_delay_us(500u);
    AD_CONVST_LOW();
    ad_delay_us(500u);
    for (i = 0u; i < AD7606_CH_NUM; i++)          /* 顺带让 SCLK 连续输出 */
    {
      (void)ad7606_read_word();
    }
  }
  AD_CONVST_LOW();
}
#endif  /* AD7606_WAVE_TEST */

/* 无符号整数 → ASCII，返回长度 */
static uint8_t ad_u32_to_ascii(char *buf, uint32_t v)
{
  char    tmp[10];
  uint8_t n = 0u;
  uint8_t i;

  if (v == 0u) { buf[0] = '0'; return 1u; }
  while (v) { tmp[n++] = (char)('0' + (uint8_t)(v % 10u)); v /= 10u; }
  for (i = 0u; i < n; i++) { buf[i] = tmp[n - 1u - i]; }
  return n;
}

/* 一个通道的值 → 文本
 *   AD7606_PRINT_MM = 1 → 打印距离 mm（保留 1 位小数）
 *   AD7606_PRINT_MM = 0 → 打印原始码 / mV（由 AD7606_PRINT_RAW 决定）
 *
 * 标定（最小二乘，V 单位 mV，D 单位 mm）：
 *   数据： D = [100, 150, 200]        V = [51, 105, 150]
 *   拟合： V = 0.99·D − 46.5         (R² = 0.9973，残差 −1.5 / +3 / −1.5 mV)
 *   反解： D = (V − (−46.5)) / 0.99 = (V + 46.5) / 0.99
 *   灵敏度 0.99 mV/mm ≈ 1 mV/mm；该式仅在标定区间（约 50~250 mm）可信，外推不可靠
 */
static uint16_t ad7606_put_one(char *buf, int16_t code)
{
  uint16_t n = 0u;
#if (AD7606_PRINT_MM)
  float   mv;
  float   d;
  int32_t d10;
//距离解算部分
  mv = (float)code * ((float)AD7606_FS_MV / 32768.0f);   /* 码值 → mV */
  d  = (mv - AD7606_CAL_B) / AD7606_CAL_A;               /* 反解距离 mm */
  if (d < 0.0f) { d = 0.0f; }                            /* 线性区外钳到 0 */
  d10 = (int32_t)(d * 10.0f + 0.5f);                     /* 换 0.1mm 并四舍五入 */
//发ascil还是标准浮点帧
  #if (AD7606_SEND_HEX_DATA == 0)
    n = (uint16_t)(n + ad_u32_to_ascii(&buf[n], (uint32_t)(d10 / 10)));
    buf[n++] = '.';
    buf[n++] = (char)('0' + (uint8_t)(d10 % 10));
  #else
    /* 二进制帧：每通道 4 字节
       [0] 整数毫米 高字节   [1] 整数毫米 低字节
       [2] 小数位高字节（恒为 0）   [3] 小数位（0~9，单位 0.1mm）
       PC 端解析： mm = (b[0]<<8)|b[1];  d = mm + b[3]/10.0            */
    {
      uint16_t mm = (uint16_t)(d10 / 10);      /* 整数毫米 */
      uint8_t  fr = (uint8_t)(d10 % 10);       /* 0.1mm 小数位 0~9 */
      buf[n++] = (char)(uint8_t)(mm >> 8u);    /* [0] 大端高字节 */
      buf[n++] = (char)(uint8_t)(mm & 0xFFu);  /* [1] 大端低字节 */
      buf[n++] = (char)(uint8_t)(fr >> 8u);    /* [2] 恒为 0 */
      buf[n++] = (char)(uint8_t)(fr & 0xFFu);  /* [3] 小数位 */
      /* 注意：分隔符(0xFA)不在这里发，由 ad7606_format() 在每个通道后统一追加，
         这样 ASCII 模式下同一个位置放的是逗号，两种模式结构一致 */
    }
  #endif
#else
  int32_t v;

  #if (AD7606_PRINT_RAW)
  v = (int32_t)code;                                     /* 原始码 */
  #else
  v = ((int32_t)code * AD7606_FS_MV) / 32768;            /* 码值 → mV */
  #endif
  if (v < 0) { buf[n++] = '-'; v = -v; }
  n = (uint16_t)(n + ad_u32_to_ascii(&buf[n], (uint32_t)v));
#endif
  return n;
}

/* 组一行/一帧数据：
   AD7606_AIN_CHANNEL = 0   → 8 个通道
   AD7606_AIN_CHANNEL = 1~8 → 只输出该通道
   字段内容由 AD7606_PRINT_MM 决定（mm / mV / 原始码）；
   分隔符/行尾由 AD7606_SEND_HEX_DATA 决定：
     ASCII 模式 → 字段间逗号 + "\r\n" 结尾
     HEX 模式   → 可选帧头(AA 55) + 每通道 4 字节 + 每通道 1 字节分隔符(0xFA)
                  + 可选整帧帧尾；均无 \r\n                                   */
static uint16_t ad7606_format(char *buf, const int16_t *raw)
{
  uint16_t n = 0u;
  uint8_t  i;

#if (AD7606_SEND_HEX_DATA)
  #if (AD7606_HEX_HEAD)
  buf[n++] = (char)0xAAu;                      /* 帧头 高字节 */
  buf[n++] = (char)0x55u;                      /* 帧头 低字节 */
  #endif
#endif

#if (AD7606_AIN_CHANNEL == 0)
  for (i = 0u; i < AD7606_CH_NUM; i++)
  {
    n = (uint16_t)(n + ad7606_put_one(&buf[n], raw[i]));
  #if (AD7606_SEND_HEX_DATA)
    #if (AD7606_HEX_SEP)
    buf[n++] = (char)(uint8_t)AD7606_HEX_SEP_BYTE;  /* 每通道数据后面的分隔符 */
    #endif
  #else
    if (i < (uint8_t)(AD7606_CH_NUM - 1u)) { buf[n++] = ','; }
  #endif
  }
#else
  if ((AD7606_AIN_CHANNEL >= 1) && (AD7606_AIN_CHANNEL <= AD7606_CH_NUM))
  {
    i = (uint8_t)(AD7606_AIN_CHANNEL - 1u);      /* 通道号 1~8 → 数组下标 0~7 */
    n = (uint16_t)(n + ad7606_put_one(&buf[n], raw[i]));
  }
  else
  {
    /* 通道号配置越界：按码值 0 输出，避免读 raw[] 越界 */
    n = (uint16_t)(n + ad7606_put_one(&buf[n], 0));
  }
  #if (AD7606_SEND_HEX_DATA)
    #if (AD7606_HEX_SEP)
    buf[n++] = (char)(uint8_t)AD7606_HEX_SEP_BYTE;  /* 单路也跟一个分隔符 */
    #endif
  #endif
#endif

#if (AD7606_SEND_HEX_DATA == 0)
  buf[n++] = '\r';
  buf[n++] = '\n';
#else
  #if (AD7606_HEX_TAIL)
  buf[n++] = (char)(uint8_t)AD7606_HEX_TAIL_BYTE;   /* 帧尾（整帧只发一次） */
  #endif
#endif
  return n;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_USB_PCD_Init();
  /* USER CODE BEGIN 2 */
  /* ---------- AD7606 初始化 ---------- */
  ad7606_reset();            /* 上电必须复位一次，否则内部输出寄存器内容不确定 */
  ad7606_set_os(0);          /* 无过采样；改 1/2/3/4/5/6 对应 ×2…×64 */
  /* RANGE 在 MX_GPIO_Init 里默认拉低 = ±5V；要 ±10V 请拉高 PB15 */

  AD_CS_HIGH();              /* CS 空闲高：AD7606 靠 CS 下降沿框一帧 */
  AD_CONVST_HIGH();          /* CONVST 空闲高 */

#if (AD7606_WAVE_TEST)
  ad7606_wave_test(3000u);   /* 线序自检：3 秒，用万用表量 CA / RD */
#endif

  (void)ad7606_read(adc_spi_data);   /* 丢掉复位后的前两组数据 */
  (void)ad7606_read(adc_spi_data);

#if (AD7606_BOOT_MSG)
  HAL_UART_Transmit(&huart1, (uint8_t *)"AD7606 ready, clk=", 18u, 100u);
  {
    /* 开机自检：把系统时钟打出来（72 = HSE 正常；不是 72 说明晶振/分频有问题）
       这行也是"新固件有没有下载成功"的标志 */
    uint16_t n = ad_u32_to_ascii(tx_line, HAL_RCC_GetSysClockFreq() / 1000000u);
    tx_line[n++] = 'M';
    tx_line[n++] = 'H';
    tx_line[n++] = 'z';
    tx_line[n++] = '\r';
    tx_line[n++] = '\n';
    HAL_UART_Transmit(&huart1, (uint8_t *)tx_line, n, 100u);
  }
#endif  /* AD7606_BOOT_MSG */
  t_next = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
      while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint16_t len;
    uint32_t now;
    int32_t  wait_ms;

    if (ad7606_read(adc_spi_data))
    {
      len = ad7606_format(tx_line, adc_spi_data);
      HAL_UART_Transmit(&huart1, (uint8_t *)tx_line, len, 100u);
    }
    else
    {
      /* 常见原因：BUSY/CONVST 没接、AD7606 没供电、SCLK 没到 */
      HAL_UART_Transmit(&huart1, (uint8_t *)"BUSY timeout\r\n", 14u, 100u);
    }

    /* 固定周期采样：t_next 累加而不是用 HAL_Delay(10)，避免误差累计 */
    t_next += AD7606_PERIOD_MS;
    now = HAL_GetTick();
    wait_ms = (int32_t)(t_next - now);
    if (wait_ms > (int32_t)AD7606_PERIOD_MS)
    {
      /* 超前超过一个周期（单步调试/长时间被挂起会让 t_next 越跑越远），重新对齐 */
      t_next  = now + AD7606_PERIOD_MS;
      wait_ms = (int32_t)AD7606_PERIOD_MS;
    }
    if (wait_ms > 0)
    {
      HAL_Delay((uint32_t)wait_ms);
    }
    else
    {
      t_next = now;            /* 已经落后，重新对齐，不追帧 */
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USB Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_PCD_Init(void)
{

  /* USER CODE BEGIN USB_Init 0 */

  /* USER CODE END USB_Init 0 */

  /* USER CODE BEGIN USB_Init 1 */

  /* USER CODE END USB_Init 1 */
  hpcd_USB_FS.Instance = USB;
  hpcd_USB_FS.Init.dev_endpoints = 8;
  hpcd_USB_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_FS.Init.battery_charging_enable = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_Init 2 */

  /* USER CODE END USB_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(AD_CONVST_GPIO_Port, AD_CONVST_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, AD_OS0_Pin|AD_OS1_Pin|AD_OS2_Pin|AD_RANGE_Pin
                          |AD_RESET_Pin|AD_SCLK_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, AD_CS_Pin|LCD_CS_Pin|LCD_RST_Pin|LCD_RS_Pin
                          |LCD_SCLK_Pin|LCD_SID_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : AD_CONVST_Pin */
  GPIO_InitStruct.Pin = AD_CONVST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(AD_CONVST_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : AD_OS0_Pin AD_OS1_Pin AD_OS2_Pin AD_RANGE_Pin
                           AD_RESET_Pin AD_SCLK_Pin AD_CS_Pin LCD_CS_Pin
                           LCD_RST_Pin LCD_RS_Pin LCD_SCLK_Pin LCD_SID_Pin */
  GPIO_InitStruct.Pin = AD_OS0_Pin|AD_OS1_Pin|AD_OS2_Pin|AD_RANGE_Pin
                          |AD_RESET_Pin|AD_SCLK_Pin|AD_CS_Pin|LCD_CS_Pin
                          |LCD_RST_Pin|LCD_RS_Pin|LCD_SCLK_Pin|LCD_SID_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : AD_MISO_Pin */
  GPIO_InitStruct.Pin = AD_MISO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(AD_MISO_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
