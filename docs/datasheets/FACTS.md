**English** | [简体中文](FACTS.zh-CN.md)

# FACTS.md: values read from the PDFs in this folder

How to read this file:

- Every value below was read from the PDF's own text, extracted with pypdf
  on 2026-12-22. Nothing comes from memory. When the text did not contain a
  value, the entry says **not found**.
- `p.N` is the 1-based page index in the PDF file (what a PDF viewer's page
  box shows). When the printed page number differs, it is given as
  `printed M`.
- Square brackets `[ ]` hold my own notes or arithmetic. They are not quotes
  from the document.
- pypdf drops some symbols. The degree sign sometimes comes out as `0`
  (`200C` = 20 °C) and minus signs sometimes come out as en dashes (`–`).
  Where this happens, the value is given in clean form and the raw form is
  noted.

---

## 1. STM32F103C8_datasheet.pdf (ST DS5319 Rev 20, STM32F103x8/xB)

Printed page = PDF page.

| Item | Value | Where |
|---|---|---|
| ADC external input impedance RAIN | max **50 kΩ** ("See Equation 1 and Table 48") | p.74, Table 47 "ADC characteristics" |
| RAIN max vs sampling time, fADC = 14 MHz | Ts 1.5 cyc (0.11 µs): 0.4 kΩ · 7.5 (0.54 µs): 5.9 kΩ · 13.5 (0.96 µs): 11.4 kΩ · 28.5 (2.04 µs): 25.2 kΩ · 41.5 (2.96 µs): 37.2 kΩ · 55.5 (3.96 µs): 50 kΩ · 71.5 (5.11 µs): **NA** · 239.5 (17.1 µs): **NA** | p.75, Table 48 "RAIN max for fADC = 14 MHz" (note: "Evaluated by characterization") |
| RAIN formula purpose | gives the maximum source impedance for an error below 1/4 LSB, N = 12 | p.75, Equation 1 |
| ADC sampling switch RADC / CADC | RADC max 1 kΩ, CADC 8 pF | p.74, Table 47 |
| Ambient temperature, suffix 6 | **–40 to 85 °C** (at maximum power dissipation); –40 to 105 °C in low-power dissipation; TJ –40 to 105 °C | p.38, Table 9 "General operating conditions"; also p.104 ordering scheme "6 = Industrial temperature range, –40 to 85 °C" |
| HSI accuracy (ACCHSI) | user-trimmed with RCC_CR: 1 % [max]. Factory-calibrated: TA –40 to 105 °C: –2 to +2.5 %; TA –10 to 85 °C: –1.5 to +2.2 %; TA 0 to 70 °C: –1.3 to +2 %; TA 25 °C: –1.1 to +1.8 % | p.54, Table 24 "HSI oscillator characteristics" |
| LSI frequency fLSI (feeds the IWDG) | min **30**, typ 40, max **60 kHz** (VDD = 3 V, TA –40 to 105 °C) | p.55, Table 25 "LSI oscillator characteristics" |
| Flash endurance NEND | min **10 kcycles** (TA –40 to +85 °C for suffix 6) | p.57, Table 29 "Flash memory endurance and data retention" |
| Flash data retention tRET | 30 years after 1 kcycle at TA 85 °C · 10 years after 1 kcycle at 105 °C · **20 years after 10 kcycles at 55 °C** | p.57, Table 29 |

[Note: Table 48 lists only up to 50 kΩ, and the two longest sampling times are
"NA". The datasheet gives no RAIN figure above 50 kΩ for any sampling time, so
a 100 kΩ divider with no buffer or hold capacitor is outside the datasheet.]

## 2. RM0008_STM32F103_reference_manual.pdf (ST RM0008 Rev 21)

Printed page = PDF page.

| Item | Value | Where |
|---|---|---|
| Flash page size, medium-density | "up to 16 Kb × 64 bits divided into **128 pages of 1 Kbyte** each for medium-density devices"; Page 0 at 0x0800 0000 … Page 127 at 0x0801 FC00–0x0801 FFFF | p.54, §3.3.3; p.55, Table 5 "Flash module organization (medium-density devices)" |
| FLASH_KEYR key values | **not found in RM0008** (RM0008 points to the programming manual). They are in PM0075, see §3 | — |
| IWDG keys | 0x5555 = unlock IWDG_PR/IWDG_RLR; 0xAAAA = reload; 0xCCCC = start | p.495 §19.3.2; p.496 §19.4.1 IWDG_KR |
| IWDG prescaler PR[2:0] | 000 /4, 001 /8, 010 /16, 011 /32, 100 /64, 101 /128, 110 /256, 111 /256 | p.497, §19.4.2 IWDG_PR |
| IWDG reload RL[11:0] | 12 bits, 0x000–0xFFF, reset value 0x0FFF | p.497, §19.4.3 IWDG_RLR |
| IWDG timeouts at 40 kHz LSI | /4: 0.1–409.6 ms · /8: 0.2–819.2 · /16: 0.4–1638.4 · /32: 0.8–3276.8 · /64: 1.6–6553.6 ms. The /128 and /256 rows (continued on p.496) are **not in the extracted text** [by the same rule they would be 3.2–13107.2 and 6.4–26214.4 ms] | p.495, Table 96 "Min/max IWDG timeout period (in ms) at 40 kHz (LSI)" |
| ADC sample time SMPx[2:0] | 000: 1.5 · 001: 7.5 · 010: 13.5 · 011: 28.5 · 100: 41.5 · 101: 55.5 · 110: 71.5 · 111: 239.5 cycles | p.244, §11.12.4 ADC_SMPR1 (SMPR2 uses the same codes) |
| AFIO_MAPR SWJ_CFG[2:0] (bits 26:24, write-only) | 000: Full SWJ (JTAG-DP + SW-DP), reset state · 001: Full SWJ without NJTRST · **010: JTAG-DP disabled, SW-DP enabled** · 100: JTAG-DP and SW-DP disabled · other: no effect | p.184, AFIO_MAPR register description |
| USART baud rate | USARTDIV = DIV_Mantissa + (DIV_Fraction / 16); Tx/Rx baud = fCK / (16 × USARTDIV); fCK = PCLK1 for USART2/3/4/5, PCLK2 for USART1. Example: BRR = 0x1BC → USARTDIV 27.75 | p.789 USART block diagram; p.798 "How to derive USARTDIV from USART_BRR register values" |
| I2C CCR, standard mode | Thigh = CCR × TPCLK1, Tlow = CCR × TPCLK1. Example: FREQ = 08 (TPCLK1 = 125 ns), 100 kHz → CCR = 0x28. Minimum CCR 0x04. Configure only with PE = 0 | p.782, §26.6.8 I2C_CCR |
| I2C TRISE, standard mode | TRISE = (max SCL rise time / TPCLK1) + 1; Sm max rise time 1000 ns, so FREQ = 08 → TRISE = 0x09 | p.783, §26.6.9 I2C_TRISE |

## 3. PM0075_STM32F10x_flash_programming.pdf (ST PM0075, Doc ID 17863 Rev 2, August 2012)

Printed page = PDF page.

- Key values (p.12, §2.3.1): RDPRT key = 0x00A5, **KEY1 = 0x45670123**,
  **KEY2 = 0xCDEF89AB**. Unlocking means writing KEY1 then KEY2 to FLASH_KEYR.
  A wrong sequence locks FPEC and FLASH_CR until the next reset and causes a
  bus error (p.13, §2.3.2).
- Main flash programming (p.13 §2.3.3, p.14 "Standard programming"). Writes
  are 16 bits at a time; a write that is not a half-word gives a bus error.
  The sequence:
  1. Check BSY in FLASH_SR (no operation ongoing).
  2. Set PG in FLASH_CR.
  3. Write the half-word to the target address.
  4. Wait until BSY is reset.
  5. Read back and verify.

  If the location is not erased, programming is skipped and PGERR is set.
  The only exception is writing 0x0000. A write-protected location sets
  WRPRTERR. EOP marks the end of the operation.
- Page erase (p.14 §2.3.4, figure on p.15):
  1. Check that no flash operation is ongoing (BSY).
  2. Set PER in FLASH_CR.
  3. Write FLASH_AR to select the page.
  4. Set STRT in FLASH_CR.
  5. Wait until BSY is reset.
  6. Read the erased page and verify.

  [Text quirk: the first page-erase step says "checking the BSY bit in the
  FLASH_CR register", but BSY is in FLASH_SR. The programming steps and
  Figure 1 use FLASH_SR.]
- Mass erase (p.15): set MER, set STRT, wait BSY, verify.

## 4a. STM32F429_datasheet.pdf (ST DS9405 Rev 14, STM32F427/429)

- LSI: fLSI min **17**, typ 32, max **47 kHz** (p.123, LSI oscillator
  characteristics table).

## 4b. RM0090_STM32F429_reference_manual.pdf (ST RM0090 Rev 23)

Printed page = PDF page. The file has 1743 pages; the printed footer says /1741.

| Item | Value | Where |
|---|---|---|
| 2 MB flash layout (F42x/43x, dual bank) | Bank 1: sectors 0–3 = 16 KB each (0x0800 0000–0x0800 FFFF), sector 4 = 64 KB (0x0801 0000), sectors 5–11 = 128 KB each (up to 0x080F FFFF). Bank 2: sectors 12–15 = 16 KB (from 0x0810 0000), sector 16 = 64 KB (0x0811 0000), sectors 17–23 = 128 KB (up to 0x081F FFFF). System memory 30 KB at 0x1FFF 0000; OTP 528 B at 0x1FFF 7800; option bytes bank 1 at 0x1FFF C000, bank 2 at 0x1FFE C000 | p.77, Table 6 "Flash module - 2 Mbyte dual bank organization" |
| PSIZE[1:0] (FLASH_CR bits 9:8) | 00 x8, 01 x16, 10 x32, 11 x64 | p.104 / p.105 FLASH_CR |
| Parallelism vs supply | x64 needs external VPP (2.7–3.6 V); **x32 at 2.7–3.6 V**; x16 at 2.4–2.7 V; x8 at 2.1–2.4 V and 1.8–2.1 V | p.85, Table 13 "Maximum program/erase parallelism" |
| SNB[4:0] (F42x FLASH_CR bits 7:3) | 00000–01011 = sectors 0–11; 01100–01111 not allowed; **10000 = sector 12** … 11011 = sector 23 | p.106 |
| IWDG at 32 kHz LSI | /4 PR=0: 0.125–512 ms · /8: 0.25–1024 · /16: 0.5–2048 · /32: 1–4096 · /64: 2–8192 · /128: 4–16384 · /256: 8–32768 ms | p.705, Table 108 "Min/max IWDG timeout period (in ms) at 32 kHz (LSI)" |
| GPIO MODER | 00 input (reset), 01 general-purpose output, 10 alternate function, 11 analog | p.283, §8.4.1 GPIOx_MODER |
| GPIO AFRL/AFRH | 4 bits per pin, 0000 = AF0 … 1111 = AF15 (AFRL: pins 0–7, AFRH: pins 8–15) | p.287, GPIOx_AFRL register description |

## 5. BME280_datasheet.pdf (Bosch Sensortec)

The cover (p.1) reads: Document revision **1.24**, release date February
2024, document number **BST-BME280-DS001-24**. The inner page footers read
"BST-BME280-DS001-23 Revision_1.23_012022". [The document number is DS001,
not DS002.] Printed page = PDF page.

| Item | Value | Where |
|---|---|---|
| Chip ID (reg 0xD0 "id") | BME280 reads **0x60**. BMP280 reads 0x56/0x57 (samples) or **0x58** (mass production) | p.26, Table 17 "Register incompatibilities between BMP280 and BME280"; p.27, Table 18 |
| Calibration registers | calib00..calib25 = **0x88…0xA1**; calib26..calib41 = **0xE1…0xF0** (Table 18). The text in §4.2.2 says compensation data is at "0x88…0xA1 and 0xE1…0xE7" | p.24 §4.2.2 + Table 16; p.27 Table 18 |
| Trimming map | 0x88/89 dig_T1 (u16), 0x8A/8B dig_T2 (s16), 0x8C/8D dig_T3 (s16), 0x8E/8F dig_P1 (u16), 0x90–0x9F dig_P2..P9 (s16), 0xA1 dig_H1 (u8), 0xE1/E2 dig_H2 (s16), 0xE3 dig_H3 (u8), 0xE4 / 0xE5[3:0] dig_H4 [11:4]/[3:0] (s16), 0xE5[7:4] / 0xE6 dig_H5 [3:0]/[11:4] (s16), 0xE7 dig_H6 (s8) | p.24–25, Table 16 |
| ctrl_hum | **0xF2**. "Changes to this register only become effective after a write operation to ctrl_meas" | p.27 Table 18; p.27 §5.4.3 |
| status / ctrl_meas / config | 0xF3 / **0xF4** / **0xF5** | p.27 Table 18 |
| Data | press_msb/lsb/xlsb **0xF7/0xF8/0xF9**, temp 0xFA/0xFB/0xFC, hum_msb/lsb **0xFD/0xFE** | p.27 Table 18 |
| reset | 0xE0 (write 0xB6) | p.27 |
| I2C address | 0x76 (SDO to GND), 0x77 (SDO to VDDIO) | p.32 |
| Operating range | –40…+85 °C, 0…100 %RH, 300…1100 hPa | p.2 |
| Humidity absolute accuracy | **±3 %RH** (20…80 %RH, 25 °C, including hysteresis). Operating range applies only to a **non-condensing** environment (footnote 1) | p.9, Table 2 "Humidity parameter specification" |
| Supply | VDD 1.71–3.6 V, VDDIO 1.2–3.6 V | p.2 |

### BME280 compensation code: verbatim from p.25–26, §4.2.3 "Compensation formulas" (code rev 1.1)

Copied character for character from the extracted text, including the PDF's
line breaks. **Warning:** the PDF uses the en dash `–` (U+2013) where C needs
the ASCII minus `-`. Replace every `–` with `-` before compiling. Comment
lines that wrap onto a new line (for example `DegC.`) must be joined back
onto the comment line above.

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

The datasheet also says (p.25): "it is strongly advised to use the API
available from Bosch Sensortec … If this is not wanted, the code below can be
applied at the user's risk." For 32-bit-only platforms, use appendix 8.2.

## 6. MPU-6050_product_spec.pdf and MPU-6050_register_map.pdf (InvenSense)

- Product specification: PS-MPU-6000A-00 **Revision 3.1** (10/24/2011).
- Register map: RM-MPU-6000A-00 **Revision 4.0** (03/09/2012).
- These are older revisions; the newer PS rev 3.4 and RM rev 4.2 could not
  be downloaded, see README.
- Printed page "N of 57/47" = PDF page.

| Item | Value | Where |
|---|---|---|
| WHO_AM_I | register **0x75** (117), bits 6:1; "The default value of the register is **0x68**." The AD0 pin is not reflected | RM p.46, §4.34; RM p.8 (reset values) |
| PWR_MGMT_1 | register **0x6B** (107): DEVICE_RESET, SLEEP, CYCLE, –, TEMP_DIS, CLKSEL[2:0]. Reset value **0x40** (SLEEP = 1). CLKSEL 0 = internal 8 MHz, 1 = PLL with X gyro | RM p.41 §4.30; RM p.8 "Register 107: 0x40" |
| ACCEL_CONFIG | register **0x1C** (28): XA_ST YA_ST ZA_ST AFS_SEL[1:0] | RM p.6; RM p.15 §4.5 |
| AFS_SEL / sensitivity | 0: ±2 g, 16384 LSB/g · 1: ±4 g, 8192 · 2: ±8 g, 4096 · **3: ±16 g, 2048 LSB/g** | RM p.30 §4.18 (Registers 59 to 64); PS p.13 §6.2 "Accelerometer Specifications" (16,384 / 8,192 / 4,096 / 2,048) |
| ACCEL_XOUT_H | **0x3B** (59); through 0x40 for X/Y/Z H/L | RM p.7 |
| I2C address | AD0 = 0: 1101000 (**0x68**); AD0 = 1: 1101001 (**0x69**); "b110100X" | PS p.15 (electrical specifications); PS p.36 |
| I2C speed | 100 kHz standard, 400 kHz fast | PS p.15 |
| VDD | 2.375 V–3.46 V | PS p.7 |
| Temperature | specified –40 to +85 °C (PS p.14); absolute max operating –40 to +105 °C; unpowered shock 10,000 g for 0.2 ms (PS p.20) | |

## 7. INA180_datasheet.pdf (TI SBOS741H, April 2017, revised July 2022)

Printed page = PDF page.

- Gain variants (p.1): **A1 = 20 V/V, A2 = 50 V/V, A3 = 100 V/V,
  A4 = 200 V/V**.
- Common-mode range (p.1): **–0.2 V to +26 V**.
- Supply VS (p.1): **2.7 V to 5.5 V**; absolute max 6 V (p.7).
- Output swing (p.8, Electrical Characteristics, RL = 10 kΩ, –40…125 °C):
  - to VS: typ VS – 0.02 V, max VS – 0.03 V.
  - to GND: typ GND + 0.5 mV, max GND + 5 mV.
- Bandwidth (p.8): A1 350 kHz, A2 210 kHz, A3 150 kHz, A4 105 kHz.
- Quiescent current (p.1): 260 µA max.
- Offset (p.1): ±150 µV max at VCM = 0 V.
- [Note: the output cannot go below ground, so one INA180 measures one
  current direction only.]

## 8. VOM1271_datasheet.pdf (Vishay doc 83469, Rev 1.9, 08-Aug-2023)

| Item | Value | Where |
|---|---|---|
| Open-circuit output voltage VOC | IF 5 mA: 8.1 typ · **IF 10 mA: min 7.8, typ 8.4 V** · 20 mA: 8.7 · 30 mA: 8.9 V | p.2 Electrical characteristics |
| Short-circuit current ISC | IF 5 mA: 7 µA · **IF 10 mA: min 6, typ 15 µA** · 20 mA: 30 µA · 30 mA: 47 µA | p.2 |
| Turn-on / turn-off | ton typ **53 µs**, toff typ **65 µs** (CL = 200 pF, IF = 20 mA, PW 2 ms, 50 % duty) | p.2 Switching characteristics |
| LED forward current | absolute max continuous 50 mA; VF 1.2/1.4/1.6 V at 10 mA. A "recommended" operating IF is **not found** (only test points 5–30 mA) | p.2 |
| Isolation | VISO **3750 VRMS** (UL1577, 1 min); VIOTM 6000 Vpeak; VIORM 707 Vpeak; creepage/clearance ≥ 5 mm | p.1, p.3 Safety and insulation ratings |
| Ambient operating range | –40 to +100 °C | p.2 |

[Note: the ton/toff figures are for a 200 pF load. A real MOSFET gate (for
example IRLZ44N Qg max 48 nC) charged at about 15 µA takes milliseconds, not
microseconds. This is my arithmetic, not a datasheet figure.]

## 9. IRLZ44N_datasheet.pdf / IRL540N_datasheet.pdf (Infineon, IRLZ44NPbF Rev 2.1 2026-08-12 / IRL540NPbF Rev 2.1 2026-08-18)

| | IRLZ44N | IRL540N | Where |
|---|---|---|---|
| V(BR)DSS | 55 V | 100 V | p.1, p.2 |
| RDS(on) max | 22 mΩ @ VGS 10 V, ID 25 A · **25 mΩ @ 5.0 V** · 35 mΩ @ 4.0 V (21 A) | 44 mΩ @ 10 V, 18 A · **53 mΩ @ 5.0 V** · 63 mΩ @ 4.0 V (15 A) | p.2 Electrical characteristics |
| VGS max | ±16 V | ±16 V | p.1 Absolute max |
| ID @ TC 25 °C (VGS 10 V) | 47 A (33 A @ 100 °C) | 36 A (26 A @ 100 °C) | p.1 |
| RθJA | 62 °C/W | 62 °C/W | p.1 Thermal resistance |
| VGS(th) | 1.0–2.0 V | 1.0–2.0 V | p.2 |
| Qg max | 48 nC | 74 nC | p.2 |

## 10. TL431_datasheet.pdf (TI SLVS543S, revised May 2024) and LM393_datasheet.pdf (TI SLCS005AH, revised April 2025)

**TL431.** Tolerance at 25 °C (p.1): B grade 0.5 %, A grade 1 %, standard
grade 2 %. Vref at VKA = Vref, IKA = 10 mA:

| Grade | Min | Typ | Max | Where |
|---|---|---|---|---|
| standard (TL431C) | 2440 mV | 2495 mV | 2550 mV | p.6, §6.5 |
| A (TL431AC) | 2470 mV | 2495 mV | 2520 mV | p.9, §6.8 |
| B (TL431BC) | 2483 mV | 2495 mV | 2507 mV | p.12, §6.11 |

- Imin (minimum cathode current for regulation): typ **0.4 mA, max 1 mA**
  (p.6, and the same in the other grade tables).
- Sink current range (p.1): 1–100 mA.
- Output adjustable from Vref to 36 V (p.1).

**LM393.**

- Supply range, Recommended Operating Conditions (p.4 §5.2):
  - non-V devices 2–30 V;
  - V devices 2–32 V;
  - "B" devices 2–36 V.
- Input voltage range (p.4): non-B 0 to (V+) – 2.0 V; B from –0.1 V.
- VICR for LM393 without A suffix (p.8, Electrical Characteristics): 0 to
  VCC – 1.5 V at 25 °C, 0 to VCC – 2 V over the full temperature range.
- Output: open-collector (p.17 "The open-collector outputs allow the user to
  level shift…"). The B-version text says "open drain NPN".

## 11. LM2596_datasheet.pdf (TI SNVS124G, revised March 2023) and LM5164_datasheet.pdf (TI SNVSAU4D, revised February 2026)

**LM2596.**

- Absolute maximum supply voltage (p.5 §7.1): **45 V**.
- Operating conditions (p.5 §7.3): supply 4.5–40 V, temperature –40 to
  125 °C.
- Output current: 3 A (p.1).
- Frequency: 150 kHz (p.1).
- RθJA (p.5 §7.4): the extracted table text is ambiguous about which package gets 50 °C/W; read it from the PDF.

**LM5164.**

- Input (p.1): **6 V to 100 V**.
- Output current (p.1): **1 A**.
- Supply current (p.5, Electrical Characteristics, VIN = 24 V):
  - shutdown 3 µA typ / 15 µA max;
  - sleep 10.5 µA typ / 25 µA max (no-load IQ, also on p.1);
  - active 600 / 880 µA.
- Reference: 1.2 V (p.1).
- Switching frequency: up to 1 MHz (p.1).
- **5 V application example: not found.** The only typical application is
  12 V / 1 A, VIN 15–100 V, 300 kHz (p.16 Figure 7-1, p.17 Table 7-1):
  - CIN 2 × 2.2 µF 100 V X7R;
  - COUT 2 × 22 µF 25 V X7R;
  - LO 68 µH (MSS1246T-683);
  - CBST 2.2 nF;
  - RRON 100 kΩ;
  - RFB1 453 kΩ, RFB2 49.9 kΩ;
  - RA 453 kΩ, CA 3300 pF, CB 56 pF.
- RRON (kΩ) = VOUT (V) × 2500 / FSW (kHz) (p.17, Eq. 15).

## 12. NTCLE100E3_datasheet.pdf (Vishay BCcomponents doc 29049, revision 07-May-2025)

- NTCLE100E3103 (10 kΩ) row (p.2, Electrical data and ordering information):
  - R25 = 10 000 Ω;
  - **R25 tolerance ±2, ±3 or ±5 %** (the SAP letter G/H/J picks the
    tolerance);
  - **B25/85 = 3977 K, ±0.75 %** (material "Mat A").
- Operating range (p.1): –40 to +125 °C continuously; ≤ 150 °C for short
  periods.
- Thermal time constant (p.1): 15 s.
- Dissipation factor (p.1): 7 mW/K.
- The coating "has no specified insulation properties" and the part is "Not
  intended for potted applications" (p.1).
- **R/T table:** the table gives **resistance in Ω**, not ratios. The values
  below are for NTCLE100E3103 (R25 = 10 kΩ), so RT/R25 = value / 10 000.
  Source: p.10, "Resistance values at intermediate temperatures with R25 at
  (2.2 … 10) kΩ".

| T (°C) | RT (Ω) | TCR (%/K) | ΔR/R due to B tol. (%) |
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

- Steinhart-Hart style constants for Mat A, B25/85 3977 K (p.4):
  - A = –14.6337, B = 4791.842, C = –115334, D = –3.730535E+06;
  - A1 = 3.354016E-03, B1 = 2.569850E-04, C1 = 2.620131E-06,
    D1 = 6.383091E-08.

## 13. KSD9700 bimetal thermostat

**Not obtained.** No manufacturer PDF was found; the guessed manufacturer host
did not resolve.

## 14. Cells and batteries

### Panasonic_NCR18650B_spec.pdf (Panasonic/SANYO 1-page spec, "VERSION 13.11 R1", ©2012 SANYO Energy (U.S.A.)), p.1

- Charging: CC-CV, standard 1625 mA, **4.20 V**, 4.0 h. Test conditions read
  "CC-CV 0.5C (max) 4.20V, 65 mA cut-off at 25 °C".
- Charge temperature: **0 to +45 °C**. Footnote: "At temperatures below 10 °C,
  charge at a 0.25C rate."
- Discharge –20 to +60 °C; storage –20 to +50 °C.
- Discharge cut-off in the test conditions: 2.50 V.
- Capacity: rated min 3200 mAh (20 °C); typ 3350 mAh.
- Cycle life: **not found in text** (graph only).

### Samsung_INR18650-35E_spec.pdf (Samsung SDI spec Ver. 1.1, 9 July 2015; printed page = PDF page – 1)

- Charging voltage **4.2 V**, CC-CV (p.3, printed 2, §3.2/§3.4).
- Standard charge 1700 mA (0.5C), 0.02C (68 mA) cut-off; for cycle life
  1020 mA (§3.5).
- **Max charge current 2000 mA** "(not for cycle life)" (§3.7).
- Max discharge: 8 A continuous, 13 A not continuous (§3.8).
- **Discharge cut-off 2.65 V** (§3.9).
- Operating temperature, cell surface (§3.12): **charge 0 to 45 °C**,
  discharge –10 to 60 °C.
- Cycle life (p.7, printed 6, §7.9): charge 1020 mA with 100 mA cut-off,
  discharge 3400 mA to 2.65 V. **After 500 cycles ≥ 2010 mAh (60 % of
  standard capacity).**
- Overcharge safety test (p.8 §9.1): 12 V / 3C for 7 h; no fire, no
  explosion.

### A123_ANR26650M1-B_datasheet.pdf (A123 Systems MD100113-02, ©2012), p.1

- Nominal voltage 3.3 V; capacity 2.5/2.4 Ah.
- **Recommended standard charge: 2.5 A to 3.6 V CCCV, 60 min.**
- Fast charge to 80 % SOC: 10 A to 3.6 V CC, 12 min.
- Max continuous discharge 50 A; pulse 120 A for 10 s.
- **Cycle life > 1,000 cycles** (20 A discharge, 100 % DOD).
- **Operating temperature –30 °C to 55 °C**; storage –40 to 60 °C.
- A separate charge-temperature range: **not found**.
- Discharge cut-off voltage: **not found in text**. The p.2 graph axes run
  down to 2.0 V.

### Yuasa_NP_VRLA_manual.pdf (Yuasa NP series Application Manual, Rev. 5/00; printed page = PDF page – 2)

- Float (standby): **2.25–2.30 V/cell**. Cyclic: **2.35–2.47 V/cell**
  (p.20, printed 18).
- Two-step charger (p.19, printed 17):
  - 1st step 2.45 V/cell (2.35–2.47 max);
  - 2nd step 2.28 V/cell (2.25–2.30);
  - switch to the 2nd step at 0.05CA (0.04–0.08CA);
  - initial current 0.25CA "(to 1.0CA, max.)".
- Initial charge current (p.21, printed 19): "recommended that the charging
  current be normally limited to **0.25CA**". In standby use the battery
  "will not accept more than 2CA".
- Temperature compensation (p.23, printed 21): **–3 mV/°C/cell (standby),
  –4 mV/°C/cell (cyclic)**, centre point **20 °C** (the PDF shows "200C").
  Not needed indoors at 5–40 °C if the voltage is set for the average
  temperature.
- Operating temperature (p.27, printed 25): **–15 °C to 50 °C**; ideal 20 °C;
  cyclic use recommended 5–35 °C.
- Float life about 5 years at 2.25–2.30 V/cell and about 20 °C (p.26,
  printed 24).
- Top-charge recommendations (p.22, printed 20): 0.1CA for 4–6 h, or
  2.40 V/cell for 15–20 h, within 6 months of manufacture.
- Electrolyte freezing data: **not found**.

### Yuasa_NP_shortform_brochure.pdf (Yuasa NP series shortform brochure)

- Operating temperature range (p.3): **charge –15 °C to 50 °C**, discharge
  –20 °C to 60 °C, storage –20 °C to 50 °C. The PDF text shows "Charge – 15C
  to 50C".
- Float: **2.275 V/cell** continuous; final float current typically
  0.0005CA–0.004CA (p.4).
- Life: about 5 years float; over a thousand cycles depending on depth of
  discharge (p.3).

### Yuasa_Powersports_technical_manual_2014.pdf (Yuasa Battery Inc. "Technical Manual – Powersports Batteries"; covers flooded "Conventional" and AGM 12 V batteries, not the NP series)

- Electrolyte freezing points, by specific gravity (p.24, "Sulfation and
  Freezing"; °C is my conversion):

  | Specific gravity | Freezing point | [°C] |
  |---|---|---|
  | 1.265 | –75 °F | [–59 °C] |
  | 1.225 | –35 °F | [–37 °C] |
  | 1.200 | –17 °F | [–27 °C] |
  | 1.150 | +5 °F | [–15 °C] |
  | 1.100 | +18 °F | [–8 °C] |
  | 1.050 | +27 °F | [–3 °C] |

- p.24 text: "a discharged (dead) battery will freeze at only 27 °F".
- p.7 text: a deeply discharged battery "may freeze at temperatures as high
  as 32 °F (0 °C)". Suggested operating range –10 °C to 60 °C.
- [The two pages give different "discharged" freezing points: 27 °F on
  p.24, 32 °F on p.7.]
- Vehicle charging system 14.0–14.8 V (p.9).
- Smart charger peaks at 14.4 V, then floats (p.2, p.16).
- Fully charged open-circuit voltage: 12.6 V (12.8 V with Sulfate Stop) or
  higher (p.13).

### Panasonic_VRLA_handbook.pdf (Panasonic "VRLA Handbook", industrial batteries, English; edition date not printed in the extracted text (a third-party listing calls it the 2013 edition); each PDF page is a 2-page spread)

- Temperature ranges (p.10, printed 18–19, "Temperature conditions"):
  **charge 0 °C to 40 °C**, discharge –15 °C to 50 °C, storage –15 °C to
  40 °C.
- Cycle use (p.10): 2.45 V/cell at 20–25 °C. CV-CC charging: 0.4 CA limit,
  2.45 V/cell, 6–12 h.
- Charge voltage table (p.11, printed 20–21, "Charging Methods and
  Applications"):
  - Cycle use: 7.25–7.45 V per 6 V battery, **14.5–14.9 V per 12 V
    battery**, initial current ≤ 0.4 CA.
  - Trickle/float: 6.8–6.9 V per 6 V, **13.6–13.8 V per 12 V**; trickle
    initial current about 0.15 CA.
- Temperature table (p.11, "Relation between standard voltage value … and
  temperature"):

  | Use | 0 °C | 20 °C | 40 °C |
  |---|---|---|---|
  | Cycle, 12 V | 15.4 V | 14.7 V | 14.2 V |
  | Trickle, 12 V | 14.1 V | 13.7 V | 13.4 V |

  - An explicit mV/°C/cell figure is **not found** (graph only).
  - [Derived from this table: cycle (15.4 – 14.2) / 6 / 40 ≈ **–5.0 mV/°C/
    cell**; trickle (14.1 – 13.4) / 6 / 40 ≈ –2.9 mV/°C/cell.]
- Temperature compensation (p.11) is said to extend life by about 5 % at
  30 °C, 10 % at 35 °C and 15 % at 40 °C.
- Charging temperature (p.12, printed 22–23):
  - charge in 0–40 °C, optimum 5–35 °C;
  - "Charging at 0 °C or below and 40 °C or higher is not recommended";
  - in cyclic use, do not charge for 24 h or longer;
  - use a charging timer;
  - do not charge batteries in parallel.
- Electrolyte freezing data: **not found**.

### Panasonic_NiMH_handbook.pdf (Panasonic Energy "Ni-MH Technical Handbook – Industrial Batteries for Professionals", printed in Germany 2023; each PDF page is a 2-page spread)

- Charging temperature (p.5, printed 8–9): 0–45 °C; best efficiency
  10–30 °C; efficiency drops above 40 °C.
- Trickle (p.5):
  - "Trickle charging cannot be used with Ni-MH batteries, except specific
    high temperature batteries";
  - after a rapid refresh charge, use **0.033 It to 0.05 It** with a timer
    on total charge time.
- Charge methods table (p.11, printed 20–21):
  - –ΔV cutoff and dT/dt cutoff methods, both 0.5–1 It, 1–2 h;
  - charge level about 100–120 % (–ΔV) or about 100–110 % (dT/dt);
  - after-charge trickle 1/30–1/20 It;
  - semi-constant-current max 0.1 It for 15 h.
- **Numeric –ΔV value:** only in cell data charts: "Charge: 650 mA
  **–dV = 10 mV**, 20 °C" (p.13, per single-cell test).
- **dT/dt value: not found** (the method is named; any number is only in
  graphics).
- **Maximum temperature cutoff value: not found.**
- **Timer value: not found.** A timer is recommended (p.5).
- Example cell (p.13): standard charge 0–45 °C, rapid charge 0–40 °C,
  discharge –10 to 65 °C.
- Life (p.5): normally 2 years or 500 cycles.

### Energizer_NiMH_handbook.pdf (Energizer "Nickel Metal Hydride (NiMH) Handbook and Application Manual", Version NiMH02.01, ©2010)

- Charging 0 °C to 50 °C; discharging 0 °C to 50 °C (p.2).
- Timer charger: 0.1 C for 12–14 h is "well suited" (p.12).
- Maintenance/trickle: **less than 0.025 C (C/40)** recommended (p.12).

### Energizer_charger_application_manual.pdf (Energizer "NiMH Battery Chargers – Handbook and Application Manual", ©2008)

- Delta V (p.2): "When battery voltage reaches a peak and subsequent decrease
  (e.g. **15 mV**), charge is terminated". This typically happens at 85–95 %
  of full charge. Per-cell or per-pack is not stated.
- Temperature termination at a "maximum temperature limit" is used as a
  backup (p.2). **Numeric limit not found.**
- Timer as a backup (p.3); no value given.
- Glossary (p.4): "Typical trickle charges are between 0.03C and 0.05C".
- **dT/dt value: not found.**
