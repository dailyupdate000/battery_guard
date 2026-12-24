[English](README.md) | **简体中文**

# 电路图和接线图

所有图纸都是 SVG 文件。它们可以离线在任何网页浏览器、VS Code
（Markdown 预览）以及 GitHub/GitLab 上打开。它们由
`tools/gen_diagrams.py`（01–10）和 `tools/gen_appearance.py`（11–13）生成（标准 Python，无需额外包）：

```
python tools\gen_diagrams.py
python tools\gen_appearance.py
```

数值来自 [../04_hardware_guide.zh-CN.md](../04_hardware_guide.zh-CN.md)、
[../../hardware/bom.csv](../../hardware/bom.csv) 和
[../../hardware/pinmap.csv](../../hardware/pinmap.csv)。如果你在那里修改了某个数值，
也要在脚本中同步修改并重新运行。

| 文件 | 内容 | 说明位置 |
|---|---|---|
| [01_block_diagram.svg](01_block_diagram.svg) | 整个设备：功率通路、保护层、MCU、传感器、输出 | [04](../04_hardware_guide.zh-CN.md) §1 |
| [02_power_supply.svg](02_power_supply.svg) | D1/D2 二极管“或”、JP1、LM5164 5 V 降压转换器及全部器件参数 | [04](../04_hardware_guide.zh-CN.md) §4.2 |
| [03_charger_switch.svg](03_charger_switch.svg) | 背靠背 MOSFET、VOM1271 驱动器、Q3、温控开关 TH1 | [04](../04_hardware_guide.zh-CN.md) §4.5 |
| [04_hw_overvoltage.svg](04_hw_overvoltage.svg) | LM393 + TL431 硬件过压切断、电阻表 | [04](../04_hardware_guide.zh-CN.md) §4.6 |
| [05_measurement.svg](05_measurement.svg) | 分压器、分流电阻 + INA180、NTC 输入、水浸探头 | [04](../04_hardware_guide.zh-CN.md) §4.3, 4.4, 4.7, 4.9 |
| [06_ui_circuits.svg](06_ui_circuits.svg) | 蜂鸣器驱动、LED、按钮、振动开关、DIP 开关、I2C 模块 | [04](../04_hardware_guide.zh-CN.md) §4.8, 4.10 |
| [07_bluepill_wiring.svg](07_bluepill_wiring.svg) | Blue Pill 的每个引脚及其去向 | [04](../04_hardware_guide.zh-CN.md) §5 |
| [08_installation_wiring.svg](08_installation_wiring.svg) | 充电器 → guardian → 电池、负载、传感器线缆、连接顺序、接线错误 | [09](../09_charger_connection.zh-CN.md) §1 |
| [09_enclosure_layout.svg](09_enclosure_layout.svg) | 针对雨、雪和颠簸的外壳布局 | [04](../04_hardware_guide.zh-CN.md) §6 |
| [10_state_machine.svg](10_state_machine.svg) | 充电状态机：STOPPED、IDLE、CHARGING、DONE、FLOAT，以及每一个状态转换 | [03](../03_firmware_guide.zh-CN.md) §4.3 |
| [11_device_closed.svg](11_device_closed.svg) | 预期外观，关闭的外壳：面板标签、指示灯、按钮、电缆密封接头、透气阀（**示意图，非照片**） | [01](../01_overview_and_safety.zh-CN.md) |
| [12_device_open.svg](12_device_open.svg) | 预期外观，取下盖板：载板 PCB、导线、BME280、硅胶干燥剂、进水探头（**示意图**） | [04](../04_hardware_guide.zh-CN.md) §6 |
| [13_pcb_top.svg](13_pcb_top.svg) | 装配好的载板 PCB 俯视图，按比例（**示意图**） | [../../hardware/altium/README.zh-CN.md](../../hardware/altium/README.zh-CN.md) §6 |
| [14_concept_overview.jpg](14_concept_overview.jpg) | 来自 `battery_guard_pictures.zip` 的概念总览图（**艺术示意图；图中的显示屏、按键面板和继电器在实际设计中并不存在**） | [../../README.zh-CN.md](../../README.zh-CN.md) |

这些是第 04 章电路的说明性图纸，不是经过检查的
PCB 原理图（[07](../07_unconfirmed.zh-CN.md) B20）。Blue Pill 图片展示的是
常见的排针顺序；请始终以你板子上印的标注为准。
