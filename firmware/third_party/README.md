**English** | [简体中文](README.zh-CN.md)

# firmware/third_party: vendored code

Everything here is copied, unmodified, from STMicroelectronics' and Arm's
public releases, so the firmware builds offline with no download, no CubeMX
and no Keil RTE components.

| Folder | What | Release | Licence |
|---|---|---|---|
| `cmsis/Core` | Arm CMSIS-Core headers (`core_cm3.h`, `core_cm4.h`, …) | CMSIS 5 | Apache-2.0 (`cmsis/Core/LICENSE.txt`) |
| `cmsis/Device/ST/STM32F1xx` | ST device header `stm32f103xb.h`, `startup_stm32f103xb.s` (Keil), `system_stm32f1xx.c` | cmsis-device-f1 v4.3.5 | Apache-2.0 (`LICENSE.md` there) |
| `cmsis/Device/ST/STM32F4xx` | ST device header `stm32f429xx.h`, `startup_stm32f429xx.s` (Keil), `system_stm32f4xx.c` | cmsis-device-f4 v2.6.12 | Apache-2.0 (`LICENSE.md` there) |
| `stm32f1xx_hal_driver` | ST HAL for STM32F1: all headers (`Inc/`), and in `Src/` only the 15 modules the firmware uses | stm32f1xx-hal-driver v1.1.10 | BSD-3-Clause (`LICENSE.md` there) |
| `stm32f4xx_hal_driver` | ST HAL for STM32F4: all headers, 16 modules in `Src/` | stm32f4xx-hal-driver v1.8.6 | BSD-3-Clause (`LICENSE.md` there) |

The sources are the GitHub repositories `STMicroelectronics/cmsis-device-f1`,
`cmsis-device-f4`, `stm32f1xx-hal-driver` and `stm32f4xx-hal-driver`, at the
release tags above. The device headers already in the project were compared
with those releases: they are identical apart from line endings.

## HAL modules used

| Module | F1 | F4 | Used for |
|---|---|---|---|
| `hal`, `hal_cortex`, `hal_rcc`, `hal_rcc_ex` | yes | yes | `HAL_Init`, SysTick 1 ms tick, NVIC, clock (HSI, no PLL), reset flags |
| `hal_gpio` (+ `hal_gpio_ex` on F1) | yes | yes | outputs, inputs, DIP switch, EXTI for the vibration switch, JTAG off |
| `hal_adc`, `hal_adc_ex` | yes | yes | the six analog inputs, 16× oversampling; F1 self-calibration |
| `hal_uart` | yes | yes | serial console (transmit, receive by interrupt) |
| `hal_i2c` | yes | yes | BME280, MPU-6050 |
| `hal_flash`, `hal_flash_ex` | yes | yes | settings and statistics store |
| `hal_iwdg` | yes | yes | watchdog |
| `hal_pwr` (+ `hal_pwr_ex` on F4) | yes | yes | sleep until the next interrupt (`hal_idle`) |
| `hal_dma` (+ `hal_dma_ex` on F4) | yes | yes | not used directly; the UART driver refers to it |

Which modules are compiled in is set by `firmware/port/stm32f1/stm32f1xx_hal_conf.h`
and `firmware/port/stm32f4/stm32f4xx_hal_conf.h`. Both were made from ST's
`*_hal_conf_template.h` of the same release, with only these changes:
- only the modules above are enabled;
- `TICK_INT_PRIORITY` = 1 (SysTick priority above USART1 = 2 and EXTI = 3);
- `USE_SPI_CRC` = 0;
- F4 only: `HSE_VALUE` = 8 MHz (not used: the clock is the internal HSI).

## Updating to a newer HAL release

1. Download the newer release of the four repositories (or the STM32CubeF1 /
   STM32CubeF4 package).
2. Replace `Inc/` and the listed `Src/` files, `system_stm32f*xx.c` and the
   device headers together: the HAL and the device headers must come from
   matching releases.
3. Compare the new `*_hal_conf_template.h` with the two `*_hal_conf.h` files.
4. Run `tests\target\build_fw.ps1` and `python tools\keil\gen_keil_project.py`.
