# Implementation plan for HRE support

Starting points:

- **HRE-specific and simple:** no code shared with the Xtreme. The Xtreme firmware is kept
  unchanged in [backup/xtreme](../backup/xtreme/esphome/).
- Read-only first; writing only after verification on the owner's own boiler.
- Everything that is open in [uncertainties.md](./uncertainties.md) is verified before the work
  package it concerns.

Status (November 2026): phases 2 and 3 are built and compile. The decoders have been compared field
by field with the behaviour of the original IDS v1.83 and the poll loop has been simulated against a
simulated boiler, see [verification.md](./verification.md); **not yet verified on a boiler**. The
user's boiler is from 2026 and therefore newer than every source
([O20](./uncertainties.md#o20-boiler-from-2026-newer-than-all-sources)); the first test round decides
whether it speaks the same protocol. X5 on that boiler has been measured: V+, TX and RX 3.3 V, pinout
according to the rule ([02-hardware.md](./02-hardware.md#pinout)).

<!-- toc -->
**Contents**

- [Phase 0 — Hardware and first connection (user)](#phase-0--hardware-and-first-connection-user)
- [Verification on the boiler](#verification-on-the-boiler)
- [Phase 1 — Shared transport layer (dropped)](#phase-1--shared-transport-layer-dropped)
- [Phase 2 — Reading the HRE (built)](#phase-2--reading-the-hre-built)
- [Phase 3 — HRE texts (built)](#phase-3--hre-texts-built)
- [Phase 4 — Writing (built, optional variant `intergas-hre-monitor-rw.yaml`)](#phase-4--writing-built-optional-variant-intergas-hre-monitor-rwyaml)
- [Phase 5 — Documentation](#phase-5--documentation)
- [Test configuration](#test-configuration)
<!-- tocstop -->

## Phase 0 — Hardware and first connection (user)

| Step | Done when |
|---|---|
| Build the adapter ([02-hardware.md](./02-hardware.md#preparation-while-soldering)) | Bench checks passed (GPIO16 ≥ 2.5 V, no continuity between the two sides) |
| Measure X5 ([02-hardware.md](./02-hardware.md#measuring-on-the-boiler-before-connecting)) | GND, V+, TX, RX and the resting level of V+ and TX known; bridge wire set for 3.3 V or 5 V. **Done** (November 2026): everything 3.3 V, bridge wire on U2 OUT |
| Bench check again with the measured V+ ([02-hardware.md](./02-hardware.md#bench-checks)) | Block 6 passed with 3.3 V (GPIO16 and boiler RX wire ≥ 2.5 V) |
| [intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml) | One 32-byte reply per command (16 for `B2` if it is added later) in the log |

## Verification on the boiler

Put one full round of the test configuration next to the display. Every item closes an uncertainty.

| # | Action | To compare | Closes |
|---|---|---|---|
| V1 | Read `REV`; keep the raw bytes and length of every reply (2026 boiler, see O20) | `ic3…`/`ic2…`, code of the form `*P131024*` (probably a date, not confirmed), `Vx.xx`; all replies 32 bytes | O1, O20 |
| V2 | CH operation, press the service key (actual flow temperature) | `S?` bytes 2–3 ≈ display; bytes 0–1 = S1 | O15 |
| V3 | Draw hot water | byte 24 = 204; bytes 6–7 rise; `S2` bytes 0–1 tap flow; press the + key while drawing (amount of tap water) | O6, O10 |
| V4 | After drawing | byte 24 → overrun or rest; tap comfort on: periodically 51 | O10 |
| V5 | Appliance off: display shows pressure | `S?` bytes 12–13 ≈ display; byte 28 bit 5 = 1 | — |
| V6 | Go through the service menu (code 15), **leave without saving** | every value = `V?`/`V1` at the position from [protocol.md §8](./protocol.md#8-parameters) | O7 |
| V7 | Tap comfort button off → eco → on | `V?` position 1 | O7 |
| V8 | Show the last fault (§8.1) | first filled `EN` position | O5 |
| V9 | Counters | `HN` burner starts increase after a burner cycle | O1 (variant) |

**Status 9 December 2026 (HRE 28/24 A, IC3 V2.56):**

| # | Result |
|---|---|
| V1 | Done: `ic3mk1   *P210202*V2.56`, all replies 32 bytes (O1 closed; O20 confirmed for the reading of the bytes) |
| V2 | Partial: (S1 + 2·S2)/3 = 43.63 °C against flow temperature 43.58 °C (difference −0.05; B18: −0.10 to −0.01). Not yet compared with the service key next to the display |
| V9 | Done: burner starts 2083 → 2087 (of which 1 DHW), gas CH +0.146 and DHW +0.037 m³, water +0.0037 m³ between 15:20 and 21:14; "Aantal keer spanning aangesloten" 9 → 10 after switching the boiler off |
| V3–V8 | Not done yet (V8 is not possible: the fault history is empty) |

## Phase 1 — Shared transport layer (dropped)

Dropped by the decision not to share code with the Xtreme.

## Phase 2 — Reading the HRE (built)

Two files:

| File | Content |
|---|---|
| [esphome/hre_ids.h](../esphome/hre_ids.h) | Pure decoders without ESPHome dependencies (testable on a PC) for all read commands, plus version thresholds, operating texts and fault texts |
| [esphome/intergas-hre-monitor.yaml](../esphome/intergas-hre-monitor.yaml) | UART, one poll lambda (every 100 ms: send a command or process a reply) and the entities |

Behaviour as IDS: empty the receive buffer before every command; read the reply 300 ms after
sending; exactly the expected length, or one byte more (then the first byte is dropped); otherwise
reject. After an error `REV` is repeated after 10 s. Everything except `S?`/`S2` waits for a valid
`REV` and follows the IDS version thresholds ([protocol.md](./protocol.md)).

| Command | Interval | Publishes |
|---|---|---|
| `REV` | 3600 s (first) | hardware and software release, ROM checksums |
| `S?\r` | 5 s | S1, flow (display), S2 return, S3 hot water, S4, outside, pressure (only if bit 28.5), requested flow, fan requested/actual, fan PWM, ionisation current, operating state (text), fault (flag + text), all IDS bits from byte 25/26/28 (incl. RF thermostat), connection |
| `S2\r` | 5 s | tap flow, pump PWM, room setpoint/temperature/override zone 1 and 2, outside temperature override, OpenTherm thermostat data |
| `HN\r` | 60 s | all counters; gas and water meter according to IC2/IC3/version |
| `EN\r` | 600 s | fault counters per code (text) |
| `V?\r` | 600 s | parameters 0-30, each a read-only sensor |
| `L` + 0x1F + `?` | 600 s | parameter 31 |
| `V1\r` | 600 s | parameters 32-62, each a read-only sensor |
| `CRC` | 3600 s | interrupt time, load, mains frequency, reference voltage, checksums |
| `B?\r` | 3600 s | production code; RF info block raw (disabled by default) |
| `B2\r` | 3600 s | RF info block 2 raw (disabled by default) |

These are all read commands that IDS v1.83 sends over the cable; nothing is left out.

**Done when:** V1–V9 match; no length errors in 24 hours of logging.

## Phase 3 — HRE texts (built)

- Operating codes according to [protocol.md §10](./protocol.md#10-operating-codes-byte-24-of-s);
  unknown codes as `Code <n>`.
- Fault texts according to [protocol.md §11](./protocol.md#11-fault-codes).

## Phase 4 — Writing (built, optional variant `intergas-hre-monitor-rw.yaml`)

Only in the read-write configuration; [intergas-hre-monitor.yaml](../esphome/intergas-hre-monitor.yaml)
contains no write command. Which parameters can be set is a choice of the boiler's owner; the list
is in [hre_write.h](../esphome/hre_write.h) (`WRITABLE`) and in
[04-read-write.md](./04-read-write.md). Ranges from manual §7.2.

| Setting | Position | Range | Relation to another parameter |
|---|---|---|---|
| Tap comfort (Off/Eco/On) | 1 | 0/1/2 | order from IDS; Eco = 1 seen |
| Max. CH flow temperature | 2 | 30–90 °C | ≤ parameter 5. (position 48) |
| DHW temperature | 3 | 40–65 °C | – |
| Parameter 3 max. CH output | 10 | 20–100 % | ≥ parameter c (position 20) |
| Parameter 8 CH pump overrun time | 15 | 0–15 min | – |
| Parameter c min. CH fan speed | 20 | 20–50 % | ≤ parameter 3 (position 10) |
| Parameter E min. flow temperature OT-RF | 22 | 10–60 °C | – |
| Parameter P anti-cycling time | 28 | 0–15 min | – |
| Parameter O. CH demand wait time | 38 | 0–15 min | – |
| Parameter c. min. pump capacity | 51 | 15–100 % | ≤ parameter 3. (position 52) |
| Parameter 3. max. pump capacity | 52 | 15–100 % | ≥ parameter c. (position 51) |

**Deliberately not settable:** installation type, pump setting, parameters 4, d, h, F, F., b, C, A,
o., E., P. (all by their name in the manual), all other extended parameters, and the commands
`SL`/`Sh`/`SH`/`SQ`/`W`/`N`/`I` (those are nowhere in the firmware). This used to say that
positions 8–30 and all extended parameters would never be offered; that rule has been replaced by
the list above.

Implementation:

- Message `P` + position + value (3 bytes, no checksum, no CR).
- Switch "Schrijven toestaan": off after a restart and after 5 minutes; without the switch nothing
  is sent.
- Limits per setting in the config (`hre_pNN_min` / `hre_pNN_max`, default the range of the
  manual): ESPHome does not let the `number` accept a value outside them and the firmware refuses
  it again. A limit can never be wider than the manual: `set_limits` in `hre_write.h` puts it back.
  The relation between parameters cannot be expressed by a fixed limit and remains a check against
  the values read.
- Only send a value if the parameter was first read from the boiler, lies within the range and fits
  the related parameter; otherwise refuse and report the status.
- After every write, read the group back (`V?` or `V1`); "Schrijfstatus" reports Bevestigd or
  Mislukt (after a second read round). One write at a time, no write without a connection.
- No repeated writing from Home Assistant automations (parameter memory); let the entities write
  only on a manual change.

**Done when:** changing the DHW temperature 60 → 59 → 60 is confirmed after each step by `V?` and
the display. **Status 9 December 2026 (HRE 28/24 A, IC3 V2.56):** DHW temperature 55 → 54 → 55
(position 3, `V?`) and parameter O. 0 → 1 → 0 (position 38, `V1`) are both confirmed, within 0.6 s,
without any other byte changing. Not tried: positions 51 and 52, Tap comfort Off/On, and the refusal
of a dependent value on the boiler itself (tested on the PC: `tests/test_hre_write.cpp`).

## Phase 5 — Documentation

- README: HRE as the boiler family, with a link to the documentation index. Installation, the
  write variant and the NTC inputs are in separate documents.
- Build guide: X5 pinout and the voltage measurement; reference to the HRE test configuration.

## Test configuration

[intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml) sends `S?`, `S2`, `V?`, `V1`, `HN`,
`EN`, `REV` every 60 s (read commands only, no `P`, no test or reset commands) and logs all bytes in
both directions. Use the same `secrets.yaml` as in [03-installation.md](./03-installation.md).

```
uvx esphome run esphome/intergas-hre-probe.yaml
uvx esphome logs esphome/intergas-hre-probe.yaml --device <IP of the ESP>
```
