# Uncertainties

Per item: what is not established, why, the impact, and how to verify it. "High/medium/low" is the
impact on a safe, correct implementation.

What **is** established (from the official IDS v1.83): commands, the absence
of a checksum, byte offsets and bit positions of `S?`/`S2`/`HN`/`EN`, the parameter positions and
names of `V?`/`V1`, the write format `P`+position+value, the mapping operating code → label.

<!-- toc -->
**Contents**

- [O1 Burner control type and firmware version of the owner's boiler](#o1-burner-control-type-and-firmware-version-of-the-owners-boiler)
- [O2 Signal level on X5](#o2-signal-level-on-x5)
- [O3 Pinout orientation](#o3-pinout-orientation)
- [O4 Status bits that IDS does not decode](#o4-status-bits-that-ids-does-not-decode)
- [O5 Fault history and +1](#o5-fault-history-and-1)
- [O6 Units and scale](#o6-units-and-scale)
- [O7 Parameter J and newer parameters](#o7-parameter-j-and-newer-parameters)
- [O8 Writing](#o8-writing)
- [O9 33-byte replies](#o9-33-byte-replies)
- [O10 Operating codes outside the IDS list](#o10-operating-codes-outside-the-ids-list)
- [O11 Fault codes in byte 29](#o11-fault-codes-in-byte-29)
- [O12 Current budget of X5](#o12-current-budget-of-x5)
- [O13 Reliability of the IDS-derived data](#o13-reliability-of-the-ids-derived-data)
- [O14 Origin of the memory dumps](#o14-origin-of-the-memory-dumps)
- [O15 Calculation of the flow temperature](#o15-calculation-of-the-flow-temperature)
- [O16 Behaviour of the burner control on the Xtreme checksum byte](#o16-behaviour-of-the-burner-control-on-the-xtreme-checksum-byte)
- [O17 Sources that were unreachable or not examined](#o17-sources-that-were-unreachable-or-not-examined)
- [O18 Threshold for "no sensor"](#o18-threshold-for-no-sensor)
- [O19 Older HR boilers with a different reply format](#o19-older-hr-boilers-with-a-different-reply-format)
- [O20 Boiler from 2026: newer than all sources](#o20-boiler-from-2026-newer-than-all-sources)
<!-- tocstop -->

## O1 Burner control type and firmware version of the owner's boiler

- **What:** IC2 or IC3, and which software version.
- **Why:** the installation manual does not mention it. An HRE A is almost certainly IC3 (IDS
  product page: IC3 from 1-1-2013), but not confirmed. IDS v1.83 dates from 2015; burner controls from after 2015 may have fields or parameters that IDS does not know.
- **Impact:** high — `HN` variant, availability of `V1`, and whether the IDS layout still holds.
- **Verify:** read `REV` (`ic3…`/`ic2…` and `Vx.xx`); put all fields from the test round next to
  the display ([implementation-plan.md](./implementation-plan.md#verification-on-the-boiler)).
- **Status (December 2026):** done. `REV` of the owner's boiler (HRE 28/24 A) is
  `ic3mk1   *P210202*V2.56`, ROM checksums `8eb2714d` / `d15f2ea0`: IC3, software 2.56, so
  `HN` variant C, `V1` and `B?`/`B2` are available.

## O2 Signal level on X5

- **What:** 3.3 V or 5 V logic.
- **Why:** only known indirectly (IDS reference voltage IC2 5 V / IC3 3.3 V; field reports of a 5 V
  FTDI on an IC2 and a 3.3 V ESP on an HReco). A possible buffer on X5 is unknown.
- **Impact:** high — a wrong level gives no communication or, with 5 V on a 3.3 V input, possibly
  damage.
- **Verify:** measure according to [02-hardware.md](./02-hardware.md#measuring-on-the-boiler-before-connecting).
- **Status (November 2026):** measured on one HRE 28/24 A from 2026: TX, RX and V+ at rest 3.3 V.
  The level is therefore known for that boiler; that the boiler reads 3.3 V on RX as high has not
  yet been confirmed with communication. Other (older) boilers may have 5 V.

## O3 Pinout orientation

- **What:** which physical pin is TX/RX/V+/GND on the owner's boiler.
- **Why:** three sources are consistent, but a picture may be mirrored or drawn from the other
  side; Meewis reports that the Intergas manual labels TX and RX the other way round.
- **Impact:** high (swapping V+/GND).
- **Verify:** measure; the rule "V+ and GND in the column on the latch side, TX in the row of V+"
  stays valid under mirroring.
- **Status (November 2026):** on the measured HRE 28/24 A, GND is bottom-left with the latch on the
  left, as the rule predicts ([pinout](./02-hardware.md#pinout)). Because V+, TX and RX all
  measure 3.3 V, TX and RX are determined by position only; the probe has to confirm them.

## O4 Status bits that IDS does not decode

- **What:** byte 26 bit 5 (`alarm_status`), bit 6 (`ch_cascade_relay`); byte 28 bit 3
  (`ch_ot_disabled`), bit 4 (`low_water_pressure`), bit 6 (`burner_block`), bit 7 (`grad_flag`).
- **Why:** these names come from the VB code of Leo van der Kallen (Circuitsonline, 2016, with
  help from PE9SMS from an older IDS) and rixvet. IDS v1.83 does not decode them for the HRE.
- **Impact:** medium — wrong binary sensors in Home Assistant.
- **Verify:** log the bits during known situations (low pressure, anti-cycling time, OpenTherm off).
- **Observation (December 2026):** byte 27 of `S?` is not a fault flag as long as it is not 128,
  but it does vary: `0x20` with the burner on, `0x40` at rest; see protocol.md §4. Not named.

## O5 Fault history and +1

- **What:** whether an `EN` byte is the fault code or code − 1.
- **Why:** IDS shows `byte + 1` (0xFF → 0). Status byte 29 IDS uses without +1. Unknown whether
  IDS corrects here or contains an error.
- **Impact:** medium — the fault history could be shifted by one code.
- **Verify:** show the last fault according to manual §8.1 (appliance off, reset key) and compare
  with the first filled `EN` position.

## O6 Units and scale

- **What:** unit of the `S2` tap flow (probably l/min), gas meters and water meter (probably
  m³), `fan_pwm`.
- **Why:** IDS shows only numbers with labels without a unit.
- **Impact:** low.
- **Verify:** draw water at a known flow; compare the gas meter reading over a period with the
  gas meter of the house.
- **Observation:** Pluimvee ([B18](./sources.md#community-code)) divides the `HN` gas meters by
  11619.27 instead of 10000, after calibrating against the house meter. That is 0.86 × the IDS
  value. Whether other gas use (hob) is counted in it is not stated. His tap flow while drawing
  (1.7–5.7) fits l/min.

## O7 Parameter J and newer parameters

- **What:** where parameter **J** (CLV overpressure) from the manual is located; meaning of the
  values of `COMFORT_MODE` (position 1), `COMFORT_SET` (position 5, probably n.), `DHW_AT_NIGHT` and
  `CH_AT_NIGHT` (positions 6–7); position 31 of `V?` versus `DHW_GRADIENT_CONTROL` via `L`.
- **Why:** J is in none of the IDS lists; the other names are in IDS without a value table.
- **Impact:** medium for writing, low for reading.
- **Verify:** read the values in the service menu (code 15) and leave **without saving**
  (manual §7.2); change the tap comfort button and follow position 1.
- **Observation software 2.x:** positions 40, 42, 45 and 47 have values outside the range of the
  IDS list on IC3 V2.30 (dump in IDS 1.84, [B1b](./sources.md#b1b-intergas-diagnostic-software-ids-v184))
  and V2.56 (HRE 28/24 A, `P210202`) (50, 30, 2 and 5/0); see
  [protocol.md §8.2](./protocol.md#82-extended-parameters-ic3--position-31-via-l-3263-via-v1r).
  The meaning of those positions in software 2.x is unknown. The UK list "HRE Parameters version 9"
  (iC3, 2021) contains only the installer parameters, no positions.

## O8 Writing

- **What:** whether the burner control refuses values outside the range; whether a write takes
  effect immediately; wear of the parameter memory; behaviour at positions > 31.
- **Why:** `P` gets no reply. Field confirmation is limited to one user (BAS_esp, HReco,
  position 3 DHW temperature) and a short report from _fgj_.
- **Impact:** high.
- **Verify:** only after complete read verification; first a harmless user parameter (DHW
  temperature), change it by one step, restore it, and read `V?` back both times. Enforce the
  ranges in the firmware from manual §7.2.
- **Status (December 2026):** measured on an HRE 28/24 A (IC3 V2.56): DHW temperature
  55 → 54 → 55 (position 3, `V?`) and parameter O. 0 → 1 → 0 (position 38, `V1`) were both
  confirmed. The boiler applied the value within 0.6 s, accepted values within the range without
  complaint, and no other byte changed; that therefore also holds for a position above 31. Still
  open: positions 51 and 52, Tap comfort Off (0) and On (2) (Eco = 1 has been seen), whether the
  boiler refuses a value outside the range or outside the mutual relation (the firmware does not
  send those, so this is untested) and the wear of the parameter memory.

## O9 33-byte replies

- **What:** why IDS drops the first byte at 33 bytes; why the example replies of Meewis end in 0.
- **Why:** IDS gives no explanation; with Meewis it may be an artefact of his conversion.
- **Impact:** low — implement the same as IDS and log the occurrence.
- **Verify:** raw UART log of the test configuration.

## O10 Operating codes outside the IDS list

- **What:** codes the boiler can send but IDS does not name (e.g. for "LC" load control,
  summer mode Su/So/Et, heating up the exchanger "frost" vs. tap comfort).
- **Why:** IDS v1.83 knows 15 codes; the manual describes more display states.
- **Impact:** low — publish an unknown code as a number.
- **Verify:** log byte 24 during those states.

## O11 Fault codes in byte 29

- **What:** whether byte 29 uses the same numbering as the display (including 0.0 low pressure).
- **Why:** cannot be derived directly from IDS; IDS shows only "Fault <n>".
- **Impact:** medium.
- **Verify:** at the next fault compare display and byte 29.

## O12 Current budget of X5

- **What:** how much current X5 may deliver.
- **Why:** documented nowhere. One report of fault 2 when powering ESP + optocouplers
  (< 100 mA). Against that, Edwin Bontenbal ([B12](./sources.md#community-code)) designed his
  gateway to power a Wemos D1 mini from X5 with jumpers J4/J5, on an IC2. A measurement or
  long-term experience of that is not in his repo.
- **Impact:** medium — the adapter draws ≈ 10 mA; the ESP stays on its own supply.

## O13 Reliability of the IDS-derived data

- **What:** whether everything taken from IDS v1.83 (offsets, bit positions, parameter list,
  operating code list, field names) is correct for every boiler.
- **Why:** IDS is the only primary source. The field names and the order of the labels are plausible
  and consistent with the community sources, but have not been checked against every boiler type.
- **Measure:** the values used were cross-checked with the community sources
  ([sources.md](./sources.md#community-code)) and with one boiler; see
  [verification.md](./verification.md).
- **Impact:** low.

## O14 Origin of the memory dumps

- **What:** which appliance type belongs to dumps D1 (`1309d14637`, ic3mk1 V1.81) and D2
  (`1404s01060`, ic3mk2 V1.84).
- **Why:** the dumps are in the IDS 1.8 download from intergasstore.co.uk without explanation.
  D1 has h = 47 (manual: 28/24 A); D2 h = 45 (not in the current manual).
- **Impact:** low — only used as a plausibility check.

## O15 Calculation of the flow temperature

- **What:** whether bytes 2–3 are always (S1 + 2·S2)/3.
- **Why:** hypothesis of marcgk (Kombi Kompakt HR 36/30, 2006); matches on dump D2 within 0.1 °C
  (37.24 calculated vs. 37.15), not substantiated further.
- **Impact:** low — publish S1, S2 and the display value separately.

## O16 Behaviour of the burner control on the Xtreme checksum byte

- **What:** what an HRE does with the extra XOR byte that the Xtreme firmware (backup) sends
  after every command.
- **Impact:** only relevant if someone flashes the Xtreme firmware on an HRE; that is
  discouraged.

## O17 Sources that were unreachable or not examined

- `theintergasshop.co.uk/content/181-intergas-boiler-manuals`: 404; only an archive version
  (20-05-2026) was examined; Google Drive downloads from it were not used (same kind of files via
  intergasstore.co.uk and intergas-verwarming.nl).
- ~~RichieB2B/intergas-exporter~~: has since been read, see [B15](./sources.md#community-code); it confirms commands, 9600 baud and reply length 32 without a checksum.
- Domoticaforum link (Circuitsonline p. 4, "there are also ones with RS232 signals"): not examined.

## O18 Threshold for "no sensor"

- **What:** at which value a temperature field means a missing or open sensor.
- **Why:** IDS itself does not filter. Observed values for absent or unplugged sensors:
  −31.13 (Leo), −31.81 and −32.00 (marcgk), −34.81 (IDS test log), −50.81 (Pluimvee, HRE 24/18),
  −51.00 (Meewis).
  [esphome/hre_ids.h](../esphome/hre_ids.h) therefore publishes everything below −30 °C and 0x7FFF
  as "unknown".
- **Impact:** low; a real outside temperature below −30 °C would show as unknown.
- **Verify:** value of an unconnected S4/outside sensor in the log of the owner's boiler.

## O19 Older HR boilers with a different reply format

- **What:** a Kombi Kompakt HR 28/24 from 2006 answers `S?\r` with 52 bytes ([B17](./sources.md#b17-tweakers--intergas-cv-data-uitlezen)). An HR 36/30 from 2006 (B13, marcgk) did give 32 bytes with the known layout for S1/S2, and a Furimat HR did not react at all (2400 baud, 7E2). Which boilers give 32, 52 or no reply has therefore not been established.
- **Impact:** low for the HRE itself (IC2/IC3). Relevant for anyone trying this firmware on an older HR: the reply is rejected and "Verbinding ketel" stays off.
- **Official:** Intergas supports IDS for IC3 boilers from 1-1-2013; older HR(E) they read with a different USB read cable ([B6](./sources.md#b6-intergas-ids-product-page)).
- **Verify:** on a boiler that gives no valid reply, run the probe configuration ([intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml)) and keep the raw length and bytes of `S?`; compare them with the 52-byte examples in B17.

## O20 Boiler from 2026: newer than all sources

- **What:** the HRE is still in the Intergas price list in 2026
  ([Price list 2026](https://www.intergas-verwarming.nl/app/uploads/2026/02/Prijslijst-Intergas-Verwarming-01-01-2026-tot-en-met-31-12-2026.pdf):
  Kombi Kompakt HRE 24/18, 28/24, 36/30 and 36/48), so the product still exists. But all boilers in
  the sources are older: the `REV` replies and dumps carry codes that look like a date (not confirmed) from 2013 (`*P131024*`),
  2016 (`*P160422*`) and 2019 (`*P190517*`). No reply from a 2026 boiler is known.
- **Known:** IDS 1.83 (2021) and 1.84 (2018) know only IC2 and IC3, and the Intergas IDS page
  (EN version changed March 2026, NL version unchanged since 2018; see
  [B6](./sources.md#b6-intergas-ids-product-page)) also names only IC2/IC3. A changed
  page says nothing about a new generation. The [Intergas end-of-support page](./sources.md#b6b-intergas-end-of-support) (27-8-2026) names for the
  HRE still only IC3 (production 2008 – present) and knows no other CH boiler family than
  IC3 and ICX (Xtreme/Xclusive): a strong indication that an HRE from 2026 is still an IC3. Updates
  do go through the service engineer, so newer IC3 software is possible. There is no confirmation that a new production series still gives the same replies.
  [INFERENCE: an IC3 with newer software works, because all version thresholds are open-ended.]
- **Possible deviations:** new software version with a different byte layout; new parameters or
  fault codes (unknown codes are shown as "unknown"); a different X5 connection or
  signal voltage (which is exactly why the measurements in [02-hardware.md](./02-hardware.md) apply
  before connecting); a new hardware release that does not start with `ic3` (the firmware then treats it
  as IC2: fewer commands, no error message).
- **Impact:** high for the first connection, low afterwards. The firmware is read-only and
  rejects every reply that is not 32 (or 33) bytes long.
- **Measured (9 December 2026, HRE 28/24 A, IC3 V2.56, `*P210202*`):** `REV`, `S?`, `S2`, `V?`, `V1`,
  `HN` and `EN` all give 32 bytes without a checksum, in the layout of IDS 1.83. Only the extended
  parameters 40, 42, 45 and 47 deviate (see [O7](./uncertainties.md#o7-parameter-j-and-newer-parameters)).
  `CRC`, `B?`, `B2` and `L` have not yet been seen in the log.
- **Verify:** the first test round with [intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml):
  keep the `REV` reply (hardware release with date code and software version) and the length of
  every reply. The firmware now also logs a rejected reply as raw bytes (up to 64), so that a
  deviating format can be analysed.
