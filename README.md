# DT35_AD7606_C8T6

基于 **STM32F103C8T6 + AD7606** 的红外测距采集节点：8 通道 16bit 同步采样 ADC，通过 **GPIO 位操作 SPI** 读取，标定换算成**距离（mm）**后经 **USART1** 以二进制帧发给主控板，用于机器人避障。

```
┌──────────────┐ 模拟  ┌─────────────┐  SPI(位操作) ┌──────────────┐  UART 115200  ┌──────────┐
│ 红外测距仪   │──────►│  AD7606     │────────────►│ STM32F103C8T6│──────────────►│ 主控板   │
│ (0~0.3 V)    │       │ (KV-AD7606) │              │   本工程     │   二进制帧    │ 达妙板   │
└──────────────┘       └─────────────┘              └──────────────┘               └──────────┘
```

---

## 1. 特性

| 项目 | 说明 |
|---|---|
| ADC | AD7606，8 通道、16bit、**同时采样**、±5 V 量程（内部 2.5 V 基准） |
| 采样率 | 默认 **100 Hz**（`AD7606_PERIOD_MS = 10`，可改到 200~500 Hz） |
| 接口 | GPIO 软件 SPI（模式 2：SCLK 空闲高、下降沿采样），一帧 128 个 SCLK |
| 输出 | USART1 **115200 8N1**，可选 ASCII 文本或二进制帧（带帧头 `AA 55` 与分隔符 `FA`） |
| 数据内容 | 距离 mm / 电压 mV / ADC 原始码，三种可切换 |
| 距离标定 | 二次拟合 `D(mm) = a2·V² + a1·V + a0`（见 §7） |
| 工具链 | STM32CubeMX 6.16.1 + Keil MDK (ARMCC5)，HAL 库 |

---

## 2. 硬件

| 部件 | 型号 / 说明 |
|---|---|
| MCU | STM32F103C8T6 最小系统板（LQFP48，8 MHz HSE → 72 MHz） |
| ADC 模块 | 康威 **KV-AD7606** 采集模块（8 通道，SPI/并口，**默认串行**，板载 3.3 V VDRIVE） |
| 传感器 | SICK 红外测距仪（模拟输出，最大约 0.3 V） |
| 供电 | 24 V 电池 → 分电板 → 可调降压（**必须调成 5.0 V**）→ AD7606 模块；C8T6 由 ST-Link 3.3 V 供电；**两者必须共地** |
| 预留 | LCD（PB5~PB9，已配 GPIO，暂未启用） |

> ⚠️ AD7606 的 AVCC 必须 **4.75~5.25 V**，低于下限时 LED 仍会亮但 ADC 不工作（现象：读数恒为 0）。

### 2.1 接线（MCU ↔ AD7606 模块 P2）

| 信号 | MCU 引脚 | 模块 P2 脚号 | 方向 | 备注 |
|---|---|---|---|---|
| CS | **PB15** | 11（`CS`） | MCU→ADC | 帧选中，下降沿开始一帧 |
| SCLK（RD） | **PB14** | 10（`RD`） | MCU→ADC | 位操作翻转，空闲高 |
| DOUTA（MISO） | **PB12** | 22（`D7`） | ADC→MCU | ⚠️ 只有 `D7` 是数据脚，其他 D 脚模块内接地 |
| CONVST | **PC13** | 7（`CA`） | MCU→ADC | 上升沿启动转换；`CB`(pin8) 若未短接需一并接 |
| RESET | **PB13** | 9（`RST`） | MCU→ADC | 高电平复位，正常保持低 |
| OS0 / OS1 / OS2 | PB0 / PB1 / PB10 | 3 / 4 / 5 | MCU→ADC | 全低 = 不过采样 |
| RANGE | PB11 | 6（`RANGE`） | MCU→ADC | 低 = ±5 V，高 = ±10 V |
| AVCC | — | 1（`5V`） | 电源 | **5.0 V** |
| GND | GND | 2 / 13 | 电源 | 必须与 MCU 共地 |
| BUSY | 未接 | — | — | 本工程用固定延时等转换完成（20 µs） |

> 模块 P2 为 2×15 双排：**右列 = 奇数脚、左列 = 偶数脚，1 脚在右列最下方**。插错一列是最常见的故障（`D7` 与接地的 `D6` 正好同一行）。

---

## 3. 软件结构

```
Core/Src/main.c                流程与算法（采集时序、组帧、发送）
├── USER CODE PD      ← 已清空：全部宏迁到 Core/Inc/ad7606_conf.h
├── USER CODE PV      ← 只留运行期变量（adc_spi_data / tx_line / t_next）
├── ad7606_reset()    ← 上电复位脉冲（RESET 高 ≥50ns 再拉低）
├── ad7606_set_os()   ← 过采样倍率设置（0~6）
├── ad7606_read_word()← 位操作读 16bit（模式 2：低电平期间采样）
├── ad7606_read()     ← CONVST → 延时 → CS 低 → 8×16bit → CS 高
├── ad_u32_to_ascii() ← 无符号整数 → ASCII
├── ad7606_put_one()  ← 单通道值 → 文本 / float32（mm / mV / 原始码）
├── ad7606_format()   ← 组一帧：[帧头3B][通道数1B][N×(数据4B+分隔符1B)][帧尾2B]
└── main()            ← 初始化 + 100 Hz 主循环

Core/Inc/ad7606_conf.h        全部宏 + struct Senser + 参数 extern 声明
Core/Src/ad7606_conf.c        参数实体：sensor1/sensor2/ad_sensor、帧头帧尾分隔符、channels[]
```

**采集时序**：

```
CONVST 脉冲(低≥25ns → 上升沿)   →  固定延时 20µs（等转换完成）
  →  CS 低  →  8 × 16bit（128 个 SCLK）  →  CS 高
```

---

## 4. 可配置参数（已拆到独立模块）

> 所有可调参数都集中在两个文件里，`main.c` 只放流程逻辑：
>
> | 文件 | 内容 |
> |---|---|
> | `Core/Inc/ad7606_conf.h` | **全部宏**（含通道启用表）+ `struct Senser` + 变量 `extern` 声明 |
> | `Core/Src/ad7606_conf.c` | **参数实体**：`senser_1..8` / `ad_senser_ch[]` / `ad_sensor`、帧字节、`channels[]` + **编译期校验** |

### 4.1 宏（`Core/Inc/ad7606_conf.h`）

| 宏 | 当前值 | 作用 |
|---|---|---|
| `AD7606_PERIOD_MS` | 10 | 采样周期（10 → 100 Hz） |
| `AD7606_AIN_CHANNEL` | 1 | 通道选择：`0`=8 路全发；`1~8`=只发该通道 |
| `AD7606_MULTI_CHANNEL` | 0 | `1`=启用多通道（需 `AIN_CHANNEL=1`），按 **`AD7606_CH_EN_n`** 挑通道 |
| `AD7606_CH_EN_1..8` | `1,1,0,0,0,0,0,0` | **通道启用表**：1=读并发该通道，0=跳过（唯一真相源） |
| `AD7606_SEND_HEX_DATA` | 1 | `1`=二进制帧（float32）；`0`=ASCII 文本 |
| `AD7606_HEX_CH_CNT` | 1 | `1`=帧头后加 1 字节"本帧通道数" |
| `AD7606_PRINT_MM` | 1 | `1`=输出距离 mm；`0`=按 `PRINT_RAW` 输出 |
| `AD7606_PRINT_RAW` | 0 | `PRINT_MM=0` 时有效：`1`=原始码，`0`=mV |
| `AD7606_BOOT_MSG` | 1 | 开机是否打印 `AD7606 ready, clk=72MHz` |
| `AD7606_WAVE_TEST` | 0 | 开机 3 秒测试波形（线序自检用） |

### 4.2 通道启用表 + 编译期校验（`Core/Src/ad7606_conf.c`）

`channels[]` 由 `AD7606_CH_EN_n` **生成**，两处不会不同步：

```c
uint8_t channels[8] = { AD7606_CH_EN_1, ..., AD7606_CH_EN_8 };
```

**指定了通道就必须有对应的标定结构体，否则编译直接失败**：

```c
#if (AD7606_MULTI_CHANNEL && (AD7606_AIN_CHANNEL == 1))
  #if (AD7606_CH_EN_3) && !defined(SENSER_3_DEFINED)
    #error "配置错误: AD7606_CH_EN_3 = 1（启用 V3），但 ad7606_conf.c 里没有定义 senser_3"
  #endif
  ... 1~8 各一条 ...
#endif
```

实测报错的样子（Keil 编译输出）：

```
..\Core\Src\ad7606_conf.c(178): error:  #35: #error directive:
  "配置错误: AD7606_CH_EN_3 = 1（启用 V3），但 ad7606_conf.c 里没有定义 senser_3"
```

### 4.3 每通道传感器（`Core/Src/ad7606_conf.c`）

命名统一为 `senser_<通道号>`，通过查表 `ad_senser_ch[]` 与通道绑定：

```c
struct Senser {
  float quadratic_coefficient;   /* a2 */
  float linear_coefficient;      /* a1 */
  float constant_term;           /* a0 */
};

AD_Sensor_t senser_1 = {4.37852495e-5f, 0.956544768f, 62.8477975f};  /* V1 二次 */
AD_Sensor_t senser_2 = {0.0f,           0.99837116f, 50.90022347f}; /* V2 线性 */

AD_Sensor_t *const ad_senser_ch[8] = { &senser_1, &senser_2, NULL, ... };  /* 通道→曲线 */
AD_Sensor_t *ad_sensor = &senser_1;                                        /* 单路/8路模式用 */
```

多通道模式下 `ad7606_put_one(buf, ch, code)` 用 `ad_senser_ch[ch]` 取本通道的系数 —— **V1/V2/V3 可以各用一条标定曲线**。

### 4.4 帧字节变量（`Core/Src/ad7606_conf.c`）

```c
uint8_t hex_frame_head[3] = {0xAA, 0x55, 0xAA};  /* 帧头 3 字节 */
uint8_t hex_frame_tail[2] = {0x0D, 0x0A};        /* 帧尾 2 字节（CRLF） */
uint8_t hex_sep_byte      = 0xFA;                /* 数据块分隔符 1 字节 */
```

### 启用一个新通道（三步）

1. `ad7606_conf.h`：把 `AD7606_CH_EN_n` 置 `1`；
2. `ad7606_conf.c`：把文件里的**模板**取消注释、改名成 `senser_n`、填实测系数（保留 `#define SENSER_n_DEFINED 1`）；
3. `ad7606_conf.c`：`ad_senser_ch[n-1]` 填成 `&senser_n`。

> 只做第 1 步、漏掉第 2 步 → **编译期 `#error` 直接提示少了哪个结构体**。

### 常用配置场景

| 场景 | 配置 |
|---|---|
| **人眼看数据** | `SEND_HEX_DATA=0`、`PRINT_MM=1` → 串口直接显示 `100.0` |
| **发给主控（二进制）** | `SEND_HEX_DATA=1`、`PRINT_MM=1`、`BOOT_MSG=0` |
| **看全部 8 路** | `AIN_CHANNEL=0`（或 `MULTI_CHANNEL=1` + `CH_EN_1..8` 全 1） |
| **只发 1 路**（帧最短） | `MULTI_CHANNEL=1` + 仅 `CH_EN_1=1` → 11 字节/帧 |
| **三路各一条曲线** | `MULTI_CHANNEL=1` + `CH_EN_1/2/3=1` + 定义 `senser_1..3` |
| **看电压/原始码** | `PRINT_MM=0`（`PRINT_RAW=0` mV，`=1` 原始码） |

---

## 5. 串口帧协议

### 5.1 二进制帧结构（`SEND_HEX_DATA = 1`）

**单通道与多通道结构完全一致**：

```
[帧头 3B] [通道数 1B] [数据 4B] [分隔符 1B] [数据 4B] [分隔符 1B] … [帧尾 2B]
 AA 55 AA     03        mm_H mm_L 00 fr     FA      …                       0D 0A
```

**帧长**：`L = 3 + 1 + N × 5 + 2 = 6 + 5N`（N = 本帧通道数）

| 通道数 N | 帧长 | 100 Hz 数据率 | 占 115200 |
|---|---|---|---|
| 1 | **11 B** | 1.1 KB/s | 10% |
| 3（当前） | **21 B** | 2.1 KB/s | 18% |
| 8 | **46 B** | 4.6 KB/s | 40% |

**数据块 4 字节：标准 IEEE-754 float32（距离，单位 mm，小端）**

用 `memcpy` 直接把 `float` 的 4 个字节搬进发送缓冲（`buf` 是 `char` 数组、可能非对齐，不能强转）：

```c
memcpy(&buf[n], &d, sizeof(float));
n += sizeof(float);
```

| 偏移 | 含义 |
|---|---|
| +0 ~ +3 | float32 小端（Cortex-M 原生字节序） |

**示例**（3 路，100.0 / 47.0 / 0.0 mm）：

```
AA 55 AA 03 00 00 C8 42 FA 00 00 3C 42 FA 00 00 00 00 FA 0D 0A
帧头  3路  ← 100.0 →   FA  ← 47.0  →  FA  ←  0.0   →  FA 帧尾
```

常用值的 float32 字节（小端）：

| 值 | 字节 | 值 | 字节 |
|---|---|---|---|
| 0.0 mm | `00 00 00 00` | 100.0 mm | `00 00 C8 42` |
| 62.8 mm | `33 33 7B 42` | 753.1 mm | `66 46 3C 44` |
| 1950.9 mm | `CD DC F3 44` | 5940.2 mm | `9A A1 B9 45` |

**解析**：

```python
import struct
d = struct.unpack('<f', b[0:4])[0]      # 单位 mm，直接就是浮点值
```

> 完整说明（自适应帧长解析、带宽、接收端参考实现、常见坑）见 [**AD7606数据帧使用说明.md**](AD7606数据帧使用说明.md)。

### 5.2 ASCII 模式（`SEND_HEX_DATA = 0`）

| 配置 | 输出 |
|---|---|
| `PRINT_MM=1`、单路 | `100.0\r\n` |
| `PRINT_MM=1`、8 路 | `100.0,47.0,0.0,...\r\n` |
| `PRINT_MM=0`、`PRINT_RAW=0` | `52\r\n`（mV） |
| `PRINT_MM=0`、`PRINT_RAW=1` | `344\r\n`（原始码） |

> 完整说明（帧长组合表、带宽、接收端参考实现、常见坑）见 [**AD7606数据帧使用说明.md**](AD7606数据帧使用说明.md)。

---

## 6. 编译与下载

```powershell
# 需要 STM32CubeMX 6.16.1 + Keil MDK (ARMCC5) + STM32Cube FW_F1 V1.8.7
# 直接打开 Keil 工程编译下载：
MDK-ARM\DT35_AD7606_C8T6.uvprojx
```

命令行编译（可选）：

```powershell
& "D:\Keil_v5\UV4\UV4.exe" -b "MDK-ARM\DT35_AD7606_C8T6.uvprojx" -j0 -o build.log
```

当前构建：**0 Error / 0 Warning**，`Code ≈ 6.3 KB`（C8T6 的 64 KB Flash / 20 KB RAM 余量充足）。

串口助手设置：**115200 / 8N1 / 无流控**；二进制模式下需勾选 **HEX 显示**。

---

## 7. 距离标定

**二次多项式（最小二乘拟合）**，输入 V 单位 mV、输出 D 单位 mm：

```
D = a2·V² + a1·V + a0        a2 = 4.37852495e-5
                            a1 = 0.956544768
                            a0 = 62.8477975

Horner（代码实现）：  D = (a2·V + a1)·V + a0
码值换算：            V(mV) = code × 5000 / 32768      (±5 V 量程)
```

**参考点**：

| V (mV) | −10.4 | 0 | 38.8 | 200 | 400 | 699.2 | 1820 | 5000 |
|---|---|---|---|---|---|---|---|---|
| **D (mm)** | 52.9 | **62.8** | 100.0 | 255.9 | 452.5 | 753.1 | 1950.9 | 5940.2 |

改标定只需改 `Core/Src/ad7606_conf.c` 里的传感器结构体（`sensor1` / `sensor2`），
或改 `ad_sensor` 指针切换当前使用哪一组系数。

**注意事项**

- 拟合区间是 **V = −10.4 ~ 699.2 mV（约 52.9 ~ 753.1 mm）**，区间外属于外推，有风险；
- `V = 0` 对应 **62.8 mm**（二次式含常数项），所以"输入接地"会显示 62.8 mm，**不能用 0 判断无信号**；
- 噪声约 ±3.2 mV，在 200 mm 附近折算约 **±3 mm**；可开过采样 `ad7606_set_os(4)`（×16）或软件滑动平均降噪；
- **±5 V 量程会在 5 V 处饱和**：读数会卡在 **5940.2 mm**。若需覆盖 5 m 以外，应切 **±10 V 量程**并重新标定。

---

## 8. 排障速查

| 现象 | 排查方向 |
|---|---|
| 读数恒为 0 | 模块 AVCC 是否 5.0 V；`D7` 是否接对（别接到接地的 D 脚）；CS 是否真的拉低 |
| 读到 **≈62.8 mm** | 输入 0 mV（无信号 / 传感器未接 / 未共地） |
| 显示 **≈1951 mm** | 该通道**悬空**（输入被偏置到约 1820 mV）→ 短接到 AGND 或从 `channels[]` 关掉 |
| 读数老是 **5940.2 mm** | 输入 ≥5 V，**±5 V 量程饱和** → 切 ±10 V 量程或加分压 |
| 8 路里 7 路数值异常 | 未使用的 AIN 悬空，短接到 AGND 即可 |
| 值抖动大（±3 mm） | 开过采样、加 RC 滤波、共地处理、软件滤波 |
| 串口乱码 | 二进制模式需勾 HEX 显示；波特率是否 115200 |
| 帧错位/找不到帧头 | 确认 `hex_frame_head[3]` 与接收端一致；上电瞬间的残帧靠帧头同步丢弃 |
| 开机没有输出 | `AD7606_BOOT_MSG` 是否为 0；是否卡在 `Error_Handler`（HSE 未起振） |

完整排查过程、示波器波形、引脚电平判据见 [**AD7606调试记录.md**](AD7606调试记录.md)。

---

## 9. 文档

| 文件 | 内容 |
|---|---|
| [AD7606调试记录.md](AD7606调试记录.md) | 硬件拓扑、10 个已修逻辑漏洞、全 0 故障排查全过程、时序与引脚电平判据 |
| [AD7606数据帧使用说明.md](AD7606数据帧使用说明.md) | 帧结构、每个宏对帧的影响、帧长速查、带宽计算、接收端参考实现 |

---

## 10. 已知限制 / TODO

- [ ] BUSY 引脚未接，靠固定延时（20 µs）等转换完成；开大倍率过采样时需相应加长
- [ ] 帧内无**序号 / 校验 / 有效性状态**；避障场景建议加 `SEQ + STATUS + CRC8`（传感器失效时会输出 47 mm 或 1886 mm 这种"看似正常"的值）
- [ ] 8 路采集时需 128 个 SCLK；只用单路时可在 16 个 SCLK 后拉高 CS，采集时间省 8 倍
- [ ] ±5 V 量程在远距离会饱和，需切 ±10 V 量程（见 §7）
- [ ] LCD 接口已预留（PB5~PB9），驱动未实现
- [ ] `Drivers/CMSIS/DSP` 对本项目无用，可移出版本库以精简仓库

---

## 11. 许可证

本项目**自研代码与文档**采用 [**MIT License**](LICENSE) —— 可自由使用、修改、商用、再分发，只需保留版权声明。

```
Core/Src/main.c、Core/Inc/*.h、*.ioc、README.md、调试文档  →  MIT
```

仓库内的第三方组件**各自保留原许可**，不在 MIT 覆盖范围内：

| 目录 | 组件 | 许可 |
|---|---|---|
| `Drivers/STM32F1xx_HAL_Driver/` | ST HAL 驱动 | BSD-3-Clause（或 ST 软件包条款） |
| `Drivers/CMSIS/` | ARM CMSIS | Apache License 2.0 |
| `Core/Src/system_stm32f1xx.c`、启动文件 | ST 模板 | 同 HAL |

详见 [third-party-notices.md](third-party-notices.md)。

本项目**不含**任何芯片厂商（ADI / 康威）的原始驱动或资料；AD7606 时序依据公开数据手册独立实现。
