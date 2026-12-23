[English](README.md) | **简体中文**

# firmware/third_party：随项目附带的第三方代码

这里的所有内容都原样复制自 STMicroelectronics 和 Arm 的公开发布版本，因此
固件可以离线构建：不需要下载，不需要 CubeMX，也不需要 Keil RTE 组件。

| 文件夹 | 内容 | 版本 | 许可证 |
|---|---|---|---|
| `cmsis/Core` | Arm CMSIS-Core 头文件（`core_cm3.h`、`core_cm4.h` 等） | CMSIS 5 | Apache-2.0（`cmsis/Core/LICENSE.txt`） |
| `cmsis/Device/ST/STM32F1xx` | ST 器件头文件 `stm32f103xb.h`、`startup_stm32f103xb.s`（Keil）、`system_stm32f1xx.c` | cmsis-device-f1 v4.3.5 | Apache-2.0（该目录下的 `LICENSE.md`） |
| `cmsis/Device/ST/STM32F4xx` | ST 器件头文件 `stm32f429xx.h`、`startup_stm32f429xx.s`（Keil）、`system_stm32f4xx.c` | cmsis-device-f4 v2.6.12 | Apache-2.0（该目录下的 `LICENSE.md`） |
| `stm32f1xx_hal_driver` | STM32F1 的 ST HAL：全部头文件（`Inc/`），`Src/` 中只有固件用到的 15 个模块 | stm32f1xx-hal-driver v1.1.10 | BSD-3-Clause（该目录下的 `LICENSE.md`） |
| `stm32f4xx_hal_driver` | STM32F4 的 ST HAL：全部头文件，`Src/` 中 16 个模块 | stm32f4xx-hal-driver v1.8.6 | BSD-3-Clause（该目录下的 `LICENSE.md`） |

来源是 GitHub 仓库 `STMicroelectronics/cmsis-device-f1`、`cmsis-device-f4`、
`stm32f1xx-hal-driver` 和 `stm32f4xx-hal-driver`，使用上表中的发布标签。项目中
原有的器件头文件已与这些发布版本比较过：除换行符外完全相同。

## 使用的 HAL 模块

| 模块 | F1 | F4 | 用途 |
|---|---|---|---|
| `hal`、`hal_cortex`、`hal_rcc`、`hal_rcc_ex` | 是 | 是 | `HAL_Init`、SysTick 1 ms 节拍、NVIC、时钟（HSI，不用 PLL）、复位标志 |
| `hal_gpio`（F1 另加 `hal_gpio_ex`） | 是 | 是 | 输出、输入、拨码开关、振动开关的 EXTI、关闭 JTAG |
| `hal_adc`、`hal_adc_ex` | 是 | 是 | 六路模拟输入，16 倍过采样；F1 自校准 |
| `hal_uart` | 是 | 是 | 串口控制台（发送；中断方式接收） |
| `hal_i2c` | 是 | 是 | BME280、MPU-6050 |
| `hal_flash`、`hal_flash_ex` | 是 | 是 | 设置和统计数据存储 |
| `hal_iwdg` | 是 | 是 | 看门狗 |
| `hal_pwr`（F4 另加 `hal_pwr_ex`） | 是 | 是 | 休眠直到下一次中断（`hal_idle`） |
| `hal_dma`（F4 另加 `hal_dma_ex`） | 是 | 是 | 不直接使用；UART 驱动引用了它 |

编译哪些模块由 `firmware/port/stm32f1/stm32f1xx_hal_conf.h` 和
`firmware/port/stm32f4/stm32f4xx_hal_conf.h` 决定。两者都由同一发布版本中 ST 的
`*_hal_conf_template.h` 生成，只做了以下修改：
- 只启用上面列出的模块；
- `TICK_INT_PRIORITY` = 1（SysTick 优先级高于 USART1 = 2 和 EXTI = 3）；
- `USE_SPI_CRC` = 0；
- 仅 F4：`HSE_VALUE` = 8 MHz（未使用：时钟来自内部 HSI）。

## 升级到更新的 HAL 版本

1. 下载这四个仓库的新版本（或 STM32CubeF1 / STM32CubeF4 软件包）。
2. 同时替换 `Inc/`、列出的 `Src/` 文件、`system_stm32f*xx.c` 和器件头文件：
   HAL 和器件头文件必须来自相互匹配的发布版本。
3. 将新的 `*_hal_conf_template.h` 与两个 `*_hal_conf.h` 文件进行比较。
4. 运行 `tests\target\build_fw.ps1` 和 `python tools\keil\gen_keil_project.py`。
