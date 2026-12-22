[English](FACTS.md) | **简体中文**

# FACTS.md：从本文件夹 PDF 中读取的数值

如何阅读本文件：

- 下面每个数值都读自 PDF 自身的文本，于 2026-12-22 用 pypdf 提取。没有任何数值来自记忆。当文本中不包含某个数值时，该条目注明 **未找到（not found）**。
- `p.N` 是 PDF 文件中从 1 开始的页面索引（即 PDF 阅读器页码框中显示的数字）。当印刷页码不同时，另注为
  `printed M`。
- 方括号 `[ ]` 中是我自己的注释或计算，不是文档原文的引用。
- pypdf 会丢失部分符号。度数符号有时会变成 `0`
  （`200C` = 20 °C），减号有时会变成短破折号（`–`）。出现这种情况时，给出的是整理后的数值，并注明原始形式。

---

## 1. STM32F103C8_datasheet.pdf (ST DS5319 Rev 20, STM32F103x8/xB)

印刷页码 = PDF 页码。

| 项目 | 数值 | 出处 |
|---|---|---|
| ADC 外部输入阻抗 RAIN | 最大 **50 kΩ**（"See Equation 1 and Table 48"〔见公式 1 和表 48〕） | p.74, Table 47 "ADC characteristics" |
| fADC = 14 MHz 时 RAIN 最大值与采样时间的关系 | Ts 1.5 cyc (0.11 µs): 0.4 kΩ · 7.5 (0.54 µs): 5.9 kΩ · 13.5 (0.96 µs): 11.4 kΩ · 28.5 (2.04 µs): 25.2 kΩ · 41.5 (2.96 µs): 37.2 kΩ · 55.5 (3.96 µs): 50 kΩ · 71.5 (5.11 µs): **NA** · 239.5 (17.1 µs): **NA** | p.75, Table 48 "RAIN max for fADC = 14 MHz"（注："Evaluated by characterization"〔通过特性测试评估〕） |
| RAIN 公式的用途 | 给出误差低于 1/4 LSB（N = 12）时允许的最大信号源阻抗 | p.75, Equation 1 |
| ADC 采样开关 RADC / CADC | RADC 最大 1 kΩ，CADC 8 pF | p.74, Table 47 |
| 环境温度，后缀 6 | **–40 至 85 °C**（最大功耗时）；低功耗时 –40 至 105 °C；TJ –40 至 105 °C | p.38, Table 9 "General operating conditions"；另见 p.104 订货编码 "6 = Industrial temperature range, –40 to 85 °C"〔6 = 工业级温度范围，–40 至 85 °C〕 |
| HSI 精度（ACCHSI） | 用户通过 RCC_CR 微调：1 %［最大］。出厂校准：TA –40 至 105 °C：–2 至 +2.5 %；TA –10 至 85 °C：–1.5 至 +2.2 %；TA 0 至 70 °C：–1.3 至 +2 %；TA 25 °C：–1.1 至 +1.8 % | p.54, Table 24 "HSI oscillator characteristics" |
| LSI 频率 fLSI（为 IWDG 提供时钟） | 最小 **30**，典型 40，最大 **60 kHz**（VDD = 3 V，TA –40 至 105 °C） | p.55, Table 25 "LSI oscillator characteristics" |
| Flash 擦写寿命 NEND | 最小 **10 kcycles**（后缀 6 时 TA –40 至 +85 °C） | p.57, Table 29 "Flash memory endurance and data retention" |
| Flash 数据保持 tRET | 在 TA 85 °C 下经 1 kcycle 后 30 年 · 在 105 °C 下经 1 kcycle 后 10 年 · **在 55 °C 下经 10 kcycles 后 20 年** | p.57, Table 29 |

[注：Table 48 只列到 50 kΩ，最长的两种采样时间为 "NA"。对于任何采样时间，数据手册都没有给出高于 50 kΩ 的 RAIN 数值，因此不加缓冲器或保持电容的 100 kΩ 分压器超出了数据手册的范围。]

## 2. RM0008_STM32F103_reference_manual.pdf (ST RM0008 Rev 21)

印刷页码 = PDF 页码。

| 项目 | 数值 | 出处 |
|---|---|---|
| Flash 页大小，中等容量 | "up to 16 Kb × 64 bits divided into **128 pages of 1 Kbyte** each for medium-density devices"〔中等容量器件最多 16 Kb × 64 位，分为 128 页，每页 1 KB〕；Page 0 位于 0x0800 0000 … Page 127 位于 0x0801 FC00–0x0801 FFFF | p.54, §3.3.3; p.55, Table 5 "Flash module organization (medium-density devices)" |
| FLASH_KEYR 密钥值 | **RM0008 中未找到（not found）**（RM0008 指向编程手册）。它们在 PM0075 中，见 §3 | — |
| IWDG 密钥 | 0x5555 = 解锁 IWDG_PR/IWDG_RLR；0xAAAA = 重载；0xCCCC = 启动 | p.495 §19.3.2; p.496 §19.4.1 IWDG_KR |
| IWDG 预分频 PR[2:0] | 000 /4, 001 /8, 010 /16, 011 /32, 100 /64, 101 /128, 110 /256, 111 /256 | p.497, §19.4.2 IWDG_PR |
| IWDG 重载值 RL[11:0] | 12 位，0x000–0xFFF，复位值 0x0FFF | p.497, §19.4.3 IWDG_RLR |
| 40 kHz LSI 下的 IWDG 超时 | /4: 0.1–409.6 ms · /8: 0.2–819.2 · /16: 0.4–1638.4 · /32: 0.8–3276.8 · /64: 1.6–6553.6 ms。/128 和 /256 两行（续在 p.496）**不在提取出的文本中**［按同一规律应为 3.2–13107.2 和 6.4–26214.4 ms］ | p.495, Table 96 "Min/max IWDG timeout period (in ms) at 40 kHz (LSI)" |
| ADC 采样时间 SMPx[2:0] | 000: 1.5 · 001: 7.5 · 010: 13.5 · 011: 28.5 · 100: 41.5 · 101: 55.5 · 110: 71.5 · 111: 239.5 cycles | p.244, §11.12.4 ADC_SMPR1（SMPR2 使用相同编码） |
| AFIO_MAPR SWJ_CFG[2:0]（位 26:24，只写） | 000: Full SWJ (JTAG-DP + SW-DP)，复位状态 · 001: Full SWJ without NJTRST · **010: JTAG-DP disabled, SW-DP enabled** · 100: JTAG-DP and SW-DP disabled · 其他：无效 | p.184, AFIO_MAPR register description |
| USART 波特率 | USARTDIV = DIV_Mantissa + (DIV_Fraction / 16)；Tx/Rx 波特率 = fCK / (16 × USARTDIV)；USART2/3/4/5 的 fCK = PCLK1，USART1 的 fCK = PCLK2。例：BRR = 0x1BC → USARTDIV 27.75 | p.789 USART block diagram; p.798 "How to derive USARTDIV from USART_BRR register values" |
| I2C CCR，标准模式 | Thigh = CCR × TPCLK1，Tlow = CCR × TPCLK1。例：FREQ = 08（TPCLK1 = 125 ns），100 kHz → CCR = 0x28。CCR 最小为 0x04。只能在 PE = 0 时配置 | p.782, §26.6.8 I2C_CCR |
| I2C TRISE，标准模式 | TRISE = (SCL 最大上升时间 / TPCLK1) + 1；Sm 最大上升时间为 1000 ns，所以 FREQ = 08 → TRISE = 0x09 | p.783, §26.6.9 I2C_TRISE |

## 3. PM0075_STM32F10x_flash_programming.pdf (ST PM0075, Doc ID 17863 Rev 2, August 2012)

印刷页码 = PDF 页码。

- 密钥值（p.12, §2.3.1）：RDPRT key = 0x00A5，**KEY1 = 0x45670123**，
  **KEY2 = 0xCDEF89AB**。解锁即先向 FLASH_KEYR 写 KEY1，再写 KEY2。
  错误的顺序会锁定 FPEC 和 FLASH_CR 直到下一次复位，并引发总线错误（p.13, §2.3.2）。
- 主 Flash 编程（p.13 §2.3.3, p.14 "Standard programming"）。每次写入 16 位；不是半字的写入会产生总线错误。
  步骤：
  1. 检查 FLASH_SR 中的 BSY（没有正在进行的操作）。
  2. 置位 FLASH_CR 中的 PG。
  3. 向目标地址写入半字。
  4. 等待 BSY 被清零。
  5. 读回并校验。

  如果该位置未被擦除，则跳过编程并置位 PGERR。
  唯一的例外是写入 0x0000。写保护的位置会置位 WRPRTERR。EOP 标志操作结束。
- 页擦除（p.14 §2.3.4，图在 p.15）：
  1. 检查没有正在进行的 Flash 操作（BSY）。
  2. 置位 FLASH_CR 中的 PER。
  3. 写 FLASH_AR 以选择页。
  4. 置位 FLASH_CR 中的 STRT。
  5. 等待 BSY 被清零。
  6. 读出已擦除的页并校验。

  [文本瑕疵：页擦除的第一步写的是 "checking the BSY bit in the
  FLASH_CR register"〔检查 FLASH_CR 寄存器中的 BSY 位〕，但 BSY 位于 FLASH_SR。编程步骤和
  Figure 1 使用的是 FLASH_SR。]
- 整片擦除（p.15）：置位 MER，置位 STRT，等待 BSY，校验。

## 4a. STM32F429_datasheet.pdf (ST DS9405 Rev 14, STM32F427/429)

- LSI：fLSI 最小 **17**，典型 32，最大 **47 kHz**（p.123, LSI oscillator
  characteristics 表）。

## 4b. RM0090_STM32F429_reference_manual.pdf (ST RM0090 Rev 23)

印刷页码 = PDF 页码。该文件共 1743 页；印刷页脚写的是 /1741。

| 项目 | 数值 | 出处 |
|---|---|---|
| 2 MB Flash 布局（F42x/43x，双 Bank） | Bank 1：扇区 0–3 = 每个 16 KB（0x0800 0000–0x0800 FFFF），扇区 4 = 64 KB（0x0801 0000），扇区 5–11 = 每个 128 KB（至 0x080F FFFF）。Bank 2：扇区 12–15 = 16 KB（自 0x0810 0000 起），扇区 16 = 64 KB（0x0811 0000），扇区 17–23 = 128 KB（至 0x081F FFFF）。系统存储器 30 KB 位于 0x1FFF 0000；OTP 528 B 位于 0x1FFF 7800；选项字节 Bank 1 位于 0x1FFF C000，Bank 2 位于 0x1FFE C000 | p.77, Table 6 "Flash module - 2 Mbyte dual bank organization" |
| PSIZE[1:0]（FLASH_CR 位 9:8） | 00 x8, 01 x16, 10 x32, 11 x64 | p.104 / p.105 FLASH_CR |
| 并行度与供电电压 | x64 需要外部 VPP（2.7–3.6 V）；**x32 用于 2.7–3.6 V**；x16 用于 2.4–2.7 V；x8 用于 2.1–2.4 V 和 1.8–2.1 V | p.85, Table 13 "Maximum program/erase parallelism" |
| SNB[4:0]（F42x FLASH_CR 位 7:3） | 00000–01011 = 扇区 0–11；01100–01111 不允许；**10000 = 扇区 12** … 11011 = 扇区 23 | p.106 |
| 32 kHz LSI 下的 IWDG | /4 PR=0: 0.125–512 ms · /8: 0.25–1024 · /16: 0.5–2048 · /32: 1–4096 · /64: 2–8192 · /128: 4–16384 · /256: 8–32768 ms | p.705, Table 108 "Min/max IWDG timeout period (in ms) at 32 kHz (LSI)" |
| GPIO MODER | 00 输入（复位值），01 通用输出，10 复用功能，11 模拟 | p.283, §8.4.1 GPIOx_MODER |
| GPIO AFRL/AFRH | 每个引脚 4 位，0000 = AF0 … 1111 = AF15（AFRL：引脚 0–7，AFRH：引脚 8–15） | p.287, GPIOx_AFRL register description |

## 5. BME280_datasheet.pdf (Bosch Sensortec)

封面（p.1）写的是：Document revision **1.24**，发布日期 2024 年 2 月，文档编号 **BST-BME280-DS001-24**。内页页脚写的是
"BST-BME280-DS001-23 Revision_1.23_012022"。[文档编号是 DS001，不是 DS002。] 印刷页码 = PDF 页码。

| 项目 | 数值 | 出处 |
|---|---|---|
| 芯片 ID（寄存器 0xD0 "id"） | BME280 读出 **0x60**。BMP280 读出 0x56/0x57（样品）或 **0x58**（量产） | p.26, Table 17 "Register incompatibilities between BMP280 and BME280"; p.27, Table 18 |
| 校准寄存器 | calib00..calib25 = **0x88…0xA1**；calib26..calib41 = **0xE1…0xF0**（Table 18）。§4.2.2 正文说补偿数据位于 "0x88…0xA1 and 0xE1…0xE7" | p.24 §4.2.2 + Table 16; p.27 Table 18 |
| 微调参数映射 | 0x88/89 dig_T1 (u16), 0x8A/8B dig_T2 (s16), 0x8C/8D dig_T3 (s16), 0x8E/8F dig_P1 (u16), 0x90–0x9F dig_P2..P9 (s16), 0xA1 dig_H1 (u8), 0xE1/E2 dig_H2 (s16), 0xE3 dig_H3 (u8), 0xE4 / 0xE5[3:0] dig_H4 [11:4]/[3:0] (s16), 0xE5[7:4] / 0xE6 dig_H5 [3:0]/[11:4] (s16), 0xE7 dig_H6 (s8) | p.24–25, Table 16 |
| ctrl_hum | **0xF2**。"Changes to this register only become effective after a write operation to ctrl_meas"〔对此寄存器的修改只有在写入 ctrl_meas 之后才生效〕 | p.27 Table 18; p.27 §5.4.3 |
| status / ctrl_meas / config | 0xF3 / **0xF4** / **0xF5** | p.27 Table 18 |
| 数据 | press_msb/lsb/xlsb **0xF7/0xF8/0xF9**，temp 0xFA/0xFB/0xFC，hum_msb/lsb **0xFD/0xFE** | p.27 Table 18 |
| reset | 0xE0（写入 0xB6） | p.27 |
| I2C 地址 | 0x76（SDO 接 GND），0x77（SDO 接 VDDIO） | p.32 |
| 工作范围 | –40…+85 °C，0…100 %RH，300…1100 hPa | p.2 |
| 湿度绝对精度 | **±3 %RH**（20…80 %RH，25 °C，含迟滞）。工作范围仅适用于**无凝露**环境（脚注 1） | p.9, Table 2 "Humidity parameter specification" |
| 供电 | VDD 1.71–3.6 V，VDDIO 1.2–3.6 V | p.2 |

### BME280 补偿代码：逐字摘自 p.25–26，§4.2.3 "Compensation formulas"（代码 rev 1.1）

逐字符复制自提取出的文本，包括 PDF 的换行。**警告：**PDF 在 C 语言需要 ASCII 减号 `-` 的地方使用了短破折号 `–`（U+2013）。编译前必须把每个 `–` 替换为 `-`。折到下一行的注释行（例如 `DegC.`）必须重新接回上一行注释。

```c
// Returns temperature in DegC, resolution is 0.01 DegC. Output value of “5123” equals 51.23
DegC.
// t_fine carries fine temperature as global value
BME280_S32_t t_fine;
BME280_S32_t BME280_compensate_T_int32(BME280_S32_t adc_T)
{
 BME280_S32_t var1, var2, T;
 var1  = ((((adc_T>>3) – ((BME280_S32_t)dig_T1<<1))) * ((BME280_S32_t)dig_T2)) >> 11;
 var2  = (((((adc_T>>4) – ((BME280_S32_t)dig_T1)) * ((adc_T>>4) – ((BME280_S32_t)dig_T1)))
>> 12) *
  ((BME280_S32_t)dig_T3)) >> 14;
 t_fine = var1 + var2;
 T  = (t_fine * 5 + 128) >> 8;
 return T;
}

// Returns pressure in Pa as unsigned 32 bit integer in Q24.8 format (24 integer bits and 8
fractional bits).
// Output value of “24674867” represents 24674867/256 = 96386.2 Pa = 963.862 hPa
BME280_U32_t BME280_compensate_P_int64(BME280_S32_t adc_P)
{
 BME280_S64_t var1, var2, p;
 var1 = ((BME280_S64_t)t_fine) – 128000;
 var2 = var1 * var1 * (BME280_S64_t)dig_P6;
 var2 = var2 + ((var1*(BME280_S64_t)dig_P5)<<17);
 var2 = var2 + (((BME280_S64_t)dig_P4)<<35);
 var1 = ((var1 * var1 * (BME280_S64_t)dig_P3)>>8) + ((var1 * (BME280_S64_t)dig_P2)<<12);
 var1 = (((((BME280_S64_t)1)<<47)+var1))*((BME280_S64_t)dig_P1)>>33;
 if (var1 == 0)
 {
  return 0; // avoid exception caused by division by zero
 }
 p = 1048576-adc_P;
 p = (((p<<31)-var2)*3125)/var1;
 var1 = (((BME280_S64_t)dig_P9) * (p>>13) * (p>>13)) >> 25;
 var2 = (((BME280_S64_t)dig_P8) * p) >> 19;
 p = ((p + var1 + var2) >> 8) + (((BME280_S64_t)dig_P7)<<4);
 return (BME280_U32_t)p;
}

// Returns humidity in %RH as unsigned 32 bit integer in Q22.10 format (22 integer and 10
fractional bits).
// Output value of “47445” represents 47445/1024 = 46.333 %RH
BME280_U32_t bme280_compensate_H_int32(BME280_S32_t adc_H)
{
 BME280_S32_t v_x1_u32r;

 v_x1_u32r = (t_fine – ((BME280_S32_t)76800));
 v_x1_u32r = (((((adc_H << 14) – (((BME280_S32_t)dig_H4) << 20) – (((BME280_S32_t)dig_H5) *
v_x1_u32r)) + ((BME280_S32_t)16384)) >> 15) * (((((((v_x1_u32r *
((BME280_S32_t)dig_H6)) >> 10) * (((v_x1_u32r * ((BME280_S32_t)dig_H3)) >> 11) +
((BME280_S32_t)32768))) >> 10) + ((BME280_S32_t)2097152)) * ((BME280_S32_t)dig_H2) +
8192) >> 14));
 v_x1_u32r = (v_x1_u32r – (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) *
((BME280_S32_t)dig_H1)) >> 4));
 v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
 v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
 return (BME280_U32_t)(v_x1_u32r>>12);
}
```

数据手册还说（p.25）："it is strongly advised to use the API
available from Bosch Sensortec … If this is not wanted, the code below can be
applied at the user's risk."〔强烈建议使用 Bosch Sensortec 提供的 API……如不希望使用，用户可自行承担风险使用下面的代码。〕对于仅支持 32 位的平台，请使用附录 8.2。

## 6. MPU-6050_product_spec.pdf 和 MPU-6050_register_map.pdf (InvenSense)

- 产品规格书：PS-MPU-6000A-00 **Revision 3.1**（10/24/2011）。
- 寄存器表：RM-MPU-6000A-00 **Revision 4.0**（03/09/2012）。
- 这些是较旧的版本；较新的 PS rev 3.4 和 RM rev 4.2 无法下载，见 README。
- 印刷页码 "N of 57/47" = PDF 页码。

| 项目 | 数值 | 出处 |
|---|---|---|
| WHO_AM_I | 寄存器 **0x75**（117），位 6:1；"The default value of the register is **0x68**."〔该寄存器的默认值为 0x68。〕AD0 引脚状态不反映在其中 | RM p.46, §4.34; RM p.8（复位值） |
| PWR_MGMT_1 | 寄存器 **0x6B**（107）：DEVICE_RESET, SLEEP, CYCLE, –, TEMP_DIS, CLKSEL[2:0]。复位值 **0x40**（SLEEP = 1）。CLKSEL 0 = 内部 8 MHz，1 = 以 X 轴陀螺为参考的 PLL | RM p.41 §4.30; RM p.8 "Register 107: 0x40" |
| ACCEL_CONFIG | 寄存器 **0x1C**（28）：XA_ST YA_ST ZA_ST AFS_SEL[1:0] | RM p.6; RM p.15 §4.5 |
| AFS_SEL / 灵敏度 | 0: ±2 g, 16384 LSB/g · 1: ±4 g, 8192 · 2: ±8 g, 4096 · **3: ±16 g, 2048 LSB/g** | RM p.30 §4.18 (Registers 59 to 64); PS p.13 §6.2 "Accelerometer Specifications"（16,384 / 8,192 / 4,096 / 2,048） |
| ACCEL_XOUT_H | **0x3B**（59）；X/Y/Z 的 H/L 一直到 0x40 | RM p.7 |
| I2C 地址 | AD0 = 0：1101000（**0x68**）；AD0 = 1：1101001（**0x69**）；"b110100X" | PS p.15（电气规格）; PS p.36 |
| I2C 速率 | 100 kHz 标准模式，400 kHz 快速模式 | PS p.15 |
| VDD | 2.375 V–3.46 V | PS p.7 |
| 温度 | 规定范围 –40 至 +85 °C（PS p.14）；绝对最大工作温度 –40 至 +105 °C；未通电时可承受 10,000 g、0.2 ms 冲击（PS p.20） | |

## 7. INA180_datasheet.pdf (TI SBOS741H, April 2017, revised July 2022)

印刷页码 = PDF 页码。

- 增益型号（p.1）：**A1 = 20 V/V，A2 = 50 V/V，A3 = 100 V/V，
  A4 = 200 V/V**。
- 共模范围（p.1）：**–0.2 V 至 +26 V**。
- 供电 VS（p.1）：**2.7 V 至 5.5 V**；绝对最大 6 V（p.7）。
- 输出摆幅（p.8, Electrical Characteristics，RL = 10 kΩ，–40…125 °C）：
  - 至 VS：典型 VS – 0.02 V，最大 VS – 0.03 V。
  - 至 GND：典型 GND + 0.5 mV，最大 GND + 5 mV。
- 带宽（p.8）：A1 350 kHz，A2 210 kHz，A3 150 kHz，A4 105 kHz。
- 静态电流（p.1）：最大 260 µA。
- 失调（p.1）：VCM = 0 V 时最大 ±150 µV。
- [注：输出不能低于地，所以一个 INA180 只能测量一个方向的电流。]

## 8. VOM1271_datasheet.pdf (Vishay doc 83469, Rev 1.9, 08-Aug-2023)

| 项目 | 数值 | 出处 |
|---|---|---|
| 开路输出电压 VOC | IF 5 mA：典型 8.1 · **IF 10 mA：最小 7.8，典型 8.4 V** · 20 mA：8.7 · 30 mA：8.9 V | p.2 Electrical characteristics |
| 短路电流 ISC | IF 5 mA：7 µA · **IF 10 mA：最小 6，典型 15 µA** · 20 mA：30 µA · 30 mA：47 µA | p.2 |
| 开通 / 关断 | ton 典型 **53 µs**，toff 典型 **65 µs**（CL = 200 pF，IF = 20 mA，PW 2 ms，50 % 占空比） | p.2 Switching characteristics |
| LED 正向电流 | 绝对最大连续 50 mA；10 mA 时 VF 1.2/1.4/1.6 V。"推荐"工作 IF **未找到（not found）**（只有 5–30 mA 的测试点） | p.2 |
| 隔离 | VISO **3750 VRMS**（UL1577，1 min）；VIOTM 6000 Vpeak；VIORM 707 Vpeak；爬电距离/电气间隙 ≥ 5 mm | p.1, p.3 Safety and insulation ratings |
| 环境工作温度范围 | –40 至 +100 °C | p.2 |

[注：ton/toff 数值是针对 200 pF 负载的。真实的 MOSFET 栅极（例如 IRLZ44N Qg 最大 48 nC）以约 15 µA 充电需要数毫秒，而不是数微秒。这是我自己的计算，不是数据手册数值。]

## 9. IRLZ44N_datasheet.pdf / IRL540N_datasheet.pdf (Infineon, IRLZ44NPbF Rev 2.1 2026-08-12 / IRL540NPbF Rev 2.1 2026-08-18)

| | IRLZ44N | IRL540N | 出处 |
|---|---|---|---|
| V(BR)DSS | 55 V | 100 V | p.1, p.2 |
| RDS(on) 最大 | 22 mΩ @ VGS 10 V, ID 25 A · **25 mΩ @ 5.0 V** · 35 mΩ @ 4.0 V (21 A) | 44 mΩ @ 10 V, 18 A · **53 mΩ @ 5.0 V** · 63 mΩ @ 4.0 V (15 A) | p.2 Electrical characteristics |
| VGS 最大 | ±16 V | ±16 V | p.1 Absolute max |
| ID @ TC 25 °C (VGS 10 V) | 47 A (33 A @ 100 °C) | 36 A (26 A @ 100 °C) | p.1 |
| RθJA | 62 °C/W | 62 °C/W | p.1 Thermal resistance |
| VGS(th) | 1.0–2.0 V | 1.0–2.0 V | p.2 |
| Qg 最大 | 48 nC | 74 nC | p.2 |

## 10. TL431_datasheet.pdf (TI SLVS543S, revised May 2024) 和 LM393_datasheet.pdf (TI SLCS005AH, revised April 2025)

**TL431。**25 °C 时的容差（p.1）：B 级 0.5 %，A 级 1 %，标准级 2 %。VKA = Vref、IKA = 10 mA 时的 Vref：

| 等级 | 最小 | 典型 | 最大 | 出处 |
|---|---|---|---|---|
| 标准级（TL431C） | 2440 mV | 2495 mV | 2550 mV | p.6, §6.5 |
| A 级（TL431AC） | 2470 mV | 2495 mV | 2520 mV | p.9, §6.8 |
| B 级（TL431BC） | 2483 mV | 2495 mV | 2507 mV | p.12, §6.11 |

- Imin（维持稳压所需的最小阴极电流）：典型 **0.4 mA，最大 1 mA**
  （p.6，其他等级的表格中相同）。
- 灌电流范围（p.1）：1–100 mA。
- 输出可在 Vref 至 36 V 之间调节（p.1）。

**LM393。**

- 供电范围，Recommended Operating Conditions（p.4 §5.2）：
  - 非 V 型器件 2–30 V；
  - V 型器件 2–32 V；
  - "B" 型器件 2–36 V。
- 输入电压范围（p.4）：非 B 型 0 至 (V+) – 2.0 V；B 型从 –0.1 V 起。
- 不带 A 后缀的 LM393 的 VICR（p.8, Electrical Characteristics）：25 °C 时 0 至
  VCC – 1.5 V，全温度范围内 0 至 VCC – 2 V。
- 输出：集电极开路（p.17 "The open-collector outputs allow the user to
  level shift…"〔集电极开路输出允许用户进行电平转换……〕）。B 型的文本写的是 "open drain NPN"。

## 11. LM2596_datasheet.pdf (TI SNVS124G, revised March 2023) 和 LM5164_datasheet.pdf (TI SNVSAU4D, revised February 2026)

**LM2596。**

- 绝对最大供电电压（p.5 §7.1）：**45 V**。
- 工作条件（p.5 §7.3）：供电 4.5–40 V，温度 –40 至
  125 °C。
- 输出电流：3 A（p.1）。
- 频率：150 kHz（p.1）。
- RθJA（p.5 §7.4）：提取出的表格文本对哪种封装对应 50 °C/W 含糊不清；请直接从 PDF 中读取。

**LM5164。**

- 输入（p.1）：**6 V 至 100 V**。
- 输出电流（p.1）：**1 A**。
- 供电电流（p.5, Electrical Characteristics，VIN = 24 V）：
  - 关断 典型 3 µA / 最大 15 µA；
  - 休眠 典型 10.5 µA / 最大 25 µA（空载 IQ，p.1 也有）；
  - 工作 600 / 880 µA。
- 基准：1.2 V（p.1）。
- 开关频率：最高 1 MHz（p.1）。
- **5 V 应用示例：未找到（not found）。**唯一的典型应用是
  12 V / 1 A，VIN 15–100 V，300 kHz（p.16 Figure 7-1, p.17 Table 7-1）：
  - CIN 2 × 2.2 µF 100 V X7R；
  - COUT 2 × 22 µF 25 V X7R；
  - LO 68 µH（MSS1246T-683）；
  - CBST 2.2 nF；
  - RRON 100 kΩ；
  - RFB1 453 kΩ，RFB2 49.9 kΩ；
  - RA 453 kΩ，CA 3300 pF，CB 56 pF。
- RRON (kΩ) = VOUT (V) × 2500 / FSW (kHz)（p.17, Eq. 15）。

## 12. NTCLE100E3_datasheet.pdf (Vishay BCcomponents doc 29049, revision 07-May-2025)

- NTCLE100E3103（10 kΩ）这一行（p.2, Electrical data and ordering information）：
  - R25 = 10 000 Ω；
  - **R25 容差 ±2、±3 或 ±5 %**（由 SAP 字母 G/H/J 选择容差）；
  - **B25/85 = 3977 K，±0.75 %**（材料 "Mat A"）。
- 工作范围（p.1）：连续 –40 至 +125 °C；短时 ≤ 150 °C。
- 热时间常数（p.1）：15 s。
- 耗散系数（p.1）：7 mW/K。
- 涂层 "has no specified insulation properties"〔没有规定的绝缘性能〕，且该元件 "Not
  intended for potted applications"〔不适用于灌封应用〕（p.1）。
- **R/T 表：**该表给出的是**以 Ω 为单位的电阻值**，而不是比值。下面的数值针对 NTCLE100E3103（R25 = 10 kΩ），因此 RT/R25 = 数值 / 10 000。
  来源：p.10, "Resistance values at intermediate temperatures with R25 at
  (2.2 … 10) kΩ"。

| T (°C) | RT (Ω) | TCR (%/K) | B 容差引起的 ΔR/R (%) |
|---|---|---|---|
| –40 | 332 094 | –6.62 | 2.79 |
| –20 | 96 358 | –5.78 | 1.78 |
| –10 | 55 046 | –5.42 | 1.33 |
| 0 | 32 554 | –5.09 | 0.92 |
| 10 | 19 872 | –4.79 | 0.53 |
| 25 | 10 000 | –4.38 | 0.00 |
| 40 | 5330 | –4.02 | 0.48 |
| 45 | 4372 | –3.91 | 0.63 |
| 50 | 3605 | –3.80 | 0.77 |
| 60 | 2490 | –3.60 | 1.05 |
| 70 | 1753 | –3.42 | 1.31 |
| 80 | 1256 | –3.25 | 1.56 |

- Mat A、B25/85 3977 K 的 Steinhart-Hart 类常数（p.4）：
  - A = –14.6337，B = 4791.842，C = –115334，D = –3.730535E+06；
  - A1 = 3.354016E-03，B1 = 2.569850E-04，C1 = 2.620131E-06，
    D1 = 6.383091E-08。

## 13. KSD9700 双金属温控开关

**未获得。**没有找到制造商的 PDF；猜测的制造商网站域名无法解析。

## 14. 电芯和电池

### Panasonic_NCR18650B_spec.pdf (Panasonic/SANYO 1-page spec, "VERSION 13.11 R1", ©2012 SANYO Energy (U.S.A.)), p.1

- 充电：CC-CV，标准 1625 mA，**4.20 V**，4.0 h。测试条件写的是
  "CC-CV 0.5C (max) 4.20V, 65 mA cut-off at 25 °C"〔CC-CV 0.5C（最大）4.20V，25 °C 下 65 mA 截止〕。
- 充电温度：**0 至 +45 °C**。脚注："At temperatures below 10 °C,
  charge at a 0.25C rate."〔温度低于 10 °C 时，以 0.25C 倍率充电。〕
- 放电 –20 至 +60 °C；储存 –20 至 +50 °C。
- 测试条件中的放电截止电压：2.50 V。
- 容量：额定最小 3200 mAh（20 °C）；典型 3350 mAh。
- 循环寿命：**文本中未找到（not found）**（只有曲线图）。

### Samsung_INR18650-35E_spec.pdf (Samsung SDI spec Ver. 1.1, 9 July 2015; printed page = PDF page – 1)

- 充电电压 **4.2 V**，CC-CV（p.3，printed 2，§3.2/§3.4）。
- 标准充电 1700 mA（0.5C），0.02C（68 mA）截止；用于循环寿命时为
  1020 mA（§3.5）。
- **最大充电电流 2000 mA** "(not for cycle life)"〔（不用于循环寿命）〕（§3.7）。
- 最大放电：连续 8 A，非连续 13 A（§3.8）。
- **放电截止 2.65 V**（§3.9）。
- 工作温度，电芯表面（§3.12）：**充电 0 至 45 °C**，
  放电 –10 至 60 °C。
- 循环寿命（p.7，printed 6，§7.9）：以 1020 mA 充电、100 mA 截止，以 3400 mA 放电至 2.65 V。**500 次循环后 ≥ 2010 mAh（标准容量的 60 %）。**
- 过充安全测试（p.8 §9.1）：12 V / 3C 持续 7 h；不起火、不爆炸。

### A123_ANR26650M1-B_datasheet.pdf (A123 Systems MD100113-02, ©2012), p.1

- 标称电压 3.3 V；容量 2.5/2.4 Ah。
- **推荐标准充电：2.5 A，CCCV 至 3.6 V，60 min。**
- 快充至 80 % SOC：10 A，CC 至 3.6 V，12 min。
- 最大连续放电 50 A；脉冲 120 A，10 s。
- **循环寿命 > 1,000 次**（20 A 放电，100 % DOD）。
- **工作温度 –30 °C 至 55 °C**；储存 –40 至 60 °C。
- 单独的充电温度范围：**未找到（not found）**。
- 放电截止电压：**文本中未找到（not found）**。p.2 曲线图的坐标轴下限到 2.0 V。

### Yuasa_NP_VRLA_manual.pdf (Yuasa NP series Application Manual, Rev. 5/00; printed page = PDF page – 2)

- 浮充（备用）：**2.25–2.30 V/cell**。循环使用：**2.35–2.47 V/cell**
  （p.20，printed 18）。
- 两段式充电器（p.19，printed 17）：
  - 第 1 段 2.45 V/cell（最大 2.35–2.47）；
  - 第 2 段 2.28 V/cell（2.25–2.30）；
  - 在 0.05CA（0.04–0.08CA）时切换到第 2 段；
  - 初始电流 0.25CA "(to 1.0CA, max.)"〔（最大至 1.0CA）〕。
- 初始充电电流（p.21，printed 19）："recommended that the charging
  current be normally limited to **0.25CA**"〔建议充电电流通常限制在 0.25CA〕。在备用使用中，电池
  "will not accept more than 2CA"〔不会接受超过 2CA 的电流〕。
- 温度补偿（p.23，printed 21）：**–3 mV/°C/cell（备用），
  –4 mV/°C/cell（循环）**，中心点 **20 °C**（PDF 中显示为 "200C"）。
  在室内 5–40 °C 条件下，如果电压按平均温度设定，则不需要补偿。
- 工作温度（p.27，printed 25）：**–15 °C 至 50 °C**；理想 20 °C；
  循环使用推荐 5–35 °C。
- 在 2.25–2.30 V/cell、约 20 °C 下浮充寿命约 5 年（p.26，
  printed 24）。
- 补充充电建议（p.22，printed 20）：0.1CA 充 4–6 h，或
  2.40 V/cell 充 15–20 h，须在出厂后 6 个月内进行。
- 电解液冰点数据：**未找到（not found）**。

### Yuasa_NP_shortform_brochure.pdf (Yuasa NP series shortform brochure)

- 工作温度范围（p.3）：**充电 –15 °C 至 50 °C**，放电
  –20 °C 至 60 °C，储存 –20 °C 至 50 °C。PDF 文本显示为 "Charge – 15C
  to 50C"。
- 浮充：连续 **2.275 V/cell**；最终浮充电流通常为
  0.0005CA–0.004CA（p.4）。
- 寿命：浮充约 5 年；循环使用超过一千次，取决于放电深度（p.3）。

### Yuasa_Powersports_technical_manual_2014.pdf (Yuasa Battery Inc. "Technical Manual – Powersports Batteries"; covers flooded "Conventional" and AGM 12 V batteries, not the NP series)

- 按比重列出的电解液冰点（p.24, "Sulfation and
  Freezing"；°C 为我自己换算）：

  | 比重 | 冰点 | [°C] |
  |---|---|---|
  | 1.265 | –75 °F | [–59 °C] |
  | 1.225 | –35 °F | [–37 °C] |
  | 1.200 | –17 °F | [–27 °C] |
  | 1.150 | +5 °F | [–15 °C] |
  | 1.100 | +18 °F | [–8 °C] |
  | 1.050 | +27 °F | [–3 °C] |

- p.24 原文："a discharged (dead) battery will freeze at only 27 °F"〔放完电（没电）的电池在仅 27 °F 时就会结冰〕。
- p.7 原文：深度放电的电池 "may freeze at temperatures as high
  as 32 °F (0 °C)"〔可能在高达 32 °F（0 °C）时结冰〕。建议工作范围 –10 °C 至 60 °C。
- [两页给出的"放电后"冰点不同：p.24 为 27 °F，p.7 为 32 °F。]
- 车辆充电系统 14.0–14.8 V（p.9）。
- 智能充电器最高充到 14.4 V，然后转为浮充（p.2, p.16）。
- 充满电后的开路电压：12.6 V（带 Sulfate Stop 时为 12.8 V）或更高（p.13）。

### Panasonic_VRLA_handbook.pdf (Panasonic "VRLA Handbook", industrial batteries, English; edition date not printed in the extracted text (a third-party listing calls it the 2013 edition); each PDF page is a 2-page spread)

- 温度范围（p.10，printed 18–19，"Temperature conditions"）：
  **充电 0 °C 至 40 °C**，放电 –15 °C 至 50 °C，储存 –15 °C 至
  40 °C。
- 循环使用（p.10）：20–25 °C 时 2.45 V/cell。CV-CC 充电：限流 0.4 CA，
  2.45 V/cell，6–12 h。
- 充电电压表（p.11，printed 20–21，"Charging Methods and
  Applications"）：
  - 循环使用：每个 6 V 电池 7.25–7.45 V，**每个 12 V
    电池 14.5–14.9 V**，初始电流 ≤ 0.4 CA。
  - 涓流/浮充：每个 6 V 电池 6.8–6.9 V，**每个 12 V 电池 13.6–13.8 V**；涓流初始电流约 0.15 CA。
- 温度表（p.11，"Relation between standard voltage value … and
  temperature"）：

  | 用途 | 0 °C | 20 °C | 40 °C |
  |---|---|---|---|
  | 循环，12 V | 15.4 V | 14.7 V | 14.2 V |
  | 涓流，12 V | 14.1 V | 13.7 V | 13.4 V |

  - 明确的 mV/°C/cell 数值：**未找到（not found）**（只有曲线图）。
  - [由此表推算：循环 (15.4 – 14.2) / 6 / 40 ≈ **–5.0 mV/°C/
    cell**；涓流 (14.1 – 13.4) / 6 / 40 ≈ –2.9 mV/°C/cell。]
- 据称温度补偿（p.11）可在 30 °C 时延长寿命约 5 %，35 °C 时约 10 %，40 °C 时约 15 %。
- 充电温度（p.12，printed 22–23）：
  - 在 0–40 °C 内充电，最佳 5–35 °C；
  - "Charging at 0 °C or below and 40 °C or higher is not recommended"〔不建议在 0 °C 及以下或 40 °C 及以上充电〕；
  - 在循环使用中，不要连续充电 24 h 或更长时间；
  - 使用充电定时器；
  - 不要并联给电池充电。
- 电解液冰点数据：**未找到（not found）**。

### Panasonic_NiMH_handbook.pdf (Panasonic Energy "Ni-MH Technical Handbook – Industrial Batteries for Professionals", printed in Germany 2023; each PDF page is a 2-page spread)

- 充电温度（p.5，printed 8–9）：0–45 °C；最佳效率
  10–30 °C；高于 40 °C 时效率下降。
- 涓流充电（p.5）：
  - "Trickle charging cannot be used with Ni-MH batteries, except specific
    high temperature batteries"〔镍氢电池不能使用涓流充电，特定的高温型电池除外〕；
  - 快速补充充电之后，使用 **0.033 It 至 0.05 It**，并用定时器限制总充电时间。
- 充电方法表（p.11，printed 20–21）：
  - –ΔV 截止和 dT/dt 截止两种方法，均为 0.5–1 It，1–2 h；
  - 充电量约 100–120 %（–ΔV）或约 100–110 %（dT/dt）；
  - 充电后涓流 1/30–1/20 It；
  - 准恒流最大 0.1 It，15 h。
- **–ΔV 的具体数值：**只出现在电芯数据图中："Charge: 650 mA
  **–dV = 10 mV**, 20 °C"（p.13，针对单节电芯的测试）。
- **dT/dt 数值：未找到（not found）**（只给出了方法名称；任何数字都只在图形中）。
- **最高温度截止值：未找到（not found）。**
- **定时器数值：未找到（not found）。**推荐使用定时器（p.5）。
- 示例电芯（p.13）：标准充电 0–45 °C，快速充电 0–40 °C，
  放电 –10 至 65 °C。
- 寿命（p.5）：通常为 2 年或 500 次循环。

### Energizer_NiMH_handbook.pdf (Energizer "Nickel Metal Hydride (NiMH) Handbook and Application Manual", Version NiMH02.01, ©2010)

- 充电 0 °C 至 50 °C；放电 0 °C 至 50 °C（p.2）。
- 定时充电器：0.1 C 充 12–14 h "well suited"〔非常合适〕（p.12）。
- 维护/涓流充电：推荐 **小于 0.025 C（C/40）**（p.12）。

### Energizer_charger_application_manual.pdf (Energizer "NiMH Battery Chargers – Handbook and Application Manual", ©2008)

- Delta V（p.2）："When battery voltage reaches a peak and subsequent decrease
  (e.g. **15 mV**), charge is terminated"〔当电池电压达到峰值并随后下降（例如 15 mV）时，终止充电〕。这通常发生在充满的 85–95 % 时。没有说明是每节电芯还是整个电池组。
- 在 "maximum temperature limit"〔最高温度限值〕处进行温度终止，用作后备保护（p.2）。**具体限值未找到（not found）。**
- 定时器作为后备（p.3）；未给出数值。
- 术语表（p.4）："Typical trickle charges are between 0.03C and 0.05C"〔典型的涓流充电在 0.03C 到 0.05C 之间〕。
- **dT/dt 数值：未找到（not found）。**
