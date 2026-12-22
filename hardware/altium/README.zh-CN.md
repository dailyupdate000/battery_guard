[English](README.md) | **简体中文**

# 在 Altium Designer 15 中绘制 Battery Guardian 载板 PCB

本文件夹用于在 **Altium Designer 15**（AD15.0 / 15.1）中完成 Battery Guardian PCB（rev 0.1）的布局。

这块板是 **Blue Pill 的载板**：STM32F103C8 模块插在两个 1 × 20 插座上。载板承载
[../../docs/04_hardware_guide.zh-CN.md](../../docs/04_hardware_guide.zh-CN.md) 中的其余全部电路：
- 充电开关、分流电阻和电流传感器；
- 5 V 电源；
- 硬件过压切断；
- 分压器；
- 全部连接器。

之所以选择载板方案，而不是把 STM32 芯片直接放在板上，有两个原因。一是可以沿用便宜且经过验证的 Blue Pill（通过其 SWD 排针编程，无需 USB）。二是让这块板容易手工焊接：没有 LQFP，只有 0805 及更大的元件。

这里的文件都没有在真正的 AD15 中打开过，也没有做过实物板。
**每次导入都必须先在副本上进行**，并在执行前阅读 ECO 列表。

| 文件 | 说明 |
|---|---|
| `BatteryGuardian.NET` | 网表，Protel 格式：85 个元件（72 个装配，13 个可选；NT1/NT2 为纯铜网络短接(Net Tie)），66 个网络 |
| `BatteryGuardian_board.dxf` | 板框 100 × 80 mm（圆角 R 3 mm），4 × M3 孔，布局指引，注释。AutoCAD R12 DXF，单位 mm。 |
| `placement_guide.svg` | 同一布局指引的图片（顶视图） |
| `footprints.csv` | 26 个封装名称、每个封装必须具有的焊盘，以及在 AD15 中如何制作 |
| `pin_map.csv` | 生成器中使用的引脚**名称** → 焊盘**编号**，每项都注明来源（数据手册页码，或 UNCONFIRMED） |
| `net_classes.csv` | 每个网络所属的网络类：POWER、HV_SENSE、DEFAULT |
| `bom_altium.csv` | 含构建等级 A / B / C 取值变体以及装配 / 可选列的 BOM |
| `report.txt` | 生成器检查了哪些内容 |

所有文件都由 `tools/gen_altium.py` 生成。该脚本是元件、取值和连接关系的唯一权威来源。只需标准库即可离线重新生成：

```
python tools\gen_altium.py
```

出现以下情况时，生成器会报错并停止：
- 某个节点引用了其封装上不存在的焊盘；
- 某个焊盘同时属于两个网络；
- 任何元件的某个焊盘既没有连接，也没有被列为有意悬空；
- 固件使用的 27 个 MCU 引脚中有一个没有连接；
- 26 条电路规则中有一条被违反（例如 INA180 的 IN+ 接在分流电阻错误的一侧，或 LM393 输入接反）。

每一类错误都曾被故意制造过，并且每一类都被检测出来了。

---

## 1. 你得到什么，以及还需要自己做什么

AD15 的 `.SchDoc` 和 `.PcbDoc` 格式无法由脚本安全地写出。因此，本资料包提供 Altium **能够**导入的内容，其余部分由本指南说明：

| 项目 | 如何进入 AD15 |
|---|---|
| 元件和连接 | `BatteryGuardian.NET` → Show Differences → ECO（第 3 步） |
| 板形、孔、布局指引 | `BatteryGuardian_board.dxf` → File » Import（第 2 步） |
| 封装 | **由你自己**在 PcbLib 中制作（第 3.1 步）：大多数用 IPC Compliant Footprint Wizard，连接器和 Blue Pill 插座手工制作 |
| 网络类、规则、叠层 | 按第 4–5 步中的表格手工输入 |
| 原理图 | 不生成。参考图纸见 [../../docs/images/](../../docs/images/README.zh-CN.md)（框图、电源、充电开关、过压、测量、用户界面、Blue Pill 接线）。由网表驱动的 PCB 不需要原理图也能工作。如果你想要 Altium 原理图，请根据这些图纸和 `tools/gen_altium.py` 自行绘制，然后用 Design » Update PCB Document 代替第 3 步。 |

---

## 2. 从 DXF 导入板形

参见 AD15.1 帮助页面 *Defining the Board Shape*。

1. File » New » Project » **PCB Project**，保存为
   `BatteryGuardian.PrjPcb`。添加一个新的 PCB（`BatteryGuardian.PcbDoc`）和一个新的 PCB 库（`BatteryGuardian.PcbLib`）。
2. 在 PcbDoc 中：Design » Board Options → 单位设为 **metric**。
3. File » Import，文件类型选 **AutoCAD (*.DXF, *.DWG)**，打开
   `BatteryGuardian_board.dxf`。比例：**1 AutoCAD unit = 1 mm**。层映射：

   | DXF 层 | PCB 层 |
   |---|---|
   | `BOARD_OUTLINE` | Mechanical 1 |
   | `MOUNTING_HOLES` | Mechanical 2（作为第 3.4 步的参考） |
   | `PLACE_GUIDE` | Mechanical 13 |
   | `NOTES` | Mechanical 16（或 Not Imported） |
   | `0` | Not Imported |

   DXF 原点位于**板的左下角**，Y 轴向上，顶视图。把 PCB 原点设在该处（Edit » Origin » Set）。
4. Edit » Select » All on Layer（Mechanical 1），然后 **Design » Board Shape »
   Define from selected objects**。板框由 4 条直线和 4 段圆角弧组成，它们的端点精确相接（生成器会检查这一点）。

---

## 3. 从网表导入元件和连接

### 3.1 先做封装

当封装名称不在可用库中，或封装上不存在某个焊盘时，ECO 会失败（AD15.1 帮助，*Keeping the Schematics &
PCB Synchronized*）。因此在导入之前，要在 `BatteryGuardian.PcbLib` 中制作 `footprints.csv` 里的每一个封装，**名称必须完全一致**，**焊盘必须与列表完全一致**。

- **IPC Compliant Footprint Wizard**（PCB Library 编辑器的 Tools 菜单）用于 CHIP 电阻和电容、SMA、SMB、SOD123、SOIC8、SOT23（3 脚和 5 脚）、SO-8 PowerPAD 以及 DIP 开关。使用
  [../../docs/datasheets/](../../docs/datasheets/) 中数据手册给出的本体尺寸，然后把生成结果重命名为 CSV 中的名称。
- **二极管使用焊盘名 `K` 和 `A`**，而不是 1 和 2，这样极性就不会弄混。把它们填为焊盘的 *Designator*（D1、D2、D3、D4、TVS1）。在丝印上把阴极环标在 `K` 一侧。
- **LM5164（`SO8_PP`）**：焊盘 1–8，外加裸露焊盘作为焊盘 **9**，连接到 GND，并打散热过孔。使用 LM5164 数据手册中的焊盘图形。
- **手工制作**：
  - `TB2_7.62`：功率接线端子；选择额定电流 ≥ 1.25 × 你的充电电流的型号。
  - `JST_XH_2/4/8`。
  - `HDR1X2`、`HDR1X3`、`HDR1X8_F`。
  - `TO220_V`：立式，钻孔 1.2 mm，留出卡扣式散热片的空间。
  - `SOP4_VOM`：根据 VOM1271 的封装图制作。
  - `IND_PWR`：根据你所购电感的图纸制作。
  - `SW_VIB`。
  - `BLUEPILL_SKT`（见 3.2）。

### 3.2 Blue Pill 插座（下单前务必阅读）

`BLUEPILL_SKT` 由两条 1 × 20 排母组成，间距 2.54 mm。

| 焊盘 | 排母 | 按顺序排列的引脚名（与 Blue Pill 上的印字一致） |
|---|---|---|
| 1–20 | 第一条长排母 | VB, C13, C14, C15, A0, A1, A2, A3, A4, A5, A6, A7, B0, B1, B10, B11, R, 3.3, G, G |
| 21–40 | 第二条长排母 | 3.3, G, 5V, B9, B8, B7, B6, B5, B4, B3, A15, A12, A11, A10, A9, A8, B15, B14, B13, B12 |

- 每条排母上引脚名的顺序取自 stm32-base.org 页面
  "STM32F103C8T6 Blue Pill"。该页面给出了排针列表，但没有说明哪一端是哪一端。
- 两条排母的方向**相同**：在封装中，焊盘 k 正对焊盘 20 + k。因此在远离 USB 的一端，**焊盘 1（VB）正对焊盘 21（3.3）**；在 USB 一端，**焊盘 20（G）正对焊盘 40（B12）**。（这依据一份已发布的引脚表：位置 1 为 VBAT / 3.3 V，位置 20 为 GND / PB12；本指南早先的版本把两行镜像弄反了。）
- **行距 15.24 mm（600 mil）**：即面包板宽度的 Blue Pill。
  mikrocontroller.net 描述了 600 mil 和 1300 mil 两种板宽；600 mil 换算即为 15.24 mm。
- **下单前，务必用卡尺在你自己的板子上核对这两点。**把模块放在纸上并标出引脚：VB 必须正对 3.3（第二条排母），B12 必须正对 G。
- 让 Blue Pill 的 **USB 端空出来**（或悬出板外）。它的 5 V 引脚直接连到 USB VBUS，因此**绝不要给插在本板上的 Blue Pill 插 USB**：USB 电源会和 LM5164 互相顶牛。请通过其 SWD 排针编程。

### 3.3 导入网表

AD15.1 帮助，*Keeping the Schematics & PCB Synchronized*（Advanced Mode 允许你 "compare any document to any document ... a netlist to a PCB"〔将任意文档与任意文档比较……网表与 PCB〕）。

1. 把 `BatteryGuardian.NET` 复制到工程旁边并添加进工程（右键单击工程 » Add Existing to Project）。
2. Project » **Show Differences**，勾选 **Advanced Mode**，一侧选
   `BatteryGuardian.NET`，另一侧选 `BatteryGuardian.PcbDoc`。
3. 在差异列表中右键单击 » **Update All**，方向朝向 PCB 文档。
4. **Create Engineering Change Order** → **Validate Changes**。每一行都必须是绿色对勾：
   - "Add component" 上出现红叉 = 缺少该封装名称；
   - "Add pin to net" 上出现红叉 = 封装上缺少该焊盘编号。
5. **Execute Changes。**元件连同飞线会出现在板子旁边。

网表文件遵循 Altium 示例脚本 `ScripterProtelNetlist.pas`（Protel 1 格式）：
- 元件块 `[` 位号 / 封装 / 注释 / 3 个空行 `]`；
- 网络块 `(` 名称 / `REF-PAD` 行 `)`。

如果你的 AD15 在 Show Differences 中不接受 `.NET`，备用办法是绘制原理图（第 1 节）。

**不装配的可选元件**（`bom_altium.csv`，*Fitted* 列）同样在网表里，所以铜皮是存在的：
- J3、U7、Q5–Q7、R25–R29，用于负载开关；
- SW1，振动开关；
- R19 和 R20，I2C 上拉电阻。

除非需要，否则不要焊这些元件。

### 3.4 安装孔

这 4 个孔不在网表中。在 Mechanical 2 的圆圈上，于 (4, 4)、(96, 4)、(4, 76) 和
(96, 76) mm 处放置 4 个焊盘（孔径 3.2 mm，圆形 6.0 mm，金属化），并把它们分配到网络 GND。

---

## 4. 网络类

Design » Classes，或在 PCB 面板中选中网络后使用 Design »
Netlist » Create NetClass from Selected Nets（AD15.1 帮助 *NetClasses*）。成员列在 `net_classes.csv` 中。

| 类 | 网络 | 原因 |
|---|---|---|
| POWER | CHG_P, CHG_N, SRC, BAT_P, BAT_N, LOAD_P, LD_SRC, GND, VIN, BAT_JP, SW_NODE, +5V, AUX_5V, +3V3 | 充电电流和电源轨 |
| HV_SENSE | OV_MID, VB_MID, VC_MID（高压分压器的中点） | 构建等级 C 下最高 100 V |
| DEFAULT | 其余全部 | 信号 |

---

## 5. 叠层、规则和走线宽度

**叠层**（Design » Layer Stack Manager）：
- 2 层，1.6 mm FR-4；
- 充电电流大于约 6 A 时用 **2 oz（70 µm）铜厚**，否则用 1 oz；
- 两面都有阻焊。

**规则**（Design » Rules；用诸如 `InNetClass('POWER')` 的查询限定范围；AD15.1 帮助 *Defining, Scoping & Managing PCB Design
Rules*）：

| 规则 | 范围 | 值 |
|---|---|---|
| Clearance | All | 0.20 mm |
| Clearance | CHG_P / BAT_P / SRC / LOAD_P / HV_SENSE 与其他所有对象之间 | 构建等级 C（最高 100 V）用 **0.6 mm**；构建等级 A 和 B 用 0.3 mm 即可。0.6 mm 这个数字是我记忆中 IPC-2221 外层无涂覆、31–150 V 的值 **[未确认 UNCONFIRMED：IPC-2221 不在资料文件夹中]**。 |
| Width | All | 最小 0.20 mm，推荐 0.25 mm |
| Width | `InNetClass('POWER')` | 推荐 1.0 mm。**充电路径是铺铜，不是走线：**见下表。 |
| Routing Via Style | All | 孔径 0.4 mm / 直径 0.8 mm |
| Polygon Connect Style | GND | 热焊盘（relief），4 根 0.5 mm 辐条。J1、J2、RS1 和 TO-220 的漏极：**直接连接（direct connect）**。 |

**充电路径的铜宽**（J1 → Q1 → Q2 → J2 以及"−"路径
J1.2 → RS1 → J2.2）。IPC-2221 外层公式
I = 0.048 · ΔT^0.44 · A^0.725（A 单位为 mil²）；（本人计算）：

| 充电电流 | 1 oz，ΔT 20 °C | 2 oz，ΔT 20 °C | 2 oz，ΔT 10 °C |
|---|---|---|---|
| 3 A | 0.9 mm | 0.4 mm | 0.7 mm |
| 6 A | 2.3 mm | 1.2 mm | 1.8 mm |
| 10 A | 4.7 mm | 2.4 mm | 3.6 mm |
| 13 A | 6.8 mm | 3.4 mm | 5.2 mm |

夏天外壳内可能已经达到 50 °C，所以请采用 ΔT 10 °C 那一列。把该路径同时布在**两层**上，并每隔几毫米打一排过孔。

---

## 6. 本板的布局规则

![布局指引](placement_guide.svg)

![装配好的电路板预期外观（示意图）](../../docs/images/13_pcb_top.svg)

*装配好的电路板示意图，按这些区域和真实封装尺寸按比例绘制。它不是照片，也不是布线后的版图。*

布局指引位于 Mechanical 13：
- 功率路径沿上边缘；
- 分流电阻和 INA180 在左上；
- LM5164 在左侧中部；
- Blue Pill 在右下；
- 比较器和分压器在左下；
- 连接器沿下边缘（电缆密封接头位于盒子底部：[../../docs/images/09_enclosure_layout.svg](../../docs/images/09_enclosure_layout.svg)）。

1. **充电路径短而宽**：J1 → Q1 → Q2 → J2 排成一条直线。
   Q1 和 Q2 并排放置，卡扣式散热片位于上边缘。
2. **分流电阻采用开尔文（Kelvin）检测。**把 U4 的 IN+（网络 ISNS_P）和 IN−
   （CHG_N）从 **RS1 焊盘的内侧边缘**引出两条细走线，并排走到 U4。不要让它们与充电电流共用铜皮。
   - ISNS_P 是独立的网络。它只通过网络短接(Net Tie) **NT2** 与电池负极铜皮（BAT_N）相连，NT2 紧贴 RS1 焊盘 2 放置。
   - 在 PCB 库中把 NT1 和 NT2 的 Component Type 设为 **Net Tie (No BOM)**，这样 DRC 才会接受两个网络在该处相接。
3. **唯一的 GND 星形接地点在 RS1 焊盘 2。**充电电流沿 J1.2 → RS1 → J2.2 在它自己的网络 **BAT_N** 上流动（负载的 J3.2 也是如此）。信号 GND 铺铜只通过 RS1 焊盘 2 处的网络短接(Net Tie) **NT1** 与 BAT_N 相连，因此大电流永远不会流过信号地。
4. **LM5164 环路**：C1 和 C2 紧靠 VIN 和 GND（引脚 2 和 1），L1、C3 和 C4 靠近放置。SW 节点要小，并远离分压器、NTC 和水浸输入以及 INA180。在裸露焊盘（焊盘 9）下打散热过孔。
5. **高压分压器** R10A/B、R12A/B、R14A/B：1206 元件排成一条直线，高压端朝向功率路径。100 nF 电容 C5–C10 放在 Blue Pill 插座的引脚（PA0–PA5）旁，而不是放在分压器旁。
6. **栅极驱动**：U3 紧邻 Q1/Q2。R8 和 R7 放在栅极处，SRC 走线从相连的源极直接走到 U3 引脚 3。VOM1271 的输出是浮地的：其走线要短。
7. **Q3、R5、R6 和 LM393 输出**彼此靠近。J5（温控开关）位于 U3 的 LED 回路中：J5 的走线要远离功率路径。
8. **MPU-6050 排针 J10**：放在板子中间结实的部位，不要放在自由的板边。还要用支柱和螺钉固定模块，使其感测的是盒子，而不是振动的电路板。
9. **BME280（J9）**：通过线缆引出，远离 MOSFET 散热片
   （[../../docs/04_hardware_guide.zh-CN.md](../../docs/04_hardware_guide.zh-CN.md) §4.8）。
10. **构建等级 C 的爬电距离**：CHG_P / BAT_P 与低压电路之间，不得有其他铜皮比电气间隙规则更近。必要时开铣槽。
11. **丝印**：
    - 构建等级（A / B / C）和所装配的电阻值；
    - J1、J2 和 J3 处的"+"和"−"；
    - 每个连接器的引脚 1；
    - "NO USB ON BLUE PILL"；
    - DIP 开关功能（1–3 化学体系，4–9 电芯数，10 长寿命模式）。
12. 在 Mechanical 15 上标出**三防漆禁涂区**：J 系列连接器、DIP 开关、Blue Pill 插座、JP1 和 SWD 排针。

---

## 7. 各构建等级的取值

其他所有取值对每个构建等级都相同。

| 元件 | 构建等级 A（≤ 16 V） | 构建等级 B（≤ 33 V，BOM 默认） | 构建等级 C（≤ 100 V） |
|---|---|---|---|
| R12A, R14A | 100 k | 100 k | 165 k |
| R12B, R14B | 0 R | 0 R | 165 k |
| R13, R15 | 22 k | 10 k | 10 k |
| R10A + R10B (R_a) | 取自 docs/04 §4.6 中的表格，+ 0 R | 118 k + 0 R（24 V AGM） | 169 k + 169 k（20S 锂离子） |
| TVS1 | SMBJ18A | SMBJ33A | SMBJ100A（见下方警告） |
| Q1, Q2 (Q5, Q6) | IRLZ44N | IRLZ44N | IRL540N（最高 84 V；72 V 铅酸需要 150 V MOSFET，尚未选型） |
| 固件 `set vdiv` | 5.545 | 11.0 | 34.0 |

**构建等级 C 警告。**SMBJ100A 会把浪涌钳位在约 160 V，但 LM5164 和 IRL540N 的额定值是 100 V。因此在本板上，构建等级 C 对浪涌**不能在额定值范围内得到保护**。在 36–72 V 电池组上使用之前，必须加一个 150 V 前端（MOSFET 和降压转换器的额定值都要高于钳位电压）**[未确认 UNCONFIRMED：尚未设计；docs/07 B27]**。在构建等级 B 中，SMBJ33A（钳位约 53 V）能让 55 V 的 IRLZ44N 保持在额定值内；早先用的 SMBJ36A（约 58 V）则做不到。

**低于约 7 V 的电池**（1–2S 锂离子、1–2S 磷酸铁锂、6 V 铅酸、4–5 节镍氢电芯）无法驱动 LM5164：它至少需要 6 V 输入（LM5164 数据手册，FACTS §11），再加上二极管压降。
- 对于这些电池，请用 5 V 适配器从 **J11（AUX 5 V）**为板子供电。D4 把它以"或"方式接入 +5V。
- 如果所用 Blue Pill 的稳压器需要更大压差（有些用 AMS1117），请检查在 5 V − 0.4 V 时 3.3 V 是否仍然正确
  **[未确认 UNCONFIRMED：不同 Blue Pill 板的稳压器型号不同]**。
- 在这种模式下，低压负载切断只在适配器通电时有效。
- 此时 LM393 的供电约为 4.5 V，因此其输入范围上限接近 2.495 V 基准。请在台架上测试这种模式下的硬件过压跳闸（docs/07 B28）。
- 当 AUX 通电而没有充电器或电池时，+5V 会经 L1 和 LM5164 高边的体二极管反灌，使 VIN 处于约 4 V。这低于 LM5164 的启动电压，只会增加待机电流。

---

## 8. 裸板首次上电（装上 Blue Pill 之前）

1. **台式电源**设为 12 V、限流 100 mA，接在 J2（电池侧）；J1 断开；JP1 插上。
   - +5V 读数必须为 4.9–5.1 V。
   - 电源电流必须低于 10 mA。
2. +3V3 由 Blue Pill 产生，所以没有 Blue Pill 时它是**不存在的**。改为检查插座：焊盘 23 上为 5V，焊盘 19、20 和 22 上为 GND。
3. **硬件过压**：缓慢升高电源电压。在你的 R_a 所对应的跳闸电压处（docs/04 §4.6），U5 引脚 1 必须变为低电平。
4. **开关驱动**：仍不插 Blue Pill，用第二路电源向 +3V3 网络提供 3.3 V，并通过 1 k 电阻向 PB12（插座焊盘 40）提供 3.3 V。
   - Q1/Q2 的栅源电压必须上升到约 8 V。
   - J5 断开（温控开关断开）时，它必须保持在 0 V。
5. 装上 Blue Pill，烧录固件（[../../docs/06_keil_and_offline_build.zh-CN.md](../../docs/06_keil_and_offline_build.zh-CN.md)），
   然后按照
   [../../docs/05_user_manual.zh-CN.md](../../docs/05_user_manual.zh-CN.md) §4 进行调试投运。

---

## 9. 本板尚未确认的事项

这些事项也以 B21–B28 列在 [../../docs/07_unconfirmed.zh-CN.md](../../docs/07_unconfirmed.zh-CN.md) 中。

- 从未在 AD15 中打开过，从未生产过，从未测试过。
- Blue Pill 插座：哪一端是引脚 1，以及 15.24 mm 的行距（3.2）。
- TO-220 引脚顺序 1 G、2 D、3 S：这是 IR/Infineon 的标准顺序。资料文件夹中的 IRLZ44N 数据手册给引脚编了 1–3 号，但没有标明名称。MMBT3904 SOT-23 为 1 B、2 E、3 C：资料文件夹中没有其数据手册。请在你购买的元件上核对这两项。
- L1 的型号、接线端子的额定值、SW-18010P 的封装：资料文件夹中没有图纸。
- 构建等级 C 的 IPC-2221 电气间隙值（凭记忆）。
- 使用需要更大压差的 Blue Pill 稳压器时的 AUX 5 V 模式，以及该模式下比较器的裕量（B28）。
- 构建等级 C 的浪涌额定值：需要 150 V 前端（B27）。
- 复位后最初几毫秒内，直到固件关闭 JTAG 之前（hal_stm32f1.c），PB3 是 JTAG TDO。当 DIP 开关 3 为 ON 时，它会短暂地向开关的对地短路输出电流。通常无害；串联一个 1 kΩ 电阻即可消除。
- 没有 R19/R20 时，I2C 总线依赖模块自带的上拉电阻。

---

## 10. 资料来源

| 内容 | 出处 |
|---|---|
| AD15 菜单命令（Show Differences / Advanced Mode、ECO、DXF 导入、Board Shape from selected objects、网络类、规则、IPC Compliant Footprint Wizard） | AD15.1 帮助：*Keeping the Schematics & PCB Synchronized*、*Defining the Board Shape*、*Import from AutoCAD*、*NetClasses*、*Defining, Scoping & Managing PCB Design Rules*、*IPC Compliant Footprint Wizard*。Altium "Altium Designer 15.1 Documentation"，Legacy Documentation（未复制到此处：Altium 版权所有）。Audio Buddy 板也使用了相同的步骤。 |
| Protel 网表格式 | Altium 示例脚本 `ScripterProtelNetlist.pas`（AD 示例） |
| 引脚编号 | `pin_map.csv`：LM5164 SNVSAU4D p.3；LM393 SLCS005AH p.3；INA180 SBOS741H p.4（Pinout A）；TL431 SLVS543S p.4（DBZ）；VOM1271 rev 1.9 p.1 引脚图；全部位于 [../../docs/datasheets/](../../docs/datasheets/) |
| Blue Pill 排针 | stm32-base.org，板卡页面 "STM32F103C8T6 Blue Pill"；mikrocontroller.net，文章 "STM32F103C8T6 Boards"（600 mil 宽度） |
| 电路和取值 | [../../docs/04_hardware_guide.zh-CN.md](../../docs/04_hardware_guide.zh-CN.md)、[../bom.csv](../bom.csv)、[../pinmap.csv](../pinmap.csv) |
