# Differences between the Xtreme code (backup) and the HRE

References: [backup/xtreme/esphome/IntergasXtremeMonitor.h](../backup/xtreme/esphome/IntergasXtremeMonitor.h),
[backup/xtreme/esphome/IntergasXtremeMonitor.cpp](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp),
[backup/xtreme/esphome/intergas-xtreme-monitor.yaml](../backup/xtreme/esphome/intergas-xtreme-monitor.yaml) and
[protocol.md](./protocol.md). The Xtreme code follows the protocol of **IDS X Range 1.05**:
XOR checksum, `H0`–`H7`, `E0`, `D2`, `REW`, `V0`–`V?`, `G`/`Z`/`Q`.

<!-- toc -->
**Contents**

- [1. Transport](#1-transport)
- [2. Commands](#2-commands)
- [3. Status decoding `S?` (CPP:718-782)](#3-status-decoding-s-cpp718-782)
- [4. Fault texts (CPP:1015-1044)](#4-fault-texts-cpp1015-1044)
- [5. Parameters and write actions](#5-parameters-and-write-actions)
- [6. Setting ranges in Home Assistant (YAML)](#6-setting-ranges-in-home-assistant-yaml)
- [7. Xtreme-only entities that do not apply to the HRE](#7-xtreme-only-entities-that-do-not-apply-to-the-hre)
- [8. Reuse](#8-reuse)
<!-- tocstop -->

## 1. Transport

| Aspect | Xtreme code | HRE | Consequence on an HRE |
|---|---|---|---|
| Checksum on request | `crc_needed = true` for almost all commands ([H:177-214](../backup/xtreme/esphome/IntergasXtremeMonitor.h#L177)); `add_command_crc` appends an XOR byte | none | After `S?\r` an extra byte 0x61 (`a`) follows; effect unknown |
| Checksum on reply | `verify_crc` treats the last byte as XOR ([CPP:455](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L455)) | none; 32 data bytes | A valid HRE reply is almost always rejected as "CRC error"; nothing is published (**derived**: probability ≈ 255/256 per reply) |
| Reply length | accepts ≥ 32 bytes and reads everything that is there ([CPP:438-452](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L438)) | exactly 32; at 33 drop the first byte | Leftover bytes of a previous reply get parsed along |
| Flush buffer before a request | no | IDS: yes | See above |

## 2. Commands

| Xtreme code | On the HRE |
|---|---|
| `REV` (without checksum) | Exists; same layout (hardware release, `Vx.xx`, ROM checksums) |
| `REW` | Does not exist in IDS for the HRE (DSP version, X range only) |
| `B?\r` | Exists (info block); production code bytes 25–31 |
| `H0\r`–`H7\r` | HRE uses `HN\r`; `Hx` unknown on the HRE |
| `S?\r` | Exists; different temperature layout (§3) |
| `S2\r` | Exists; **same layout** as the Xtreme decoder |
| `D2\r` | Does not exist on the HRE (Tweakers, RichieB: "D2 is only in the ICX version") |
| `E0\r`, `G1\r`, `B1\r` | HRE: `EN\r`; `G`/`B1` X range only |
| `V0\r`–`V?\r` (16 blocks) | HRE: only `V?\r` (0–31) and `V1\r` (32–63, IC3) |
| `CRC` | Exists; IC3 formulas (§9 protocol) |

## 3. Status decoding `S?` ([CPP:718-782](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L718))

| Bytes | Xtreme code publishes as | HRE meaning |
|---|---|---|
| 0–1 | Heat Exchanger Temperature (S0) | S1 flow sensor (raw) |
| 2–3 | Delivery Temperature (S1) | Flow temperature as on the display (calculated) |
| 4–5 | — (commented out, "Xtreme has no return temperature sensor", [CPP:727](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L727)) | **S2 return** — missing |
| 6–7 | Hot water Temperature (S3) | S3 hot water ✓ |
| 8–9 | Cold Water Temperature (S7) | S4 boiler/cold water (optional) |
| 10–11 | Flue gas Temperature (S5) | **S5 outside sensor** (the HRE has no flue gas sensor) |
| 14–15 | temperature_setpoint ✓ | same |
| 16–17 | **Outside Temperature (S6)** ([CPP:732](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L732)) | **Requested fan speed** (rpm) → "outside temperature" of e.g. 48.50 °C |
| 18–19 | **Solar Boiler Outflow temperature** ([CPP:733](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L733)) | **Actual fan speed** |
| 20–21 | — | Fan PWM |
| 22–23 | Heater IO Current ✓ | same |
| 24 | status: 51 = "Hot water delivery", 204 = "Hot water ramp down", 0/102 = "Central Heating active" ([CPP:756-760](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L756)) | 204 = **DHW**, 51 = **DHW int.**, 0 = OpenTherm demand, 102 = CH (§10 protocol) |
| 25 | — | RF thermostat bits |
| 26, 28 | bit fields ✓ | IDS bits identical; bits 26.5/6 and 28.3/4/6/7 not in IDS (see uncertainties) |
| 27 bit 7 / 29 | fault active / fault code ✓ | IDS tests `byte 27 == 128` |

On the Xtreme the fan speed comes from `D2` ([CPP:796-806](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L796)); the HRE has no `D2`.

## 4. Fault texts ([CPP:1015-1044](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L1015))

| Code | Xtreme text | HRE meaning |
|---|---|---|
| 2 | Temperature too high during DHW demand | S1 and S2 swapped |
| 3 | Flue gas temperature too high | Not in the HRE list |
| 7, 9, 15, 16, 18, 19, 28, 31 | various Xtreme texts | Not in the HRE list |
| 10–14 | Sensor fault / Mounting fault | S1 faults (open, short, jump −/+10 °C, no change) |
| 20–24 | — | S2 faults |
| 29 | Gas valve error | Gas valve relay fault / flame detection fault |
| 30 | Sensor S3 fault | Gas valve relay fault / flame detection fault |

## 5. Parameters and write actions

Xtreme code: `set_param(param, value)` → `P` + param + value + XOR
([CPP:255-258](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L255), [CPP:527-535](../backup/xtreme/esphome/IntergasXtremeMonitor.cpp#L527)),
refresh via `V<param/32>`.

On an HRE the same position means something else. If the burner control ignores the extra XOR byte
and accepts position > 31 as IDS does, Home Assistant settings write to the following HRE
parameters (**derived**, not tested — which is exactly why you must not flash it):

| Xtreme entity (position) | HRE parameter at that position | Risk |
|---|---|---|
| P001 Installation Type (1) | COMFORT_MODE | low |
| P002 Display Option (2) | CH_SET_MAX | low |
| P009 Boiler Input load (9) | Parameter 2 (pump continuous) | medium |
| P010 Maximum CH output (10) | Parameter 3 (max. CH output) | medium |
| P011 Minimum CH output (11) | Parameter 4 (max. DHW output) | medium |
| P012 Fan speed CH ignition (12) | Parameter 5 | low |
| P030 CH pump setting (30) | Parameter F. (DHW start fan speed) | **high** (ignition) |
| P031–P036 pump/time settings | DHW_GRADIENT_CONTROL, DHW_HOTWATER_LIMIT, FANSPEED_IGNITION, FAN_SLOPE_INCREASE, FANSPEED_POSTPURGE, HARDWARE_TYPE | **high** |
| P037–P040 | BETA_CH_FLOW, Parameter O., CASCADE_REACTION, FLAME_MODULATION | **high** |
| P050 Max CH flow temperature (50) | GASMETER_CONST_MSB | medium |
| P051 / P052 / P053 heat curve | Parameter c. / 3. / P. | medium |
| P056 / P057 / P059 | BOOSTER_SUPPLY_OFFSET / FLAME_MODULATION_H / HIGH_POWER | **high** |
| P060 LT zone max | Parameter L (legionella) | low |
| P070–P104, P255 | outside 0–63; behaviour unknown | unknown |

## 6. Setting ranges in Home Assistant (YAML)

| Entity | Current range | HRE (manual §7.1/§7.2) |
|---|---|---|
| P050 max. CH flow ([YAML:1137](../backup/xtreme/esphome/intergas-xtreme-monitor.yaml#L1137)) | 10–90 | CH_SET_MAX 30–90 |
| P078 DHW temperature ([YAML:1333](../backup/xtreme/esphome/intergas-xtreme-monitor.yaml#L1333)) | 10–65 | DHW_SET 40–65 |
| P011 min. CH output ([YAML:1025](../backup/xtreme/esphome/intergas-xtreme-monitor.yaml#L1025)) | 0–100 | Parameter c 20–50 |
| P001 options ([YAML:716](../backup/xtreme/esphome/intergas-xtreme-monitor.yaml#L716)) | "Xtreme Combi" … | 0 Kombi, 1 Solo + boiler, 2 Tap, 3 Solo |
| P255 factory reset ([YAML:975](../backup/xtreme/esphome/intergas-xtreme-monitor.yaml#L975)) | present | does not exist in the HRE IDS; leave out |

## 7. Xtreme-only entities that do not apply to the HRE

LT/HT zone, relays RE1/RE2/alarm (P090/P091/P097), X10 output (P104), ext1/ext2 inputs
(P100/P101), DSP version (`REW`), pump speed from `D2`, valve position, "Solar Boiler Outflow".

## 8. Reuse

The decision is **not** to reuse or share the Xtreme code: the HRE firmware is a separate, simple
implementation ([esphome/hre_ids.h](../esphome/hre_ids.h),
[esphome/intergas-hre-monitor.yaml](../esphome/intergas-hre-monitor.yaml)). This document now serves
only as the reasoning why the Xtreme firmware must not be used on an HRE.
