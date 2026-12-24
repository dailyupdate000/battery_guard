[English](README.md) | **简体中文**

# Battery Guardian

一款用于 STM32F103（Blue Pill）或 STM32F429 的充电监护器。它会**在电池变得危险之前
切断充电器**，发出用户可以静音的报警（充电器保持关闭），并**限制充电以延长电池
寿命**。它完全离线工作，支持锂离子、磷酸铁锂、铅酸（AGM / 富液 / 胶体）、镍氢以及
自定义电池，范围从 1 节电芯到约 100 V
（12 V、24 V、72 V）。

```
 CHARGER ──► [ fuse ]──[ MOSFET switch ]──[ fuse ]──► BATTERY
                              ▲
     STM32F103 ── voltage, current, 2 battery temperatures, air temperature /
                  humidity / pressure, water, impact / fall / tilt,
                  buzzer, LEDs, button, DIP switch, serial console
```

![成品预期外观（示意图）](docs/images/11_device_closed.svg)

*预期成品外观示意图，根据设计绘制，并非实物照片：尚未制作样机。* 盒内布置：[12_device_open.svg](docs/images/12_device_open.svg)；装配好的 PCB：[13_pcb_top.svg](docs/images/13_pcb_top.svg)。

![概念总览图](docs/images/14_concept_overview.jpg)

*概念总览图（艺术示意图，来自 `battery_guard_pictures.zip`）。仅供示意，与实际设计不同：真实设备没有显示屏和按键面板，只有两个指示灯（红、绿）、一个按钮和一个拨码开关，并且用 MOSFET 而不是继电器来通断充电器。真实外观请以上面的图纸为准。*

![系统框图](docs/images/01_block_diagram.svg)

电路图和接线图：[docs/images/](docs/images/README.zh-CN.md)。

**从这里开始：** [docs/01_overview_and_safety.zh-CN.md](docs/01_overview_and_safety.zh-CN.md)

**每个功能如何工作（原理、数值和来源）：** [docs/10_functions_explained.zh-CN.md](docs/10_functions_explained.zh-CN.md)

## 目录

1. [需求](#需求)：设备必须做到什么，以及每条需求如何实现
2. [所需物品](#所需物品)：零件、工具、软件、技能
3. [工作条件与限制](#工作条件与限制)
   · 充电器连接与兼容性：[docs/09](docs/09_charger_connection.zh-CN.md)
4. [状态](#状态2026-12-22)
5. [文件夹结构](#文件夹结构) · [快捷命令](#快捷命令) · [许可证](#许可证)

## 需求

以下是本项目最初的需求。每一行说明设计如何满足该需求，以及目前验证到了什么程度。

验证等级：
- **Tested（已测试）**：由 PC 测试套件检查（`tests/host`，472 项检查）。
- **Designed（已设计）**：电路或流程已附计算过程写入文档，但尚未制作任何实物。
- **Unconfirmed（未确认）**：列在 [docs/07_unconfirmed.zh-CN.md](docs/07_unconfirmed.zh-CN.md) 中。

### R-SAFE：在电池变得危险之前停止充电

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| SAFE-1 | 在过充、过热或泄气可能引发火灾或爆炸之前切断充电器 | 充电器 “+” 线上串接一个 MOSFET 开关，每 100 ms 由 31 项故障检查控制其断开（[docs/03](docs/03_firmware_guide.zh-CN.md)） | Tested |
| SAFE-2 | 因危险而停止充电时发出报警 | 危险(DANGER) 时蜂鸣器持续鸣响，红色 LED 闪烁故障码。故障(FAULT) 时蜂鸣器每 2 s 响一次。 | Tested |
| SAFE-3 | **用户可以将报警静音，但充电器必须保持停止** | 短按 = 仅静音。充电器保持关闭，直到故障原因消除且用户长按按钮 3 s（或输入 `clear`）。新的故障会重新触发报警。 | Tested |
| SAFE-4 | 停止状态在断电和复位后依然保持 | 危险(DANGER) 锁存状态保存在 flash 中（带 CRC 校验），上电时恢复 | Tested |
| SAFE-5 | 微控制器不能是唯一的保护 | 不依赖 MCU 的硬件切断：70 °C 温控开关（KSD9700）和过压比较器（LM393 + TL431）。如果 MCU 未上电或复位，开关默认断开。 | Designed。KSD9700 未确认（无数据手册）。 |
| SAFE-6 | 检测失效（粘连导通）的开关 | 若开关断开时仍有电流流过，设备会报 `D_SWITCH_STUCK`，报警提示“拔掉充电器” | Tested |
| SAFE-7 | 未知读数一律视为不安全 | NTC 断路或短路、不合理的测量值或缺少校准都会阻止充电 | Tested |
| SAFE-8 | 识别热失控的早期迹象 | 电芯升温比空气快 ≥ 1 °C/min；两个 NTC 之间出现热点；密闭盒内压力上升；充入的 Ah 超过容量的 130 %；24 h 定时器 | 已在模拟器中测试。阈值在真实电芯上未确认。 |

危险检查项及其限值：

| 危险 | 传感器 | 动作 |
|---|---|---|
| 过压 | 分压器 + ADC，加硬件比较器 | 锁存 DANGER |
| 过温（锂电池 60 °C） | 2 × NTC | 锁存 DANGER |
| 温度过高或过低不宜充电（锂电池 0…45 °C） | NTC | 暂停，之后自动恢复 |
| 电池快速升温 | NTC 与 BME280 空气温度对比 | 锁存 DANGER |
| 泄气（压力上升 + 升温） | BME280 气压 | 锁存 DANGER |
| 充入电量过多，充电时间 > 24 h | 电流 × 时间 | 锁存 DANGER |
| 撞击、跌落、倾倒 | MPU-6050（或振动开关） | 锁存 DANGER |
| 盒内进水 | 水浸探头 | 锁存 DANGER |
| 电芯深度放电 | 电压 | 锁存 DANGER；之后只允许小电流预充 |
| 充电器错误（电压过高）、过流 | 分压器、INA180 | FAULT，自动重试 |

### R-LIFE：延长电池寿命

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| LIFE-1 | 不让锂电池长期保持在 100 % | 长寿命模式（DIP 10，默认开启）：锂离子充到 4.10 V/cell 而不是 4.20 V，磷酸铁锂充到 3.45 V/cell。不做涓流充电，并带有重新启动回差。 | Tested |
| LIFE-2 | 不在过热或过冷时充电 | 锂电池在 0…45 °C 以外暂停。0–10 °C 时电流限制为 0.25 C。高于 40 °C 时目标电压降低 0.1 V。 | Tested；数值来自 Panasonic/Samsung 电芯规格书 |
| LIFE-3 | 温和的充电电流 | 锂离子限 0.5 C，磷酸铁锂限 1 C，铅酸限 0.25 C（`set imax`） | Tested |
| LIFE-4 | 正确维护铅酸电池 | 充满后转浮充。温度补偿 −4 mV/°C/cell（AGM、胶体）或 −3 mV/°C/cell（富液），以 20 °C 为基准。电池可能结冰时不充电。 | Tested；数值来自 Yuasa/EnerSys 文档 |
| LIFE-5 | 防止深度放电 | 可选的负载开关在低电压时切断负载，并带回差地重新接通 | Tested（逻辑）；负载开关硬件已设计 |
| LIFE-6 | 显示电池的使用情况 | 统计：循环次数、充入 Ah、满电压时长、高于 40 °C 的时长、放空事件以及最近 8 次故障（`stats`、`log`） | Tested |

### R-BATT：支持多种电池类型和电压

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| BATT-1 | 锂电池（锂离子 / 锂聚合物、磷酸铁锂、LTO） | 化学体系配置 0、1、6 | Tested。LTO 数值未确认（无文档）。 |
| BATT-2 | 铅酸（“酸电池”）：AGM、富液汽车电池、胶体 | 化学体系配置 2、3、4 | Tested。胶体数值未确认。 |
| BATT-3 | 镍氢 / 镍镉 | 配置 5：通过 −ΔV（10 mV/cell）、dT/dt、定时器和 Ah 判断充电结束 | Tested |
| BATT-4 | 其他电池 | 配置 7 “custom”：所有限值都通过串口控制台设置 | Tested |
| BATT-5 | 12 V、24 V 和 72 V（“70+”）系统 | 三个电压等级，使用不同的分压器和 MOSFET 器件：A ≤ 16 V，B ≤ 33 V，C ≤ 100 V | Designed。72 V **铅酸**（最高 94 V）需要一个 150 V 的 MOSFET，目前尚未选定。 |
| BATT-6 | 现场易于选择 | 10 位 DIP 开关：化学体系（1–3）、电芯数（4–9）、长寿命（10） | Tested |

### R-PWR：由充电器或电池供电

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| PWR-1 | 可由任一电源供电 | 二极管“或”（2 × SS110）接入 LM5164 6–100 V 降压转换器得到 5 V，再经 Blue Pill 的 3.3 V 稳压器 | Designed。5 V 相关数值仅为计算。 |
| PWR-2 | 对存放中的电池耗电很小 | 12 V 电池约 2–4 mA（估计）。跳线 JP1 “charger only” 可取消电池供电。 | 未确认；请实测 |
| PWR-3 | 无电时处于安全状态 | 无电时 MOSFET 关断，因此充电器被断开 | Designed |

### R-CHG：与真实充电器安全连接，并且易于使用

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| CHG-1 | 充电器插头处不产生火花 | 插入充电器时开关处于断开状态；开关闭合前先观察充电器 2.5 s | Tested（逻辑） |
| CHG-2 | 拒绝电压过高的充电器 | 若充电器空载电压比电池最大电压高出 15 % 以上，报 FAULT 5 | Tested |
| CHG-3 | 绝不向充电器反向供电 | 仅当充电器电压 ≥ 电池电压的 95 % 时开关才闭合（`protect_charger_ok`） | Tested |
| CHG-4 | 适用于常见充电器 | CC/CV 锂电池充电器、智能铅酸充电器、实验室电源；对需要“看到”电池才工作的充电器可使用 `probe` 设置。太阳能控制器、发电机（交流发电机）和带通信的“智能对话”充电器**不**支持。（[docs/09](docs/09_charger_connection.zh-CN.md) §3） | 经推理；**未测试任何真实充电器** |
| CHG-5 | 清晰的接线规则 | 唯一一条经过分流电阻的 “−” 通路、负载接在电池侧、连接顺序、保险丝靠近电池（[docs/09](docs/09_charger_connection.zh-CN.md) §1） | 已写入文档 |
| CHG-6 | 日常使用无需 PC | 按钮、两个 LED 和蜂鸣器；可打印的盒盖标签；按症状排查故障。首次调试仍需要使用一次 PC（为安全起见必须校准）。 | 已写入文档 |

### R-ENV：户外环境（温度、雨、雪、颠簸）

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| ENV-1 | 在高温和严寒中工作 | 所有有源器件的额定温度为 −40…85 °C 或更宽。不使用纽扣电池、显示屏或电解电容。 | Designed（数据手册中的范围） |
| ENV-2 | 雨、雪和凝露 | IP65/66 浅色外壳，电缆密封接头只装在底部，ePTFE 透气阀，三防漆，硅胶干燥剂，水浸探头，露点警告 | Designed |
| ENV-3 | 颠簸和振动 | 硬件指南中给出电池和电路板的安装规则。由 MPU-6050 检测撞击、跌落和倾斜。 | Designed；阈值未确认 |
| ENV-4 | 天气影响充电 | 环境温度限制和温度补偿（LIFE-2、LIFE-4） | Tested |

### R-PRJ：项目约束

| ID | 需求 | 实现方式 | 验证 |
|---|---|---|---|
| PRJ-1 | STM32F103 或 STM32F429 | 一套代码，两个用 ST HAL 编写的移植层，引脚映射相同 | 两者均可编译。未在硬件上运行。 |
| PRJ-2 | 低预算、少资源 | 使用载板 PCB 时每台零件约 35–45 USD（另加一次性的 5 块板 20–40 USD），使用洞洞板约 28–30 USD。使用 ST HAL 后固件占用 35 KB flash 和 1.4 KB RAM（可装入 64 KB 的 Blue Pill）。纯整数代码，无 RTOS，无 malloc。 | 已测量（编译结果） |
| PRJ-3 | 完全离线 | ST HAL 和 CMSIS 头文件随项目附带（不需要 CubeMX，也不需要下载）。离线工具包脚本一次性下载 Keil pack 和 Python wheel。 | 工具包脚本已测试 |
| PRJ-4 | 丰富的文档和代码讲解 | 9 个章节（约 1,900 行）加带注释的源代码 | 已完成 |
| PRJ-5 | 提供真实文档而非链接 | `docs/datasheets` 中有 22 份原版 PDF（5 份 STM32 手册未包含，请从 st.com 下载），`FACTS.md` 中给出页码引用 | 已完成 |
| PRJ-6 | 说明哪些内容未确认 | [docs/07_unconfirmed.zh-CN.md](docs/07_unconfirmed.zh-CN.md) | 已完成 |

## 所需物品

### 零件（一台设备，等级 A 或 B）

完整清单见 [hardware/bom.csv](hardware/bom.csv)。计算过程见 [docs/04](docs/04_hardware_guide.zh-CN.md)。

| 分组 | 零件 | ≈ USD |
|---|---|---|
| 微控制器 | STM32F103C8T6 “Blue Pill”（或 NUCLEO-F429ZI） | 2.5 |
| 充电开关 | VOM1271 光伏驱动器、2 × IRLZ44N（等级 C：IRL540N）、MMBT3904、散热片 | 4.5 |
| 硬件切断 | KSD9700 70 °C 常闭温控开关、LM393、TL431B | 0.5 |
| 测量 | INA180A2 + 5 mΩ 分流电阻、1 % 分压器、2 × 10 k B3950 防水 NTC 探头、BME280 模块 | 5 |
| 运动检测（可选） | MPU-6050（GY-521）或 SW-18010P 振动开关 | 1.5 / 0.1 |
| 电源 | LM5164 降压转换器（或 LM2596-5.0 模块，等级 A/B）、2 × SS110、JP1 | 3 (1) |
| 接线安全 | 2 个保险丝、TVS 二极管、XT60 或 Anderson 连接器 | 4 |
| 用户界面 | 有源蜂鸣器、红色和绿色 LED、IP67 按钮、10 位 DIP 开关 | 1.5 |
| 外壳 | IP65 盒子、PG7/M12 电缆密封接头、ePTFE 透气阀、硅胶干燥剂、三防漆 | 6 |
| 电路板 | 载板 PCB（5 块中的 1 块）+ Blue Pill 插座、接线端子、JST 连接器、2 个散热片 | 5–8 |
| **每台合计** | | **≈ 35–45** |

一次性费用：5 块 PCB 的订单含运费约 20–40 USD
（估计）。使用洞洞板时每台合计约 28–30 USD。等级 C
（36–72 V）至少再贵 5–15 USD。电池和充电器不计在内。
详情：[docs/04](docs/04_hardware_guide.zh-CN.md) §8。

### 工具

| 工具 | 用途 |
|---|---|
| ST-Link V2（≈ 2.5 USD） | 通过 SWD 烧录和调试 |
| USB-UART 3.3 V 转接器（CH340 / CP2102） | 串口控制台，115200 8N1 |
| 万用表 | 校准（`cal v`、`cal c`、`cal i`），检查充电器电压 |
| 带限流的实验室电源 | **不接真实电池的首次测试** |
| 电烙铁、热缩管、压线钳 | 组装 |
| 示波器（推荐） | 检查降压转换器的纹波 |

### 软件（下载一次后全部可离线使用）

| 软件 | 版本 | 用途 |
|---|---|---|
| Windows + PowerShell 5.1 | | 脚本 |
| Keil MDK（µVision 5，ARM Compiler 6） | MDK 5.x | 构建方式 1 |
| Keil packs：CMSIS、STM32F1xx_DFP、STM32F4xx_DFP | 5.9.0、2.4.1、2.17.1 | 构建方式 1（由 `fetch_offline_kit.ps1` 下载） |
| Python 3 + `ziglang` wheel | 已测试 Python 3.13、ziglang 0.17.1 | PC 测试和构建方式 2 |
| `pypdf`（可选） | 7.x | 搜索数据手册 |
| STM32CubeProgrammer 或 ST-Link utility，ST-Link 驱动 | | 烧录 `.hex` |
| PuTTY 或 Tera Term | | 串口控制台 |

Keil MDK、CubeProgrammer 和 ST-Link 驱动需要登录或填写网页表单，
请自行下载（[docs/06](docs/06_keil_and_offline_build.zh-CN.md) §1）。

### 知识

- 基本的焊接技能和读懂原理图。
- 安全地处理电池：保险丝靠近电池、端子不能短路、
  首次测试使用实验室电源。
- 对于等级 C（36–72 V），约 60 V 以上的直流电有触电危险。只能在
  断电状态下操作。

## 工作条件与限制

| 项目 | 数值 |
|---|---|
| 电池电压 | 1 节电芯到约 100 V（等级 A / B / C） |
| 充电电流 | 由分流电阻和 MOSFET 决定。不加散热片约 4 A；加散热片并使用更小的分流电阻可以更大（[docs/04](docs/04_hardware_guide.zh-CN.md)）。 |
| 电子器件温度 | −40…85 °C（器件额定值）。电池充电限值更严格，见 LIFE-2。 |
| 防护 | 按说明制作时为 IP65/66 |
| 更新速率 | 每 100 ms 进行一次保护检查；每 20 ms 读取一次运动传感器；每 1 s 读取一次空气传感器 |

它**不**做的事情（设计如此）：
- 不测量单节电芯。锂电池组仍然需要自己的 BMS。
- 不控制充电电流。仍然需要一个与电池类型匹配的充电器；
  本设备只负责接通和断开该充电器。
- 未经认证。无论本设备显示什么，都不要让正在充电的电池在无人看管的情况下
  靠近任何可燃物。

## 状态（2026-12-22）

| 部分 | 状态 |
|---|---|
| 保护逻辑 | 已完成；**472 项 PC 测试通过**；安全规则“故障存在时开关绝不导通”在每个模拟步骤都进行了检查 |
| 固件映像 | 可为 STM32F103C8（35 KB flash、1.4 KB RAM）和 STM32F429 编译并链接，移植层使用 ST HAL |
| Keil 工程 | 已生成；器件条目已对照 Keil pack 检查；**尚未在 µVision 中打开** |
| 硬件 | 电路和参数已写入文档；已生成并经机器检查 Altium Designer 15 用的载板 PCB 网表；**尚未布板，尚未制作** |
| 真实硬件测试 | **尚未进行**。见 [docs/07_unconfirmed.zh-CN.md](docs/07_unconfirmed.zh-CN.md) |

## 文件夹结构

| 文件夹 | 内容 |
|---|---|
| `firmware/core` | 可移植的保护引擎、化学体系配置、测量、flash 存储 |
| `firmware/app` | 主循环、串口控制台 |
| `firmware/drivers` | BME280、MPU-6050 |
| `firmware/port` | 用 ST HAL 调用编写的 STM32F103 和 STM32F429 移植层、HAL 配置、启动文件、链接脚本 |
| `firmware/third_party` | CMSIS 和 ST 器件头文件（Apache-2.0）、F1 和 F4 的 ST HAL 驱动（BSD-3-Clause）：[README](firmware/third_party/README.zh-CN.md) |
| `keil` | µVision 工程 + scatter 文件 |
| `tests/host` | 带电池模拟器的 PC 测试 |
| `tests/target` | 交叉编译脚本（zig） |
| `hardware` | 物料清单、引脚映射、**`altium/`：Altium Designer 15 用的载板 PCB 资料包**（网表、板框 DXF、封装、规则、布局指南） |
| `docs` | 10 个章节、`images/`（10 张电路、接线和状态图 + 3 张外观示意图）+ `datasheets/`（22 份原版 PDF，带页码引用的 FACTS.md） |
| `tools` | PCB 生成器（`gen_altium.py`）、图纸生成器（`gen_diagrams.py`、`gen_appearance.py`）、NTC 表生成器、ELF 大小统计工具、Keil 工程生成器、离线工具包下载器 |

## 快捷命令

```
powershell -ExecutionPolicy Bypass -File tests\host\build.ps1        # PC tests
powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1   # firmware .hex for both MCUs
python tools\keil\gen_keil_project.py                                # regenerate the Keil project
python tools\gen_altium.py                                            # regenerate the Altium PCB package
python tools\gen_diagrams.py                                          # regenerate docs\images\*.svg
python tools\gen_appearance.py                                        # regenerate the appearance illustrations
powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1   # once, while online
```

两个 PowerShell 脚本都需要安装了 `ziglang` 包的 Python。如果它不是默认的 Python，
请将 `$env:BG_PYTHON` 设置为该 Python。

## 许可证

项目文件：MIT（如果发布，请添加 LICENSE 文件）。CMSIS 头文件和
ST 启动 / system 文件：Apache-2.0（其许可证文件位于
`firmware/third_party/cmsis`）。ST HAL 驱动：BSD-3-Clause（许可证文件位于
`firmware/third_party/stm32f1xx_hal_driver` 和 `stm32f4xx_hal_driver`）。`docs/datasheets` 中的数据手册归
各自的出版方所有，仅为离线参考而附带。
