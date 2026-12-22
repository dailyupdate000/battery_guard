**English** | [简体中文](08_roadmap.zh-CN.md)

# 08 — Possible next steps

These are in order of benefit for safety and battery life.

1. **Build one prototype (class B, 12 V AGM) and work through
   [07_unconfirmed.md](07_unconfirmed.md)** section B, then section C.
2. **Low-power mode.** When no charger is present: STOP mode, a 1 s RTC
   wake-up, a measurement, then sleep again. Target < 100 µA. This makes
   battery-powered monitoring of small batteries practical.
3. **Heater output.** One spare MOSFET drives a heater pad (powered by the
   charger only), so that lithium packs can be charged in snow: heat to
   above 5 °C, then charge.
4. **Bidirectional current.** INA181 with a mid-supply reference: count
   discharge Ah as well, and estimate state of charge and state of health.
5. **Per-cell voltages for 2–4S packs.** Use a differential divider per cell
   tap, or a BMS front-end IC; then imbalance can be detected.
6. **PCB.** Done as a starting point: a carrier PCB for Altium Designer 15
   (netlist, outline, footprint list, rules, layout guide) in
   [../hardware/altium/](../hardware/altium/README.md). Next: lay it out,
   order 5 boards, and work through its first power-up test (§8 there).
7. **Small OLED (SSD1306)**, to show the state and fault text without a PC.
8. **VREFINT correction.** Measure the internal reference every second, so
   that drift of the 3.3 V regulator (the ADC reference on the Blue Pill)
   with temperature is cancelled.
9. **Solar version.** Put the switch between the panel and the solar charge
   controller, never between the controller and the battery, and measure
   the battery current with a separate shunt
   ([09_charger_connection.md](09_charger_connection.md) §3).
10. **Easier commissioning.** A button-only "accept and calibrate" sequence,
    using a known reference voltage, so that no PC is needed.
