# IDS protocol Kombi Kompakt HRE (burner control IC2/IC3)

Primary source of information: the official **Intergas Diagnostic Software v1.83** (see
[sources.md](./sources.md#b1-intergas-diagnostic-software-ids-v183)); the behaviour of the earlier
IDS 1.8 (intergasstore.co.uk) is the same. Where a datum does not come from IDS, the source is given.

Notation: bytes are numbered 0-indexed. "LE16" = 16-bit little-endian (low byte first).
"s16/100" = signed 16-bit divided by 100.

<!-- toc -->
**Contents**

- [1. Physical layer](#1-physical-layer)
- [2. Identifying the burner control](#2-identifying-the-burner-control)
- [3. Command set](#3-command-set)
  - [3.1 Reading (safe)](#31-reading-safe)
  - [3.2 Writing / actions — **never send from automation**](#32-writing--actions--never-send-from-automation)
- [4. Status `S?` (32 bytes)](#4-status-s-32-bytes)
  - [4.1 Bit fields](#41-bit-fields)
- [5. Extra status `S2` (32 bytes)](#5-extra-status-s2-32-bytes)
- [6. Operating hours and counters `HN` (32 bytes)](#6-operating-hours-and-counters-hn-32-bytes)
- [7. Fault history `EN` (32 bytes)](#7-fault-history-en-32-bytes)
- [8. Parameters](#8-parameters)
  - [8.1 `V?` — positions 0–31 (signed bytes)](#81-v--positions-031-signed-bytes)
  - [8.2 Extended parameters (IC3) — position 31 via `L`, 32–63 via `V1\r`](#82-extended-parameters-ic3--position-31-via-l-3263-via-v1r)
  - [8.3 Writing](#83-writing)
- [9. `CRC` block](#9-crc-block)
- [10. Operating codes (byte 24 of `S?`)](#10-operating-codes-byte-24-of-s)
- [11. Fault codes](#11-fault-codes)
- [12. What the protocol does not provide](#12-what-the-protocol-does-not-provide)
<!-- tocstop -->

## 1. Physical layer

| Property | Value | Source |
|---|---|---|
| Baud rate / framing | 9600, 8N1 | IDS v1.83 |
| Checksum | **None**, in no command or reply | IDS v1.83 |
| Reply length | 32 bytes (exception: `B2` = 16 bytes) | IDS v1.83 |
| Timeout | IDS polls 3× at 0.1 s intervals; after 0.3 s without 32 bytes: "no communication with burnercontrol" | IDS v1.83 |
| Buffer | Before every command IDS reads out all waiting bytes | IDS v1.83 |
| 33 bytes received | IDS **discards the first byte** and uses the next 32 | IDS v1.83 |
| Write commands | No reply expected; IDS waits 0.1 s | IDS v1.83 |

For comparison: the **X line** (Xtreme, Xclusive; burner control "ICX") uses an XOR checksum
over command and reply (IDS X Range 1.05). That is what the Xtreme firmware
in `backup/xtreme` implements.

## 2. Identifying the burner control

IDS determines the type from the `REV` reply:

- **IC3** if the hardware release starts with `ic3` (examples: `ic3mk1   *P130213*`,
  `ic3mk2   *P131024*`); otherwise IC2 (example `ic2kknl01*P100331*`).
- Software version = text from `V`: **4 characters** (`V2.5`), or 5 characters (`V1.84`, `V3.70`) if
  the number is above 3 or the reply contains `ic3`. An IC2 with `V2.53` therefore counts as 2.5 in IDS.
  IC2 versions are usually 2.x/3.x and IC3 versions 1.x, but an IC3 with `V2.30` also occurs
  (dump in IDS 1.84, [sources.md B1b](./sources.md#b1b-intergas-diagnostic-software-ids-v184)); the type therefore always follows from the hardware release, not from the version number.

| Function | Condition in IDS |
|---|---|
| Status `S?` + extra status `S2` | always (`S2` only used when `S?` is valid) |
| Parameters `V?` | IC3, or IC2 with software ≥ 2.2 |
| Extended parameters | IC3 with software ≥ 1.31: `L`+0x1F+`?` (position 31) and `V1\r` (32–63) |
| Operating hours `HN` | IC2: variant A; IC3 < 1.83: variant B; IC3 ≥ 1.83: variant C (see §6) |
| Info block `B?` | IC3, or IC2 software > 2.5 |
| Info block 2 `B2` | IC3 with software ≥ 1.9 |
| `CRC` block | IC3: IC3 formulas; otherwise IC2 formulas |

## 3. Command set

### 3.1 Reading (safe)

| Command | Bytes (hex) | Reply | Content |
|---|---|---|---|
| `S?\r` | 53 3F 0D | 32 | Status (§4) |
| `S2\r` | 53 32 0D | 32 | Extra status (§5) |
| `REV` | 52 45 56 | 32 | Version: hardware release up to `V`, software `Vx.xx`, ROM checksums bytes 24–27 and 28–31 |
| `CRC` | 43 52 43 | 32 | Internal load / mains frequency / reference voltage (§9) |
| `HN\r` | 48 4E 0D | 32 | Operating hours and counters (§6) |
| `EN\r` | 45 4E 0D | 32 | Fault history (§7) |
| `V?\r` | 56 3F 0D | 32 | Parameters 0–31 (§8.1) |
| `V1\r` | 56 31 0D | 32 | Extended parameters 32–63 (IC3) (§8.2) |
| `L` + chr(n) + `?` | 4C nn 3F | **1** | One extended parameter (IC3: only n = 31 used; IC2: various positions) |
| `B?\r` | 42 3F 0D | 32 | Info block: cloud/RF addresses, RAMSES ids, production code (bytes 25–31) |
| `B2\r` | 42 32 0D | **16** | Info block 2: dongle/LAN ids |

### 3.2 Writing / actions — **never send from automation**

| Command | Bytes | Effect according to IDS | Remarks |
|---|---|---|---|
| `SL\r` | 53 4C 0D | **Test program: burner on at minimum DHW power** | Test mode 7 in IDS |
| `Sh\r` | 53 68 0D | **Test program: burner on at the configured max. CH power** | Test mode 8 |
| `SH\r` | 53 48 0D | **Test program: burner on at maximum power** | Test mode 9 |
| `SQ\r` | 53 51 0D | End test program | Test mode 10 |
| `P` + chr(pos) + chr(value) | 50 pp vv | Write parameter | No CR, no checksum, **no reply** |
| `I` + chr(pos) + chr(value) | 49 pp vv | Change info block (RF pairing) | |
| `W` + chr(n) + `\r` | 57 nn 0D | Clear fault from history | |
| `N` + chr(n) + `\r` | 4E nn 0D | Clear statistics counter | |

Consequence for the firmware: of the `S` commands, use only `S?` and `S2`. The
test programs correspond to the manual §2.6 ("L", "h", "H").

## 4. Status `S?` (32 bytes)

| Bytes | IDS field | Decoding | Meaning | Source of meaning |
|---|---|---|---|---|
| 0–1 | `t1` | s16/100 | **S1 flow sensor** (raw sensor value) | IDS expert-mode label "S1"; marcgk (sensor unplugged → −31.81) |
| 2–3 | `temp_flow` (= `t6`) | s16/100 | **Flow temperature as the display shows it** | IDS label "Temp. flow"/"T. aanvoer"; marcgk: calculated ≈ (S1 + 2·S2)/3 |
| 4–5 | `t2` | s16/100 | **S2 return sensor** | IDS label "S2"; marcgk (unplugged → −31.81) |
| 6–7 | `t3` | s16/100 | **S3 DHW sensor** | IDS label "S3" and in normal mode "T. warmw." |
| 8–9 | `t4` | s16/100 | **S4 boiler/cold water sensor** (optional, X4 9/10) | IDS label "S4" / "T. boiler" |
| 10–11 | `t5` | s16/100 | **S5 outdoor sensor** (optional, X4 8/9) | IDS label "S5" / "T. buiten"; IC3 dump: −8.71 = S2 field outside_temp −8.7 |
| 12–13 | `ch_pressure` | s16/100 bar; IDS sets values > 3.7 to 0 | CH water pressure (sensor S7) | IDS |
| 14–15 | `temp_set` | s16/100 | Requested flow temperature ("T. max."); 0 if there is no heat demand | IDS; snotneus (CO) |
| 16–17 | `fanspeed_set` | s16 (= s16/100 × 100) | Desired fan speed [rpm] | IDS |
| 18–19 | `fanspeed` | s16 | Actual fan speed [rpm] | IDS |
| 20–21 | `fan_pwm` | s16/10 | Fan PWM | IDS |
| 22–23 | `io_curr` | s16/100 | Ionisation current [µA] | IDS |
| 24 | `displ_code` | u8 | Operating code (§10) | IDS |
| 25 | bits | see below | RF thermostat | IDS |
| 26 | bits | see below | Inputs/outputs | IDS |
| 27 | fault flag | `== 128` → fault active | Other values: unknown, see below | IDS |
| 28 | bits | see below | Burner/pressure | IDS |
| 29 | `fault_code` | u8 | Active fault code if byte 27 = 128; IDS then shows `displ_code = 256 + code`. Without a fault: last fault (B18) or `0xFF` = none (measured) | IDS, B18 |
| 30–31 | — | — | Not used by IDS | — |

Check against real data (IC3 dump `memory_1404s01060`, software V1.84, see sources):
S1 = 53.71, S2 = 29.00 → (53.71 + 2·29.00)/3 = 37.24; measured `temp_flow` = 37.15.
Pluimvee ([B18](./sources.md#community-code), HRE 24/18) logged 81 status lines during CH operation:
`temp_flow` − (S1 + 2·S2)/3 is everywhere between −0.10 and −0.01.

**Byte 27 beyond the fault flag.** IDS only compares with 128; the community code has an
open question here ("what about the other bits?" in B18, "What are the flags for byte 27 beyond fault code?"
in B19). Observed on IC3 V2.56 (HRE 28/24 A, December 2026): `0x20` while the burner was firing
(operating code 0, byte 28 = `0x25`) and `0x40` when idle (operating code 126, byte 28 = `0x20`). The
reply from Meewis ([B10](./sources.md#community-code)) when idle also has `0x40`
(`[126] [0] [128] [64] [32] [255]`). That points to state bits, but two states are too few
to name bits; the firmware therefore does not publish them.

### 4.1 Bit fields

| Byte | Bit | IDS field | Dutch label in IDS | Source |
|---|---|---|---|---|
| 25 | 0 | `rf_rth_bound` | "RF-thermostaat gekoppeld" (RF thermostat paired) | IDS |
| 25 | 1 | `rf_rth_communication` | "RF-communicatie" (RF communication) | IDS |
| 25 | 2 | `rf_rth_battery_info` | | IDS |
| 25 | 3 | `rf_rth_battery_ok` | | IDS |
| 26 | 0 | `gp_switch` | "Ext. comfort" | IDS |
| 26 | 1 | `tap_switch` | "Tap schakelaar" (tap switch) | IDS |
| 26 | 2 | `roomtherm` | "Aan/uit therm." (on/off thermostat) | IDS |
| 26 | 3 | `pump` | "Pomp" (pump) | IDS |
| 26 | 4 | `dwk` | "CV klep" (CH valve; three-way valve/shut-off valve) | IDS |
| 26 | 5 | `alarm_status` | — | **Not in IDS**; Leo van der Kallen (CO), rixvet |
| 26 | 6 | `ch_cascade_relay` | — | **Not in IDS**; same |
| 26 | 7 | `opentherm` | "Open Therm" | IDS |
| 28 | 0 | `gasvalve` | "Gasklep" (gas valve) | IDS |
| 28 | 1 | `spark` | "Vonk" (spark) | IDS |
| 28 | 2 | `io_signal` | "Ion. signaal" (ion signal) | IDS |
| 28 | 3 | `ch_ot_disabled` | — | **Not in IDS**; Leo, rixvet |
| 28 | 4 | `low_water_pressure` | — | **Not in IDS**; same |
| 28 | 5 | `pressure_sensor` | "Druk sensor" (pressure sensor; sensor present) | IDS |
| 28 | 6 | `burner_block` | — | **Not in IDS**; same |
| 28 | 7 | `grad_flag` | — | **Not in IDS**; same |

Bit order: IDS counts from the least significant bit, as do B8, B9, B11, B12, B19 and B20. Pluimvee (B18)
counts from the most significant bit (`gp_switch` = bit 7) and reads the byte-28 bits from byte 26.
The raw dump from Meewis (B10) follows IDS: byte 28 = 0x20 (only `pressure_sensor`) at 1.49 bar when
idle. In Pluimvee's order that would mean "spark on" while idle.

## 5. Extra status `S2` (32 bytes)

| Bytes | IDS field | Decoding | Dutch label / meaning |
|---|---|---|---|
| 0–1 | `bc_tapflow` / `flowmeter_tap` | s16/100 | "Tapdebiet" (tap flow; unit not in IDS; presumably l/min) |
| 2 | `pump_pwm` | (200 − u8) / 2 | Pump PWM [%] |
| 3 | `OT_master_member_id` | u8 | OpenTherm master id |
| 4–5 | `room_override_zone1` | s16/100 | |
| 6–7 | `room_set_zone1` | s16/100 | Room setpoint (from OT/RF thermostat) |
| 8–9 | `room_temp_zone1` | s16/100 | Room temperature (IC3 dump: 24.17) |
| 10–11 | `room_override_zone2` | s16/100 | |
| 12–13 | `room_set_zone2` | s16/100 | 327.67 (0x7FFF) = not available |
| 14–15 | `room_temp_zone2` | s16/100 | same |
| 16–17 | `override_outside_temp` | s16/100 | Outdoor temperature (label `outside_temp`) |
| 18 | `OT_therm_prod_version` | u8 | |
| 19 | `OT_therm_prod_type` | u8 | |

This layout is the same as that in `process_status_extra` of the Xtreme code (backup), except for `pump_pwm`
(byte 2) and the OT ids.

## 6. Operating hours and counters `HN` (32 bytes)

Bytes 0–15: eight LE16 counters (all variants):

| Bytes | Field |
|---|---|
| 0–1 | Line power connected (hours) |
| 2–3 | Line power disconnected (count) |
| 4–5 | CH function (hours) |
| 6–7 | DHW function (hours) |
| 8–9 | Burner starts (count) |
| 10–11 | Ignition failed (count) |
| 12–13 | Flame loss (count) |
| 14–15 | Resets (count) |

| Variant | When | Extra fields |
|---|---|---|
| A | IC2 | None. (snotneus, HRE 28/24 with IC2: last 10 bytes = 0) |
| B | IC3, software < 1.83 | Gas meter CH = LE32 bytes 16–19 / 10000; gas meter DHW = LE32 bytes 20–23 / 10000; hours += byte 30 × 65536; burner starts += byte 31 × 65536 |
| C | IC3, software ≥ 1.83 | As B, plus water meter = bytes 24, 25, 28 (LE24) / 10000; DHW burner starts = bytes 26, 27, 29 (LE24) |

Variant C is identical to what the Xtreme code (backup) does with `H0` (`process_runtime_stats`).
The unit of the gas meter/water meter is not in IDS (presumably m³).

## 7. Fault history `EN` (32 bytes)

32 positions, one byte per fault. IDS shows **byte + 1** per position, and 0 if the byte is 0xFF
(empty slot). Example IC3 dump: positions with displayed values 2, 12 and 5.

Whether the stored value equals the display code (and IDS wrongly adds 1 to it) or is
code − 1 has not been established; see [uncertainties.md](./uncertainties.md#o5-fault-history-and-1).

## 8. Parameters

### 8.1 `V?` — positions 0–31 (signed bytes)

Names as shown by IDS (including the fixed text "Parameter F."). The "dump"
columns come from two IC3 memory dumps in the IDS 1.8 download: **D1** = `1309d14637`
(ic3mk1, V1.81) and **D2** = `1404s01060` (ic3mk2, V1.84). "Man." = factory value
HRE 28/24 A according to the installation manual §7.2.

| Pos | IDS name | Manual | D1 | D2 | Man. 28/24 A |
|---|---|---|---|---|---|
| 0 | HEATER_ON | appliance on/off | 1 | 1 | — |
| 1 | COMFORT_MODE | DHW comfort off/eco/on | 2 | 0 | — |
| 2 | CH_SET_MAX | max. CH flow temperature (30–90) | 80 | 80 | 80 |
| 3 | DHW_SET | DHW temperature (40–65) | 60 | 60 | 60 |
| 4 | ECO_DAYS | o. number of eco days | 3 | 3 | 3 |
| 5 | COMFORT_SET | presumably n. keep-warm temperature | 57 | 0 | 0 |
| 6 | DHW_AT_NIGHT | — | 1 | 0 | — |
| 7 | CH_AT_NIGHT | — | 2 | 0 | — |
| 8 | Parameter 1 | installation type | 0 | 0 | 0 |
| 9 | Parameter 2 | CH pump continuous | 0 | 0 | 0 |
| 10 | Parameter 3 | max. CH power | 70 | 70 | 70 |
| 11 | Parameter 4 | max. DHW power | 100 | 100 | 99 |
| 12 | Parameter 5 | min. flow temp. heating curve | 25 | 25 | 25 |
| 13 | Parameter 6 | min. outdoor temp. heating curve | −7 | −7 | −7 |
| 14 | Parameter 7 | max. outdoor temp. heating curve | 25 | 25 | 25 |
| 15 | Parameter 8 | CH pump overrun time | 1 | 1 | 1 |
| 16 | Parameter 9 | boiler pump overrun time | 1 | 1 | 1 |
| 17 | Parameter A | three-way valve/shut-off valve position | 0 | 0 | 0 |
| 18 | Parameter b | booster | 1 | 0 | 1 |
| 19 | Parameter C | step modulation | 1 | 1 | 1 |
| 20 | Parameter c | min. fan speed CH | 30 | 30 | 30 |
| 21 | Parameter d | min. fan speed DHW | 25 | 25 | 25 |
| 22 | Parameter E | min. flow temp. OT/RF | 40 | 40 | 30 |
| 23 | Parameter E. | OT/RF thermostat response | 1 | 1 | 1 |
| 24 | Parameter F | start fan speed CH | 70 | 70 | 60 |
| 25 | Parameter h | max. fan speed (×100 rpm) | 47 | 45 | 47 |
| 26 | Parameter n | control temp. boiler operation | 85 | 80 | 85 |
| 27 | Parameter o | CH wait time after DHW | 0 | 0 | 0 |
| 28 | Parameter P | anti-cycling time | 5 | 5 | 5 |
| 29 | Parameter r | (UK list: heating curve coefficient) | 15 | 0 | — |
| 30 | Parameter F. | start fan speed DHW | 70 | 70 | 60 |
| 31 | — | no label in IDS; see `DHW_GRADIENT_CONTROL` in §8.2 | | | |

The dumps come from unknown appliance types; deviations (E, F, n) fit other models or
older factory values (the UK parameter list gives E = 40).

### 8.2 Extended parameters (IC3) — position 31 via `L`, 32–63 via `V1\r`

From IDS v1.83. Columns: position, IDS default,
min, max, name, visible without "more advanced mode". D1 = value in dump D1 (positions 31–63).

| Pos | IDS default | Min | Max | Name | Visible by default | D1 | Manual parameter |
|---|---|---|---|---|---|---|---|
| 31 | 0 | 0 | 1 | DHW_GRADIENT_CONTROL | no | 0 | — |
| 32 | 85 | 70 | 90 | DHW_HOTWATER_LIMIT | no | 85 | — |
| 33 | 5 | 5 | 50 | FANSPEED_IGNITION | no | 25 | — |
| 34 | 100 | 50 | 250 | FAN_SLOPE_INCREASE | no | 150 | — |
| 35 | 70 | 50 | 100 | FANSPEED_POSTPURGE | no | 50 | — |
| 36 | 0 | 0 | 1 | HARDWARE_TYPE | no | 1 | — |
| 37 | 0 | 0 | 1 | BETA_CH_FLOW | yes | 0 | — |
| 38 | 0 | 0 | 15 | Parameter O. | yes | 0 | O. CH demand wait time |
| 39 | 1 | 0 | 2 | CASCADE_REACTION | yes | 1 | — |
| 40 | 0 | 0 | 1 | FLAME_MODULATION¹ | no | 0 | — |
| 41 | 30 | 20 | 100 | FANSPEED_HEATUP | no | 35 | — |
| 42 | 1 | 0 | 1 | FLAME_LEVEL¹ | no | 1 | — |
| 43 | 1 | 0 | 1 | GRADIENT_LOW_PRESSURE | no | 1 | — |
| 44 | 65 | 50 | 100 | POSTPURGE_TIME | no | 50 | — |
| 45 | 35 | 15 | 100 | PREPURGE_TIME¹ | no | 15 | — |
| 46 | 50 | 10 | 70 | ABS_FANSPEED_MAXIMUM | no | 52 | — |
| 47 | 0 | 0 | 1 | DISPLAY_TYPE¹ | no | 0 | — |
| 48 | 80 | 30 | 90 | Parameter 5. | yes | 90 | 5. max. flow setpoint (90) |
| 49 | 0 | 0 | 255 | GASMETER_CONST_LSB | no | 79 | — |
| 50 | 0 | 0 | 255 | GASMETER_CONST_MSB | no | 20 | — |
| 51 | 0 | 0 | 255 | Parameter c. | yes | 40 | c. min. pump capacity (50; UK list 40) |
| 52 | 0 | 0 | 255 | Parameter 3. | yes | 80 | 3. max. pump capacity (80) |
| 53 | 0 | 0 | 255 | Parameter P. | yes | 36 | P. DHW reference value (24/30/36) |
| 54 | 0 | 0 | 255 | BOILER_TYPE | no | 255 | — |
| 55 | 0 | 0 | 255 | BOILER_SETPOINT | no | 255 | — |
| 56 | 0 | 0 | 255 | BOOSTER_SUPPLY_OFFSET | no | 255 | — |
| 57 | 0 | 0 | 255 | FLAME_MODULATION_H | no | 255 | — |
| 58 | 0 | 0 | 255 | Parameter q | yes | 255 | q summer mode |
| 59 | 0 | 0 | 255 | HIGH_POWER | no | 255 | — |
| 60 | 0 | 0 | 2 | Parameter L | yes | 255 | L legionella prevention |
| 61 | 0 | 0 | 255 | DHW_WAIT_MAX_TIME | no | 255 | — (new in IDS v1.83) |
| 62 | 0 | 0 | 255 | DHW_WAIT_FACTOR | no | 255 | — (new in IDS v1.83) |
| 63 | — | — | — | — | — | 255 | — |

255 = not in use in that firmware version. Parameter **J** (CLV overpressure) from the manual
is in neither list; see [uncertainties.md](./uncertainties.md#o7-parameter-j-and-newer-parameters).

¹ **Not valid for software 2.x.** Two IC3s with software 2.x give values outside the IDS range
at these positions, while the neighbours do fit:

| Pos | Name IDS v1.83 | Range | D1 (V1.81) | V2.30 (dump B1b) | V2.56 (HRE 28/24 A, measured) |
|---|---|---|---|---|---|
| 40 | FLAME_MODULATION | 0–1 | 0 | 50 | 50 |
| 41 | FANSPEED_HEATUP | 20–100 | 35 | 30 | 30 |
| 42 | FLAME_LEVEL | 0–1 | 1 | 30 | 30 |
| 44 | POSTPURGE_TIME | 50–100 | 50 | 50 | 50 |
| 45 | PREPURGE_TIME | 15–100 | 15 | 2 | 2 |
| 47 | DISPLAY_TYPE | 0–1 | 0 | 5 | 0 |

Both 2.x appliances (`ic3mk1`) deviate in the same way, so the layout depends on the software version and
not on a read error. IDS 1.84 itself only calls these positions `Param40` … `Param63` in its dump;
no known source has names for the 2.x layout. The firmware therefore publishes them as
"IDS positie 40/42/45/47". See [uncertainties.md](./uncertainties.md#o7-parameter-j-and-newer-parameters).

### 8.3 Writing

`P` + chr(position) + chr(value), where position is the index from §8.1/§8.2 (0–63). Negative
values as two's complement (e.g. −7 = 0xF9). No reply comes back; the only verification is
reading `V?`/`V1` again.

Practical confirmation: BAS_esp (Circuitsonline, June 2025) captured the IDS traffic and used
`50 03 3C` to write the DHW temperature (position 3) to 60 °C on his HReco; _fgj_ reported in July
2025 that writing works for him too.

Confirmed on an IC3 V2.56 (HRE 28/24 A, 9 December 2026): position 3 (via `V?`) and position 38
(parameter O., via `V1`, so also above position 31) were changed with `P` and restored. The boiler applied
the value immediately: the first `V?`/`V1` reply about 0.6 s after the write contained the new
value, and no other byte changed.

## 9. `CRC` block

| Bytes | IC2 formula | IC3 formula |
|---|---|---|
| 0–1 | interrupt_time = LE16 / 5 | LE16 / 8 |
| 2–3 | interrupt_load = LE16 / 6.25 | LE16 / interrupt_time raw × 100 |
| 4–5 | main_load = LE16 / 8 | LE16 / 8 |
| 6–7 | net_frequency = 2000 / LE16 | same |
| 8–9 | voltage_reference = LE16 × **5** / 1024 | LE16 × **3.3** / 1024 |
| 24–27, 28–31 | ROM checksums (hex) | same |

The reference voltage indicates that the IC2 processor runs at 5 V and the IC3 processor at 3.3 V
(**derived**; see [02-hardware.md](./02-hardware.md#signal-levels)).

## 10. Operating codes (byte 24 of `S?`)

From IDS (v1.8 and v1.83 identical): the codes
`[85, 170, 204, 51, 240, 15, 153, 102, 0, 255, 24, 231, 126, 37, 205]` are mapped in this order
to the status labels shown by IDS (13 labels plus two derived ones).

| Code | IDS label (EN / NL) | Meaning |
|---|---|---|
| 0 | opentherm / OpenTherm | Heat demand from OpenTherm thermostat |
| 15 | boiler_ext / boiler ext. | External boiler |
| 24 | frost / vorst | Frost protection |
| 37 | ch rf / cv rf | CH demand from RF thermostat |
| 51 | dhw_int / tapwater int. | Internal DHW demand (keep-warm / tap comfort) |
| 85 | Sensortest / sensortest | Self-test |
| 102 | ch / cv | CH operation |
| 126 | standby / rust | Idle (standby) |
| 153 | postrun_boiler / nadraaien boiler | Pump overrun after boiler operation |
| 170 | service / service | Service mode / test program |
| 204 | dhw / tapwater | DHW operation |
| 205 | dhw hreco / tapwater hreco | DHW (HReco) |
| 231 | postrun_ch / nadraaien cv | Pump overrun after CH |
| 240 | boiler_int / boiler int. | Internal boiler |
| 255 | heatup / buffer | Heating up |
| > 255 | Fault / Storing | Fault; code = value − 256 (IDS display only) |

Deviating community interpretations: rixvet and Meewis (51 = hot water, 204 = overrun);
Edwin Bontenbal (58 = sensor test); DereshBounce and So871/jjwbruijn (0 = CH operation, 51 = DHW
overrun). The LAN2RF decoder by eddgrant (B21) uses the same table as IDS. IDS is authoritative.

## 11. Fault codes

Texts according to the HRE installation manual §8.2 and the UK list "HRE Parameters v6" (iC3):

| Code | Description |
|---|---|
| 0 | Sensor fault after self-test |
| 0.0 | Low water pressure (UK list only; shown on display) |
| 1 | Temperature too high |
| 2 | S1 and S2 swapped |
| 4 | No flame signal |
| 5 | Poor flame signal |
| 6 | Flame detection fault |
| 8 | Fan speed incorrect |
| 10 | S1 open circuit |
| 11 | S1 short circuit |
| 12 | S1 temperature jump −10 °C within 1 s |
| 13 | S1 temperature jump +10 °C within 1 s |
| 14 | S1 no temperature change after 2 min of operation |
| 20–24 | Same for S2 |
| 25 | Flue gas sensor closed > 2 min (n/a UK) |
| 26 | Flue gas sensor not closed > 24 h (n/a UK) |
| 27 | Short circuit outdoor sensor |
| 29, 30 | Gas valve relay fault (manual: flame detection fault) |

## 12. What the protocol does not provide

- No checksum → integrity only via length (32 bytes) and plausibility.
- No confirmation on write.
- No explicit "fault active" in the bit fields except byte 27 = 128.
