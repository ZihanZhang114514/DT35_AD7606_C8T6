# 第三方组件声明（Third-Party Notices）

本项目采用 **MIT** 许可（见 [LICENSE](LICENSE)），但仓库中包含的以下第三方组件
**不属于** MIT 许可范围，各自保留原有版权与许可，请遵守其条款。

## MIT 的适用范围

`LICENSE` 中的 MIT 许可适用于本项目中由作者编写的代码与文档，主要包括：

```
Core/Src/main.c            AD7606 驱动、帧组包、标定换算
Core/Src/stm32f1xx_it.c    中断服务（含作者修改）
Core/Src/stm32f1xx_hal_msp.c
Core/Inc/*.h               引脚宏等作者修改部分
DT35_AD7606_C8T6.ioc       CubeMX 配置
README.md
AD7606调试记录.md
AD7606数据帧使用说明.md
```

> `LICENSE` 特意保持为**纯净的 MIT 模板**（不含附加说明），这样 GitHub 才能正确识别为
> `MIT License`。适用范围的说明放在本文件中。

| 目录 / 文件 | 组件 | 版权 | 许可 |
|---|---|---|---|
| `Drivers/STM32F1xx_HAL_Driver/` | STM32F1 HAL 驱动 | © 2016 STMicroelectronics | **BSD-3-Clause**（或 ST 软件包 `Package_license` 中的条款） |
| `Drivers/CMSIS/` | ARM CMSIS（内核、器件头文件） | © ARM Limited | **Apache License 2.0**（全文见 `Drivers/CMSIS/LICENSE.txt`） |
| `MDK-ARM/startup_stm32f103xb.s` | 启动文件 | © STMicroelectronics | 同 HAL 驱动 |
| `Core/Src/system_stm32f1xx.c` | 系统时钟初始化（模板） | © STMicroelectronics | 同 HAL 驱动 |

## 说明

1. **HAL / CMSIS 为宽松许可（BSD-3 / Apache-2.0）**，与 MIT 兼容：
   可以自由使用、修改、再分发（含商业用途），但必须保留原版权声明与许可文本
   （这些文件里的头部注释已保留，请勿删除）。

2. **本项目不包含任何第三方芯片厂商（康威 / ADI）的原始驱动源码或资料**：
   - AD7606 的 SPI 时序与寄存器操作依据 **ADI AD7606 数据手册**（公开资料）独立实现；
   - 模块引脚定义依据模块自带的公开原理图 / 用户手册；
   - 上述 PDF 资料与厂家示例代码**均未提交到本仓库**。

3. 若你打算把厂家示例代码（如 `bsp_spi_ad7606.c`）合并进本项目，
   请先确认其授权条款（厂家示例通常带有"未经许可不得用于其它用途"的限制），
   不要默认以 MIT 分发。

## 相关链接

- BSD-3-Clause: https://opensource.org/licenses/BSD-3-Clause
- Apache License 2.0: https://www.apache.org/licenses/LICENSE-2.0
- MIT: https://opensource.org/licenses/MIT
