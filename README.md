# Home Assistant Intergas Kombi Kompakt HRE monitor

Monitor for an Intergas **Kombi Kompakt HRE** (24/18 A, 28/24 A, 36/30 A, 36/48 A) via
the IDS diagnostic interface (connector **X5**, "Computer interface"). An ESP32 is connected
through optocouplers to the burner control board and publishes the boiler data to Home Assistant
via ESPHome.

There are two variants. Pick one:

| Variant | Configuration | What it does |
|---|---|---|
| **Read-only** | [esphome/intergas-hre-monitor.yaml](./esphome/intergas-hre-monitor.yaml) | Only reads. The firmware contains no write command: it cannot change anything on the boiler. |
| **Read-write** | [esphome/intergas-hre-monitor-rw.yaml](./esphome/intergas-hre-monitor-rw.yaml) | Everything of the read-only variant, plus a few boiler settings that Home Assistant can change, behind a switch. See [docs/04-read-write.md](./docs/04-read-write.md). |

Neither variant ever sends the burner test programs or clears counters.

The protocol, hardware details, sources and open questions are documented in
[docs](./docs/README.md).

<!-- toc -->
**Contents**

- [Origin and differences from the original](#origin-and-differences-from-the-original)
- [What is published](#what-is-published)
- [Physical connection](#physical-connection)
- [Schematics](#schematics)
- [Getting started](#getting-started)
- [Documentation](#documentation)
- [External references](#external-references)
- [Final Note](#final-note)
<!-- tocstop -->

## Origin and differences from the original

This project is a fork of [little-chef/intergas-xtreme-monitor](https://github.com/little-chef/intergas-xtreme-monitor)
by Remy ("little chef") and contributors. Many thanks for the original idea, the adapter design
(schematic, parts list, [docs/01-build-guide.md](./docs/01-build-guide.md)) and the Xtreme firmware that this work started from. The
adapter hardware is the original design, unchanged. The project stays under the same license
([GPL-3.0](./LICENSE)). Nothing in this fork is endorsed by the original author.

| | Original (`intergas-xtreme-monitor`) | This fork (`intergas-kombi-monitor`) |
|---|---|---|
| Boiler | Intergas **Xtreme** | Intergas **Kombi Kompakt HRE** (24/18 A, 28/24 A, 36/30 A, 36/48 A) |
| Connector | X14 | X5 ("Computer interface"), measured pinout and wiring map in [docs/02-hardware.md](./docs/02-hardware.md) |
| Protocol | IDS X Range: XOR checksum, `H0`–`H7`, `D2`, `V0`–`V?` | IDS for the HRE: no checksum, 32-byte replies, `S?`, `S2`, `HN`, `V?`, `V1`; decoders checked against the behaviour of IDS v1.83 ([verification.md](./docs/verification.md)) |
| Firmware | One custom component (`IntergasXtremeMonitor.cpp/.h`) | Separate HRE implementation in [hre_ids.h](./esphome/hre_ids.h), no shared code with the Xtreme firmware |
| Reading | Xtreme metrics | Everything IDS v1.83 shows for the HRE, including return sensor S2, tap flow, gas and water meters, fault counters and all 63 parameters |
| Writing | All settings, including expert settings | **Read-only by default** (the firmware contains no write command). The optional read-write variant changes only 11 settings, each with limits, a read-back check, and an enable switch that turns itself off after 5 minutes |
| Not sent, ever | – | Burner test programs and counter resets |
| Updates | OTA password | Encrypted OTA with the API key, no separate OTA password |
| Extras | – | Optional [NTC inputs](./docs/05-ntc-inputs.md), a read-only probe configuration for a first link test, a PC test for the write logic, analysis and sources in [docs](./docs/README.md) |
| Requirements | – | ESPHome 2026.10.0 or newer; ESP32 chip revision 3.1 or newer (see [Physical connection](#physical-connection)) |

The original firmware for the Xtreme is kept unchanged in [backup/xtreme](./backup/xtreme/esphome/) and is
**not** suitable for the HRE. For an Xtreme, use the original project.

## What is published

Everything Intergas Diagnostic Software v1.83 reads over the cable, read only:

- Temperatures: flow sensor S1, flow temperature (as shown on the display), return S2, hot water
  S3, optional S4 and outside sensor, requested flow temperature, room setpoint/temperature/override
  from the room thermostat (zone 1 and 2), outside temperature override.
- CV water pressure, fan speed (set/actual), fan and pump PWM, ionisation current, tap flow.
- Operating state, active fault code, pump/gas valve/ignition/flame/three-way valve, OpenTherm and
  on/off thermostat inputs, RF thermostat status.
- Operating hours and counters, gas meters CV/DHW and water meter (IC3 burner control), fault
  counters per fault code.
- All 63 parameters (positions 0-62) as separate sensors with their IDS names, including the
  installer parameters of the manual.
- Burner control diagnostics: hardware/software release, checksums, production code, load, mains
  frequency.

The decoders have been compared field by field with the behaviour of the original IDS v1.83, see
[docs/verification.md](./docs/verification.md). They have been tested on one boiler (HRE 28/24 A,
burner control IC3 V2.56): `REV`, `S?`, `S2`, `V?`, `V1`, `HN` and `EN` return 32 bytes and decode
plausibly. The comparison with the boiler display is still open.

## Physical connection

The adapter (two optocouplers, two transistors, a regulator; an ESP32 on its own USB supply) is built on
perfboard, step by step with parts list and wiring map, in [docs/01-build-guide.md](./docs/01-build-guide.md).
Read [docs/02-hardware.md](./docs/02-hardware.md) before you connect it: it covers connector X5, how to
identify the pins and the signal voltage by measurement.

Power the ESP from its own USB supply, never from X5. The firmware requires an ESP32 of chip revision
3.1 or newer, see [docs/03-installation.md](./docs/03-installation.md#step-2-install-the-full-firmware).

## Schematics

The adapter schematic is designed with KiCad.
<img src="./images/adapter-schematic.png">

## Getting started

1. Measure X5 on your boiler ([docs/02-hardware.md](./docs/02-hardware.md)) and build the adapter
   ([docs/01-build-guide.md](./docs/01-build-guide.md)).
2. Check the link with the read-only probe, then install the firmware in ESPHome
   ([docs/03-installation.md](./docs/03-installation.md)).
3. Optional: [read-write variant](./docs/04-read-write.md) and [NTC inputs](./docs/05-ntc-inputs.md).

## Documentation

The full index is [docs/README.md](./docs/README.md).

| Topic | Document |
|---|---|
| Build the adapter | [docs/01-build-guide.md](./docs/01-build-guide.md) |
| X5 connection: pinout, signal levels, measuring | [docs/02-hardware.md](./docs/02-hardware.md) |
| Link test and firmware installation | [docs/03-installation.md](./docs/03-installation.md) |
| Change boiler settings from Home Assistant | [docs/04-read-write.md](./docs/04-read-write.md) |
| NTC inputs | [docs/05-ntc-inputs.md](./docs/05-ntc-inputs.md) |
| Protocol and decoding | [docs/protocol.md](./docs/protocol.md), [docs/verification.md](./docs/verification.md) |
| Open questions, sources | [docs/uncertainties.md](./docs/uncertainties.md), [docs/sources.md](./docs/sources.md) |

The documentation is in English. The entity names the firmware creates in Home Assistant are Dutch (for
example "Retourtemperatuur S2", "Branderstarts", "Schrijven toestaan"), as are the labels of the IDS software
they come from.

## External references

All sources (Intergas Diagnostic Software v1.83, installation manual, forum threads and community
projects) are listed with what was taken from them in [docs/sources.md](./docs/sources.md).

## Final Note

Nothing in this project is supported by Intergas, and there is no guarantee that it works in your
environment. Mistakes while connecting the adapter may damage your boiler or void your warranty.
Use at your own risk.
