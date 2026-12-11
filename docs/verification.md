# Verification of the HRE firmware against IDS v1.83

Goal: show that [esphome/hre_ids.h](../esphome/hre_ids.h) and
[esphome/intergas-hre-monitor.yaml](../esphome/intergas-hre-monitor.yaml) do the same as the
official Intergas Diagnostic Software v1.83 (`ids-v1.83.zip`, see
[sources.md](./sources.md#primary-sources); the SHA-256 was compared again for this check),
and that nothing is missing of what IDS reads over the cable.

What this does **not** show: that a real boiler behaves the way IDS expects. That remains the
checks V1–V9 in [implementation-plan.md](./implementation-plan.md#verification-on-the-boiler).

<!-- toc -->
**Contents**

- [1. Comparison of the decoders with IDS](#1-comparison-of-the-decoders-with-ids)
  - [Found and fixed](#found-and-fixed)
  - [Deliberate differences from IDS](#deliberate-differences-from-ids)
  - [IDS v1.84 as well](#ids-v184-as-well)
- [2. Simulation of the poll loop](#2-simulation-of-the-poll-loop)
  - [Found and fixed](#found-and-fixed-1)
- [3. Completeness](#3-completeness)
- [4. What remains open](#4-what-remains-open)
<!-- tocstop -->

## 1. Comparison of the decoders with IDS

The same reply bytes are fed to IDS v1.83 (with a simulated boiler) and to `hre_ids.h`, compiled
with `g++ -std=c++17 -Wall -Wextra -Werror`. Every field of both results is compared.

Test vectors: 24,824 replies. Random bytes, the real example replies from the sources (among them
those of Meewis and `REV` replies of IC2 and IC3) and boundary values (0x0000, 0x7FFF, 0x8000,
0xFFFF, -51.00 °C, 3.7 bar, division by zero).

| Command | Fields | Comparisons | Deviating |
|---|---|---|---|
| `S?` | 26 | 109,538 | 0 |
| `S2` | 12 | 50,556 | 0 |
| `REV` (incl. version thresholds) | 5 | 400 | 0 |
| `CRC` (IC2 and IC3) | 12 | 34,750 | 0 |
| `HN` (three variants) | 6 groups | 18,000 | 0 |
| `EN` | 1 (32 counters) | 1,004 | 0 |
| `V?` | 1 (31 positions) | 1,004 | 0 |
| `L` + 0x1F + `?` | 1 | 256 | 0 |
| `V1` | 1 (31 positions) | 1,004 | 0 |
| `B?` (production code) | 1 | 2,263 | 0 |
| **Total** | | **218,775** | **0** |

`B2` was not compared field by field: the firmware publishes those 16 bytes raw.

### Found and fixed

| Error | Consequence | Fix |
|---|---|---|
| Software version: the firmware read all digits ("V2.53"), IDS reads only 4 characters ("V2.5") on an IC2 below V3 | On an IC2 V2.51–V2.59 the firmware would send `B?`, IDS does not (threshold `> 2.5`) | `decode_version` now follows IDS exactly: 4 characters, 5 if the number is above 3 or the reply contains "ic3" |

### Deliberate differences from IDS

| Situation | IDS | Firmware | Reason |
|---|---|---|---|
| Temperature below -30 °C (no sensor) | shows the raw value (e.g. -51.00) | unknown (NaN) | no nonsense value in Home Assistant; see [O18](./uncertainties.md#o18-threshold-for-no-sensor) |
| Pressure without the pressure sensor bit (byte 28 bit 5) | shows the value | unknown | without a sensor the value is meaningless |
| Pressure above 3.7 bar | shows 0 | the measured value | hiding a too-high pressure is unsafe |
| `CRC` with divisor 0 | Python error | unknown | no crash |

### IDS v1.84 as well

The IDS 1.84 download ([sources.md B1b](./sources.md#b1b-intergas-diagnostic-software-ids-v184)) was
compared with 1.83: the communication behaviour is identical, the rest differs only in presentation.
The comparison therefore also holds for 1.84. The example dump in it (IC3 `V2.30`) was run
through the version decoder as an extra check.

## 2. Simulation of the poll loop

The lambda from `intergas-hre-monitor.yaml` is extracted literally from the YAML and compiled on the
PC with minimal stand-ins for the ESPHome classes, against a simulated boiler that answers after an
adjustable delay. Per scenario 2 hours of simulated time (fault scenarios 2 minutes).

| Scenario | Check | Result |
|---|---|---|
| IC3 V1.84, V1.90, V1.81, V1.20 | commands per version as IDS: `B2` from 1.9, `V1`/`L` from 1.31, water meter from 1.83 | ok |
| IC2 V3.70, V2.53, V2.10 | `B?` only above 2.5, `V?` from 2.2, no `V1`/`B2`, reference voltage 5 V scale | ok |
| Boiler does not answer | only `REV` (every 10 s) and `S?`/`S2`; "Verbinding ketel" off; no values | ok |
| 33 bytes (extra first byte) | first byte dropped, values correct | ok |
| Reply after 250 ms | values correct | ok |
| Reply after 350 ms, 31 or 34 bytes | reply rejected, warning, connection off; other commands keep working | ok |
| Stray bytes on the line between two commands | buffer empty before each command, no errors | ok |
| Boiler gone for 1 minute and back | connection off and on again | ok |

In **every** scenario it was checked that only the eleven read commands are sent
(`REV`, `S?`, `S2`, `HN`, `EN`, `V?`, `L\x1f?`, `V1`, `CRC`, `B?`, `B2`), that `REV` is the first
command and that the receive buffer is empty at the moment of sending. In 2 hours: 1440× `S?`,
1440× `S2`, 120× `HN`, 12× `EN`/`V?`/`V1`, 2× `REV`/`CRC`/`B?`.

The poll loop was later extended with an optional write path (`#ifdef HRE_WRITE_H`, see
[implementation-plan.md](./implementation-plan.md#phase-4--writing-built-optional-variant-intergas-hre-monitor-rwyaml)).
In `intergas-hre-monitor.yaml` without `hre_write.h` that part is not compiled: the simulation above
therefore holds unchanged for the read-only variant. The write path itself is tested on the PC with
`tests/test_hre_write.cpp`.

### Found and fixed

| Error | Consequence | Fix |
|---|---|---|
| The interval ran from the reply instead of from the send | 1359 instead of 1440 status requests in 2 hours (5.3 s instead of 5 s) | the interval runs from the send |
| Variable for the byte read was not initialised | compiler warning, no functional effect | initialised |

## 3. Completeness

Commands that IDS sends over the cable:

| Kind | Commands | Firmware |
|---|---|---|
| Reading | `S?`, `S2`, `REV`, `CRC`, `HN`, `EN`, `V?`, `L<pos>?`, `V1`, `B?`, `B2` | all eleven |
| Writing / test programs | `P`, `I`, `W<n>`, `N<n>`, `SL`, `Sh`, `SH`, `SQ` | do not occur in the firmware |

Added during this check because IDS reads them and the firmware did not yet publish them:

- all 63 parameters (positions 0-62) as separate read-only sensors, instead of four sensors and the
  rest in the log;
- fault counters per code from `EN`;
- `CRC`: interrupt time, interrupt and main load, mains frequency, reference voltage, checksums;
- `B?`: production code and the RF info block (raw); `B2`: RF info block 2 (raw);
- `S2`: zone 2, room override, outside temperature override, OpenTherm thermostat data;
- `S?`: the four RF thermostat bits from byte 25;
- ROM checksums from `REV`.

The 15 operating codes and their labels are those of IDS; see
[protocol.md §10](./protocol.md#10-operating-codes-byte-24-of-s).

## 4. What remains open

- Tested on a boiler (9 December 2026, HRE 28/24 A, IC3 V2.56): `REV`, `S?`, `S2`, `V?`, `V1`, `HN`
  and `EN` give 32 bytes and decode plausibly and consistently with each other: (S1 + 2·S2)/3 matches
  the flow temperature, the counters from `HN` increase (burner starts, gas, water). `CRC`, `B?`, `B2`
  and `L`+31 have not been seen yet. The comparison with the display (V2–V7) is open, see
  [implementation-plan.md](./implementation-plan.md#verification-on-the-boiler).
- The wait time of 300 ms is that of IDS. A 32-byte reply takes 33 ms at 9600 baud;
  EdwinBontenbal measured at most 100–150 ms per command on an IC2 ([sources.md](./sources.md#community-code)).
- The fault texts come from "HRE Parameters v6" and the manual, not from IDS (IDS shows only the
  number).
