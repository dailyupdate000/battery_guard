**English** | [简体中文](01_overview_and_safety.zh-CN.md)

# 01 — Overview and safety

## What Battery Guardian is

![Expected appearance of the finished device (illustration)](images/11_device_closed.svg)

*Illustration of the expected finished device, drawn from the design. It is not a photo: no unit has been built yet.*

A small, low-cost box (≈ 35–45 USD of parts on the carrier PCB, ≈ 30 USD on perfboard) that sits **between a battery
charger and a battery**. Every 100 ms it measures:
- the battery voltage and charge current;
- the battery temperature (2 probes);
- the air temperature, humidity and pressure in the box;
- water in the box;
- impacts, falls and tilt.

It switches the charger **off** when charging becomes dangerous, sounds an
alarm, and stops the charge early to make the battery last longer.

It works with:
- Li-ion;
- LiFePO4;
- lead-acid (AGM, flooded, gel);
- NiMH/NiCd;
- (unverified) LTO;
- a custom profile.

Batteries from 1 cell up to about 100 V are covered (12 V, 24 V, 36/48/72 V).
Everything works offline. No app, cloud or internet is needed to build, set
up or use it.

## What it is not

- **Not a charger.** It only switches an existing charger on and off. The
  charger must suit the battery (CC/CV for lithium, a 3-stage charger for
  lead-acid).
- **Not a BMS.** It sees the whole pack, not each cell. Every multi-cell
  lithium pack must keep its own BMS. Battery Guardian is an *additional*
  protection layer (chapter 04, section 2).
- **Not certified.** It has not been tested to any safety standard. It is a
  self-built project; see [07_unconfirmed.md](07_unconfirmed.md).

## Safety rules for builders and users

1. Build and test with a current-limited bench power supply first, never
   with a big battery.
2. Fuse every battery connection, at the battery.
3. Above 60 V DC (class C) the voltage is dangerous to touch. Use insulated
   tools and an enclosed build, and work with one hand.
4. Charge lead-acid batteries only with ventilation: hydrogen can explode.
5. Charge lithium batteries on a non-flammable surface, away from exits and
   from things that can burn.
6. A battery that is swollen, hot, smoking, hissing or smelling sweet or
   chemical is dangerous. Keep away, ventilate, and call the fire service if
   it smokes. Do not put water on a burning lithium pack in a closed room.
7. Never ignore a DANGER alarm (continuous beeping). Muting it does not make
   the battery safe.

## How the documentation is organised

| Chapter | For |
|---|---|
| [02 Battery science](02_battery_science.md) | why batteries fail; every limit with its source document |
| [03 Firmware guide](03_firmware_guide.md) | how the code works; how to change it |
| [04 Hardware guide](04_hardware_guide.md) | circuit, values, weather-proofing, budget |
| [05 User manual](05_user_manual.md) | DIP switch, LEDs, button, commissioning, console, fault codes |
| [06 Building offline](06_keil_and_offline_build.md) | Keil, zig build, flashing, tests, debugging |
| [07 Unconfirmed](07_unconfirmed.md) | everything not yet proven |
| [09 Charger connection](09_charger_connection.md) | where it goes, wiring mistakes, which chargers work, ease of use, lid label, troubleshooting |
| [08 Roadmap](08_roadmap.md) | possible next steps |
| [10 Functions explained](10_functions_explained.md) | every function: what it does, why it works, its numbers with sources, its code and its tests |
| [datasheets/](datasheets/) | 22 original PDF documents (STM32 manuals: download from st.com) + FACTS.md (values with page numbers) |
