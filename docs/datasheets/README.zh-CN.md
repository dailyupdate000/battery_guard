[English](README.md) | **简体中文**

# docs/datasheets：离线参考资料库

这些 PDF 收集于 2026-12-22。每个文件都以 `%PDF` 开头，并且
能用 pypdf 打开。下面的页数是 pypdf 统计的页数。校验和在
`SHA256SUMS` 中；用 `sha256sum -c SHA256SUMS` 进行校验。从这些文件中
提取的数值（附页码）在 `FACTS.md` 中。

“来源”一栏说明文件的出处。**Manufacturer（厂商）** 表示从
制造商自己的网站下载。**Mirror（镜像）** 表示由分销商或第三方托管的
制造商文档副本：内容来自制造商，
但该副本可能不是最新版本。

## 微控制器

**下面 5 份 STMicroelectronics 文档未包含在本仓库中。** 如需离线使用，请按文档编号（DS5319、RM0008、PM0075、DS9405、RM0090）从 st.com 免费下载，并按表中的文件名保存到此文件夹。`FACTS.md` 中的页码对应表中所列的版本。

| 文件 | 页数 | 内容 | 发布者 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| `STM32F103C8_datasheet.pdf` （未包含） | 114 | STM32F103x8/xB 中等容量产品数据手册（电气特性、ADC、时钟、闪存） | STMicroelectronics DS5319 Rev 20 | 未包含：请从 st.com 下载 |
| `RM0008_STM32F103_reference_manual.pdf` （未包含） | 1136 | STM32F101/102/103/105/107 参考手册（寄存器） | STMicroelectronics RM0008 Rev 21 | 未包含：请从 st.com 下载 |
| `PM0075_STM32F10x_flash_programming.pdf` （未包含） | 31 | STM32F10xxx 闪存编程手册（密钥、编程/擦除） | STMicroelectronics PM0075, Doc ID 17863 Rev 2 (August 2012) | 未包含：请从 st.com 下载 |
| `STM32F429_datasheet.pdf` （未包含） | 240 | STM32F427/429 数据手册 | STMicroelectronics DS9405 Rev 14 | 未包含：请从 st.com 下载 |
| `RM0090_STM32F429_reference_manual.pdf` （未包含） | 1743 | STM32F405/407/415/417/427/429/437/439 参考手册 | STMicroelectronics RM0090 Rev 23 | 未包含：请从 st.com 下载 |

## 传感器

| 文件 | 页数 | 内容 | 发布者 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| `BME280_datasheet.pdf` | 60 | 湿度/气压/温度传感器数据手册，含整数补偿代码 | 封面为 Bosch Sensortec BST-BME280-DS001-24, rev 1.24 (Feb 2024)；内页页脚为 DS001-23 rev 1.23 | Manufacturer（bosch-sensortec.com） |
| `MPU-6050_product_spec.pdf` | 57 | MPU-6000/6050 产品规格书 | InvenSense PS-MPU-6000A-00 Rev 3.1 (10/24/2011)，**较旧版本** | Mirror（SparkFun CDN）；TDK/InvenSense 网站返回的是 HTML |
| `MPU-6050_register_map.pdf` | 47 | MPU-6000/6050 寄存器映射及说明 | InvenSense RM-MPU-6000A-00 Rev 4.0 (03/09/2012)，**较旧版本** | Mirror（SparkFun CDN） |
| `NTCLE100E3_datasheet.pdf` | 17 | 径向引线 NTC 热敏电阻，含 R/T 表和 Steinhart-Hart 常数 | Vishay BCcomponents doc 29049, revision 07-May-2025 | Manufacturer（vishay.com） |

## 模拟、开关与电源

| 文件 | 页数 | 内容 | 发布者 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| `INA180_datasheet.pdf` | 53 | INAx180 电流检测放大器（增益 20/50/100/200） | Texas Instruments SBOS741H (revised July 2022) | Manufacturer（ti.com） |
| `VOM1271_datasheet.pdf` | 7 | 带快速关断的光伏 MOSFET 驱动器（隔离栅极驱动） | Vishay doc 83469 Rev 1.9 (08-Aug-2023) | Manufacturer（vishay.com） |
| `IRLZ44N_datasheet.pdf` | 9 | IRLZ44NPbF 55 V 逻辑电平 N 沟道 MOSFET | Infineon (International Rectifier) Rev 2.1, 2026-08-12 | Manufacturer（infineon.com） |
| `IRL540N_datasheet.pdf` | 9 | IRL540NPbF 100 V 逻辑电平 N 沟道 MOSFET | Infineon (International Rectifier) Rev 2.1, 2026-08-18 | Manufacturer（infineon.com） |
| `TL431_datasheet.pdf` | 85 | TL431/TL432 可编程并联基准 | Texas Instruments SLVS543S (revised May 2024) | Manufacturer（ti.com） |
| `LM393_datasheet.pdf` | 56 | LM393/LM393B/LM2903 系列双比较器 | Texas Instruments SLCS005AH (revised April 2025) | Manufacturer（ti.com） |
| `LM2596_datasheet.pdf` | 47 | 3 A、150 kHz 降压稳压器（最高工作电压 40 V） | Texas Instruments SNVS124G (revised March 2023) | Manufacturer（ti.com） |
| `LM5164_datasheet.pdf` | 38 | 100 V 输入、1 A 同步降压转换器，超低 IQ | Texas Instruments SNVSAU4D (revised February 2026) | Manufacturer（ti.com） |

## 电芯与电池

| 文件 | 页数 | 内容 | 发布者 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| `Panasonic_NCR18650B_spec.pdf` | 1 | NCR18650B 锂离子电芯，1 页规格书 | Panasonic / SANYO Energy (U.S.A.), "VERSION 13.11 R1", ©2012 | Mirror（batteryspace.com） |
| `Samsung_INR18650-35E_spec.pdf` | 19 | INR18650-35E 锂离子电芯，完整产品规格书 | Samsung SDI, Spec. Ver. 1.1 (9 July 2015) | Mirror（orbtronic.com） |
| `A123_ANR26650M1-B_datasheet.pdf` | 2 | ANR26650M1-B 磷酸铁锂（Nanophosphate）电芯数据手册 | A123 Systems MD100113-02, ©2012 | Mirror（bto.pl） |
| `Yuasa_NP_VRLA_manual.pdf` | 32 | NP 系列密封铅酸（VRLA）应用手册：充电、温度补偿、寿命 | Yuasa, "NP App Man" Rev. 5/00 | Mirror（ADI Global Distribution CDN） |
| `Yuasa_NP_shortform_brochure.pdf` | 6 | NP 系列 VRLA 简明手册（温度范围、浮充电压、型号表） | Yuasa（未印文档编号） | Mirror（Farnell） |
| `Yuasa_Powersports_technical_manual_2014.pdf` | 28 | Yuasa “Technical Manual – Powersports Batteries”（富液式/AGM 12 V）：**电解液冰点表** | Yuasa Battery Inc., 2014（文件名；文档 id "501644-2"） | Mirror（mathscinotes.com） |
| `Panasonic_VRLA_handbook.pdf` | 70 | Panasonic VRLA 手册：充电方法、电压与温度对照表、温度范围、数据表 | Panasonic industrial batteries（提取的文本中无版本日期） | Mirror（sos.sk） |
| `Panasonic_NiMH_handbook.pdf` | 32 | 镍氢技术手册：充电方法（–ΔV、dT/dt）、涓流充电倍率、温度 | Panasonic Energy, 2023 年德国印刷 | Manufacturer（energy.panasonic.com） |
| `Energizer_NiMH_handbook.pdf` | 16 | 镍氢手册及应用指南 | Energizer, Version NiMH02.01, ©2010 | Manufacturer（data.energizer.com） |
| `Energizer_charger_application_manual.pdf` | 4 | 镍氢电池充电器手册：delta-V、温度和定时器终止 | Energizer Brands, ©2008 | Manufacturer（data.energizer.com） |

## 缺失或替代的文件

- **KSD9700 双金属温控开关**（可选）：未找到厂商 PDF。
  猜测的主机名 `ksd-thermostat.com` 无法解析。KSD9700 零件由
  许多中国厂商销售，没有统一的官方数据手册。
- **Samsung INR18650-25R**：无法下载 PDF 副本（镜像站
  返回的是 HTML）。改为收录 INR18650-35E 规格书。
- **MPU-6050 最新版本**（PS rev 3.4，RM rev 4.2）：TDK/InvenSense
  网站返回的是 HTML 页面，因此收录了来自 SparkFun 的 rev 3.1 / rev 4.0 副本。
  FACTS.md 中使用的数值（WHO_AM_I、PWR_MGMT_1、
  ACCEL_CONFIG、灵敏度、地址）都是基本的寄存器事实。
- **来自 Yuasa 官网的 Yuasa NP 手册**：yuasabatteries.com 返回的是
  HTML。收录的是分销商副本（Rev. 5/00）。
- **来自 Panasonic 的 Panasonic VRLA 手册**：Panasonic 的 URL 返回 HTML 或
  超时。收录的是分销商副本。
- **给出 dT/dt 数值或最高温度截止值的镍氢文档**：
  Panasonic 和 Energizer 手册的正文中都没有给出数值。见 FACTS.md。
