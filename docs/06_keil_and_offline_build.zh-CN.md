[English](06_keil_and_offline_build.md) | **简体中文**

# 06 — 离线构建、烧录与测试

共有三种构建方式。工具安装好之后，它们都不需要
互联网。

| 方式 | 工具 | 输出 |
|---|---|---|
| **Keil µVision 5**（MDK，ARM Compiler 6） | Keil MDK + 器件 pack | `keil\Objects\<target>\BatteryGuardian.axf/.hex/.bin` |
| **zig**（clang + lld，一个 pip 包） | Python 3 + `ziglang` wheel | `build\fw\battery_guardian_f103.elf/.hex/.bin` |
| arm-none-eabi-gcc（如果你已有） | GNU Arm 工具链 | 以 `tests\target\build_fw.ps1` 中的 zig 命令行为模板 |

## 1. 联网时一次性准备

```
powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1
```

它会下载：
- Keil packs（CMSIS 5.9.0、STM32F1xx_DFP 2.4.1、STM32F4xx_DFP 2.17.1）；
- Python wheels（`ziglang`、`pypdf`）。

它们会放到 `offline_kit\` 中。把该文件夹复制到 U 盘。

以下内容也需要自行获取，因为它们需要登录或填写网页表单：
- Keil MDK 安装程序；
- STM32CubeProgrammer；
- ST-Link 驱动；
- 一个终端程序（PuTTY 或 Tera Term）。

所有数据手册已经放在 `docs\datasheets\` 中。

## 2. Keil µVision

1. 安装 MDK。然后打开 Pack Installer → *File → Import*，选择
   `offline_kit\packs\` 中的三个 `.pack` 文件。
2. 打开 `keil\BatteryGuardian.uvprojx`。在工具栏中选择目标：
   - **BG_F103**：STM32F103C8（Blue Pill）；
   - **BG_F429**：STM32F429ZI。如果使用其他 1 MB / 2 MB 的 F429，请在
     *Options → Device* 中更改器件。
3. *Project → Build*（F7）。
4. *Flash → Download*（F8），将 ST-Link 接到 SWD 引脚：SWDIO、SWCLK、
   GND、3.3 V。

工程的设置方式（由 `tools\keil\gen_keil_project.py` 生成）：
- ARM Compiler 6、MicroLIB、-O2、C11。
- 源文件组：core、drivers、app、port（`hal_stm32f1.c`、ST 的汇编启动文件
  和 ST 的 `system_stm32f1xx.c`）以及 ST_HAL（固件用到的 ST HAL 模块）。
- 宏定义：`STM32F103xB`（或 `STM32F429xx`）和 `USE_HAL_DRIVER`。
- 不使用 RTE 组件。CMSIS 头文件、启动文件和 ST HAL 都来自
  `firmware\third_party`，因此不依赖互联网。不要再通过 Keil RTE 添加 HAL：
  会与随项目附带的副本冲突。
- 栈大小在启动文件中设置（`Stack_Size`）：2 KB（F103）、
  4 KB（F429）。
- scatter 文件 `keil\BatteryGuardian_F103.sct` / `_F429.sct` 保留
  flash 末尾的存储区不被占用。
- 添加或删除 `.c` 文件后，运行
  `python tools\keil\gen_keil_project.py`，或在 µVision 中手动
  添加该文件。

器件名称、flash 算法名称和 SVD 路径已对照
pack 描述文件（Keil.STM32F1xx_DFP 2.4.1 和
Keil.STM32F4xx_DFP 2.17.1）检查过。该工程**尚未在
µVision 中打开**；见 [07_unconfirmed.zh-CN.md](07_unconfirmed.zh-CN.md)。
- 如果 µVision 报告器件或 pack 有问题，请在 *Options → Device* 中重新选择
  器件，并在 *Debug →
  Settings → Flash Download* 中重新选择 flash 算法。
- 如果它报汇编器错误：*Options → Asm → Assembler Option*
  必须为 "armasm (Arm Syntax)"。ST 的启动文件使用 Arm 语法。

## 3. zig 构建（无需 Keil，也可在 Linux 上使用）

```
pip install --no-index --find-links offline_kit\python ziglang pypdf
set BG_PYTHON=python                (PowerShell: $env:BG_PYTHON = 'python')
powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1
```

开发 PC 上的输出（2026-12-22）：

```
battery_guardian_f103.elf: flash 35544 B of 61440 (58 %), RAM 1364 B of 20480 (7 %) + stack
battery_guardian_f429.elf: flash 34904 B of 786432 (4 %), RAM 1380 B of 196608 (1 %) + stack
```

已在 `.bin` 中检查了向量表：
- 字 0 = 0x20005000（初始栈指针，位于 20 KB RAM 的末尾）；
- 字 1 = Reset_Handler；
- EXTI9_5（0x9C）和 USART1（0xD4）指向固件自己的处理函数，而不是
  Default_Handler。

## 4. 不用 Keil 烧录

| 方法 | 操作 |
|---|---|
| **STM32CubeProgrammer + ST-Link** | Connect → *Erasing & Programming* → 选择 `.hex` → *Start Programming* |
| **UART bootloader**（无需 ST-Link，STM32F103） | 将 BOOT0 跳线设为 1，复位；把 USB-UART 转接器接到 PA9/PA10；在 STM32CubeProgrammer 中选择 "UART"、115200、偶校验；烧录 `.hex`；将 BOOT0 设回 0 并复位 |
| OpenOCD | `openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program build/fw/battery_guardian_f103.elf verify reset exit"` |

**烧录新固件后设置会被保留**，因为 flash 末尾的存储区
不会被擦除。*full chip erase*（整片擦除）会删除这些设置：
之后必须重新对设备进行调试投运。

## 5. PC 测试

```
powershell -ExecutionPolicy Bypass -File tests\host\build.ps1
```

预期结果：`472 passed, 0 failed` 和 `safety rule R1 violations: 0`。
每次修改 `firmware\core` 或 `firmware\app` 后**都**要运行测试。
测试只需几秒钟，却能模拟数天的充电过程。

## 6. 在硬件上调试

- **控制台。**
  - `status` 显示引擎看到的一切。
  - `raw` 显示 ADC 原始数值（某个引脚读数为 0 或 4095 表示接线
    故障）。
  - 启动时会打印复位原因：0x1 = 看门狗，0x2 = 上电，
    0x4 = 复位引脚。
- **µVision 调试器。** *Debug → Start*（Ctrl+F5）。
  - *Peripherals* 菜单显示寄存器（SVD 文件来自
    pack）。
  - 观察 `g_app.ctx`（状态、`active[]`、`latched`）和 `g_app.in`。
  - CPU 暂停时看门狗仍在运行，会使 MCU 复位。
    长时间调试时，在调试器的初始化文件中设置 `DBGMCU->CR |= DBGMCU_CR_DBG_IWDG_STOP`，
    或临时注释掉 `iwdg_init()`。绝不能以这种状态发布固件。
- **不接电池的台架测试。** 使用两台可调实验室电源：
  - 一台充当“电池”；
  - 一台充当“充电器”，并设置限流。

  缓慢升高“电池”电压。开关必须在目标
  电压处断开，并且报警必须在 `v_max × cells` 处锁存。
