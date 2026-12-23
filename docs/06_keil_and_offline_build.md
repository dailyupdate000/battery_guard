**English** | [简体中文](06_keil_and_offline_build.zh-CN.md)

# 06 — Building, flashing and testing offline

There are three ways to build. All of them work without internet once the
tools are installed.

| Way | Tools | Output |
|---|---|---|
| **Keil µVision 5** (MDK, ARM Compiler 6) | Keil MDK + device packs | `keil\Objects\<target>\BatteryGuardian.axf/.hex/.bin` |
| **zig** (clang + lld, one pip package) | Python 3 + `ziglang` wheel | `build\fw\battery_guardian_f103.elf/.hex/.bin` |
| arm-none-eabi-gcc (if you have it) | GNU Arm toolchain | use the zig command line in `tests\target\build_fw.ps1` as a template |

## 1. Prepare once, while online

```
powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1
```

This downloads:
- the Keil packs (CMSIS 5.9.0, STM32F1xx_DFP 2.4.1, STM32F4xx_DFP 2.17.1);
- the Python wheels (`ziglang`, `pypdf`).

They go into `offline_kit\`. Copy that folder to a USB stick.

Also get these yourself; they need a login or a web form:
- Keil MDK installer;
- STM32CubeProgrammer;
- the ST-Link driver;
- a terminal program (PuTTY or Tera Term).

All datasheets are already in `docs\datasheets\`.

## 2. Keil µVision

1. Install MDK. Then open Pack Installer → *File → Import* and pick the
   three `.pack` files from `offline_kit\packs\`.
2. Open `keil\BatteryGuardian.uvprojx`. Pick the target in the toolbar:
   - **BG_F103**: STM32F103C8 (Blue Pill);
   - **BG_F429**: STM32F429ZI. For another 1 MB / 2 MB F429, change the
     device in *Options → Device*.
3. *Project → Build* (F7).
4. *Flash → Download* (F8) with an ST-Link on the SWD pins: SWDIO, SWCLK,
   GND, 3.3 V.

How the project is set up (`tools\keil\gen_keil_project.py` writes it):
- ARM Compiler 6, MicroLIB, -O2, C11.
- Source groups: core, drivers, app, port (`hal_stm32f1.c`, ST's assembler
  startup file and ST's `system_stm32f1xx.c`) and ST_HAL (the ST HAL modules
  the firmware uses).
- Defines: `STM32F103xB` (or `STM32F429xx`) and `USE_HAL_DRIVER`.
- No RTE components. The CMSIS headers, startup files and the ST HAL come
  from `firmware\third_party`, so nothing depends on the internet. Do not
  add the HAL again through the Keil RTE: the vendored copy would clash.
- The stack size is set in the startup file (`Stack_Size`): 2 KB (F103),
  4 KB (F429).
- The scatter files `keil\BatteryGuardian_F103.sct` / `_F429.sct` keep the
  storage area at the end of flash free.
- After adding or removing a `.c` file, run
  `python tools\keil\gen_keil_project.py`, or add the file in µVision by
  hand.

The device names, flash-algorithm names and SVD paths were checked against
the pack description files (Keil.STM32F1xx_DFP 2.4.1 and
Keil.STM32F4xx_DFP 2.17.1). The project has **not yet been opened in
µVision**; see [07_unconfirmed.md](07_unconfirmed.md).
- If µVision reports a problem with the device or the packs, re-select the
  device in *Options → Device* and the flash algorithm in *Debug →
  Settings → Flash Download*.
- If it complains about the assembler: *Options → Asm → Assembler Option*
  must be "armasm (Arm Syntax)". ST's startup files use Arm syntax.

## 3. zig build (no Keil, also works on Linux)

```
pip install --no-index --find-links offline_kit\python ziglang pypdf
set BG_PYTHON=python                (PowerShell: $env:BG_PYTHON = 'python')
powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1
```

Output on the development PC (2026-12-22):

```
battery_guardian_f103.elf: flash 35544 B of 61440 (58 %), RAM 1364 B of 20480 (7 %) + stack
battery_guardian_f429.elf: flash 34904 B of 786432 (4 %), RAM 1380 B of 196608 (1 %) + stack
```

The vector table was checked in the `.bin`:
- word 0 = 0x20005000 (initial stack pointer at the end of the 20 KB RAM);
- word 1 = Reset_Handler;
- EXTI9_5 (0x9C) and USART1 (0xD4) point to the firmware's handlers, not to
  Default_Handler.

## 4. Flashing without Keil

| Method | How |
|---|---|
| **STM32CubeProgrammer + ST-Link** | Connect → *Erasing & Programming* → pick the `.hex` → *Start Programming* |
| **UART bootloader** (no ST-Link needed, STM32F103) | Set BOOT0 jumper = 1, reset; connect the USB-UART adapter to PA9/PA10; in STM32CubeProgrammer choose "UART", 115200, even parity; program the `.hex`; set BOOT0 = 0 and reset |
| OpenOCD | `openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program build/fw/battery_guardian_f103.elf verify reset exit"` |

**After flashing new firmware the settings are kept**, because the storage
area at the end of flash is not erased. A *full chip erase* deletes them:
commission the device again afterwards.

## 5. PC tests

```
powershell -ExecutionPolicy Bypass -File tests\host\build.ps1
```

Expected result: `472 passed, 0 failed` and `safety rule R1 violations: 0`.
Run the tests after **every** change to `firmware\core` or `firmware\app`.
They take a few seconds and simulate days of charging.

## 6. Debugging on the hardware

- **Console.**
  - `status` shows everything the engine sees.
  - `raw` shows the ADC numbers (a pin reading 0 or 4095 means a wiring
    fault).
  - The reset cause is printed at start-up: 0x1 = watchdog, 0x2 = power-on,
    0x4 = reset pin.
- **µVision debugger.** *Debug → Start* (Ctrl+F5).
  - The *Peripherals* menu shows the registers (the SVD file comes from the
    pack).
  - Watch `g_app.ctx` (state, `active[]`, `latched`) and `g_app.in`.
  - The watchdog keeps running while the CPU is halted and will reset the
    MCU. For long debug sessions, set `DBGMCU->CR |= DBGMCU_CR_DBG_IWDG_STOP`
    in the debugger's initialisation file, or comment out `iwdg_init()`
    temporarily. Never ship it like that.
- **Bench test without a battery.** Two adjustable bench supplies:
  - one acts as the "battery";
  - one acts as the "charger", current-limited.

  Raise the "battery" voltage slowly. The switch must open at the target
  voltage, and the alarm must latch at `v_max × cells`.
