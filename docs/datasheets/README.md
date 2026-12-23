**English** | [简体中文](README.zh-CN.md)

# docs/datasheets: offline reference library

These PDFs were collected on 2026-12-22. Every file starts with `%PDF` and
opens in pypdf. Page counts below are pypdf's counts. Checksums are in
`SHA256SUMS`; check them with `sha256sum -c SHA256SUMS`. Values extracted
from these files, with page numbers, are in `FACTS.md`.

"Source" says where the file came from. **Manufacturer** means downloaded from
the maker's own website. **Mirror** means a copy of the maker's document
hosted by a distributor or a third party: the content is the manufacturer's,
but the copy may not be the latest revision.

## Microcontrollers

**The five STMicroelectronics documents below are not included in this repository.** Download them free from st.com by their document number (DS5319, RM0008, PM0075, DS9405, RM0090) and save them here under the file names shown, if you want them offline. The page numbers in `FACTS.md` refer to the revisions listed.

| File | Pages | What it is | Publisher / document no. / revision | Source |
|---|---|---|---|---|
| `STM32F103C8_datasheet.pdf` (not included) | 114 | STM32F103x8/xB medium-density datasheet (electrical, ADC, clocks, flash) | STMicroelectronics DS5319 Rev 20 | Not included: download from st.com |
| `RM0008_STM32F103_reference_manual.pdf` (not included) | 1136 | STM32F101/102/103/105/107 reference manual (registers) | STMicroelectronics RM0008 Rev 21 | Not included: download from st.com |
| `PM0075_STM32F10x_flash_programming.pdf` (not included) | 31 | STM32F10xxx flash programming manual (keys, program/erase) | STMicroelectronics PM0075, Doc ID 17863 Rev 2 (August 2012) | Not included: download from st.com |
| `STM32F429_datasheet.pdf` (not included) | 240 | STM32F427/429 datasheet | STMicroelectronics DS9405 Rev 14 | Not included: download from st.com |
| `RM0090_STM32F429_reference_manual.pdf` (not included) | 1743 | STM32F405/407/415/417/427/429/437/439 reference manual | STMicroelectronics RM0090 Rev 23 | Not included: download from st.com |

## Sensors

| File | Pages | What it is | Publisher / document no. / revision | Source |
|---|---|---|---|---|
| `BME280_datasheet.pdf` | 60 | Humidity/pressure/temperature sensor datasheet, with integer compensation code | Bosch Sensortec BST-BME280-DS001-24, rev 1.24 (Feb 2024) on the cover; inner footers say DS001-23 rev 1.23 | Manufacturer (bosch-sensortec.com) |
| `MPU-6050_product_spec.pdf` | 57 | MPU-6000/6050 product specification | InvenSense PS-MPU-6000A-00 Rev 3.1 (10/24/2011), **older revision** | Mirror (SparkFun CDN); the TDK/InvenSense site returned HTML |
| `MPU-6050_register_map.pdf` | 47 | MPU-6000/6050 register map and descriptions | InvenSense RM-MPU-6000A-00 Rev 4.0 (03/09/2012), **older revision** | Mirror (SparkFun CDN) |
| `NTCLE100E3_datasheet.pdf` | 17 | NTC thermistors, radial, with R/T tables and Steinhart-Hart constants | Vishay BCcomponents doc 29049, revision 07-May-2025 | Manufacturer (vishay.com) |

## Analog, switching and power

| File | Pages | What it is | Publisher / document no. / revision | Source |
|---|---|---|---|---|
| `INA180_datasheet.pdf` | 53 | INAx180 current-sense amplifier (gains 20/50/100/200) | Texas Instruments SBOS741H (revised July 2022) | Manufacturer (ti.com) |
| `VOM1271_datasheet.pdf` | 7 | Photovoltaic MOSFET driver with fast turn-off (isolated gate drive) | Vishay doc 83469 Rev 1.9 (08-Aug-2023) | Manufacturer (vishay.com) |
| `IRLZ44N_datasheet.pdf` | 9 | IRLZ44NPbF 55 V logic-level N-MOSFET | Infineon (International Rectifier) Rev 2.1, 2026-08-12 | Manufacturer (infineon.com) |
| `IRL540N_datasheet.pdf` | 9 | IRL540NPbF 100 V logic-level N-MOSFET | Infineon (International Rectifier) Rev 2.1, 2026-08-18 | Manufacturer (infineon.com) |
| `TL431_datasheet.pdf` | 85 | TL431/TL432 programmable shunt reference | Texas Instruments SLVS543S (revised May 2024) | Manufacturer (ti.com) |
| `LM393_datasheet.pdf` | 56 | LM393/LM393B/LM2903 family dual comparators | Texas Instruments SLCS005AH (revised April 2025) | Manufacturer (ti.com) |
| `LM2596_datasheet.pdf` | 47 | 3 A, 150 kHz step-down regulator (max 40 V operating) | Texas Instruments SNVS124G (revised March 2023) | Manufacturer (ti.com) |
| `LM5164_datasheet.pdf` | 38 | 100 V input, 1 A synchronous buck, ultra-low IQ | Texas Instruments SNVSAU4D (revised February 2026) | Manufacturer (ti.com) |

## Cells and batteries

| File | Pages | What it is | Publisher / document no. / revision | Source |
|---|---|---|---|---|
| `Panasonic_NCR18650B_spec.pdf` | 1 | NCR18650B Li-ion cell, 1-page specification | Panasonic / SANYO Energy (U.S.A.), "VERSION 13.11 R1", ©2012 | Mirror (batteryspace.com) |
| `Samsung_INR18650-35E_spec.pdf` | 19 | INR18650-35E Li-ion cell, full product specification | Samsung SDI, Spec. Ver. 1.1 (9 July 2015) | Mirror (orbtronic.com) |
| `A123_ANR26650M1-B_datasheet.pdf` | 2 | ANR26650M1-B LiFePO4 (Nanophosphate) cell datasheet | A123 Systems MD100113-02, ©2012 | Mirror (bto.pl) |
| `Yuasa_NP_VRLA_manual.pdf` | 32 | NP series sealed lead-acid (VRLA) Application Manual: charging, temperature compensation, life | Yuasa, "NP App Man" Rev. 5/00 | Mirror (ADI Global Distribution CDN) |
| `Yuasa_NP_shortform_brochure.pdf` | 6 | NP series VRLA shortform brochure (temperature ranges, float voltage, model table) | Yuasa (no document number printed) | Mirror (Farnell) |
| `Yuasa_Powersports_technical_manual_2014.pdf` | 28 | Yuasa "Technical Manual – Powersports Batteries" (flooded/AGM 12 V): **electrolyte freezing-point table** | Yuasa Battery Inc., 2014 (file name; document id "501644-2") | Mirror (mathscinotes.com) |
| `Panasonic_VRLA_handbook.pdf` | 70 | Panasonic VRLA Handbook: charging methods, voltage vs temperature table, temperature ranges, data sheets | Panasonic industrial batteries (no edition date in the extracted text) | Mirror (sos.sk) |
| `Panasonic_NiMH_handbook.pdf` | 32 | Ni-MH Technical Handbook: charge methods (–ΔV, dT/dt), trickle rates, temperatures | Panasonic Energy, printed in Germany 2023 | Manufacturer (energy.panasonic.com) |
| `Energizer_NiMH_handbook.pdf` | 16 | NiMH Handbook and Application Manual | Energizer, Version NiMH02.01, ©2010 | Manufacturer (data.energizer.com) |
| `Energizer_charger_application_manual.pdf` | 4 | NiMH battery chargers handbook: delta-V, temperature and timer termination | Energizer Brands, ©2008 | Manufacturer (data.energizer.com) |

## Missing or substituted

- **KSD9700 bimetal thermostat** (optional): no manufacturer PDF found. The
  guessed host `ksd-thermostat.com` did not resolve. KSD9700 parts are sold
  by many Chinese makers without a single official datasheet.
- **Samsung INR18650-25R**: no PDF copy could be downloaded (the mirrors
  returned HTML). The INR18650-35E specification is included instead.
- **MPU-6050 newest revisions** (PS rev 3.4, RM rev 4.2): the TDK/InvenSense
  site returned HTML pages, so rev 3.1 / rev 4.0 copies from SparkFun are
  included. The values used in FACTS.md (WHO_AM_I, PWR_MGMT_1,
  ACCEL_CONFIG, sensitivities, addresses) are basic register facts.
- **Yuasa NP manual from Yuasa's own site**: yuasabatteries.com returned
  HTML. A distributor copy (Rev. 5/00) is included.
- **Panasonic VRLA handbook from Panasonic**: Panasonic URLs returned HTML or
  timed out. A distributor copy is included.
- **A Ni-MH document with a numeric dT/dt or maximum-temperature cutoff**:
  neither the Panasonic nor the Energizer handbook states a number in its
  text. See FACTS.md.
