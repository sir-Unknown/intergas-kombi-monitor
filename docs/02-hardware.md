# Hardware: connecting to the HRE (X5)

The adapter from [01-build-guide.md](./01-build-guide.md) (2× 4N25, 2× BC337, LP2950-3.3, boiler side
powered from the boiler, ESP powered from its own USB charger) is electrically suitable for the HRE,
provided the X5 signal voltage is measured beforehand. This document describes what to check before
connecting and why the adapter is built the way it is.

<!-- toc -->
**Contents**

- [Connection X5](#connection-x5)
- [Pinout](#pinout)
- [Signal levels](#signal-levels)
- [Preparation while soldering](#preparation-while-soldering)
  - [Drawing: HRE with the ESP on the board](#drawing-hre-with-the-esp-on-the-board)
- [Bench checks](#bench-checks)
  - [Why the first measurement is needed](#why-the-first-measurement-is-needed)
- [Measuring on the boiler (before connecting)](#measuring-on-the-boiler-before-connecting)
- [Power supply](#power-supply)
- [ESP-specific points of attention](#esp-specific-points-of-attention)
- [Adapters in community projects](#adapters-in-community-projects)
<!-- tocstop -->

## Connection X5

| Property | Value | Source |
|---|---|---|
| Name | X5, "Computer interface" | HRE installation manual §10.2 (p. 78) |
| Connector | Molex Mini-Fit Jr 2×2 (same as ATX P4, same as X14 on the Xtreme) | rixvet README; Edwin Bontenbal (cable schematic "Molex 5557/5559"); Circuitsonline (NikNeem 2010) |
| Access | Pull the burner control forward; it tilts down | Installation manual §5.3 steps 1–5 |
| Danger | **230 V** on the burner control (connector X2) | Installation manual §10.2 |

The Molex housing (39-01-2040) and terminals from the Xtreme build therefore fit as well.

## Pinout

Three independent sources give the same layout:

| Source | Top-left | Top-right | Bottom-left | Bottom-right |
|---|---|---|---|---|
| Original repo (Xtreme X14, latch on the left, wire side) | +5 V | boiler TX | GND | boiler RX |
| [Edwin Bontenbal, IntergasCable.png](https://github.com/EdwinBontenbal/InterGasGateway/blob/main/Schematics/IntergasCable.png) (HRE X5; pin 1 TX, 2 RX, 3 GND, 4 +5V; photo with latch on the left) | 4 = +5 V | 1 = TX | 3 = GND | 2 = RX |
| [rixvet, connector-layout](https://github.com/rixvet/IntergasBoilerReader/blob/master/intergas-cw6-connector-layout.png) (Prestige CW6 X5; labels seen from the PC) | V+ | "Rx" (= boiler TX) | Gnd | "Tx" (= boiler RX) |

Rule that is independent of mirroring or viewing direction:

- **V+ and GND sit in the column on the latch side**, TX and RX in the other column.
- **Boiler TX is in the same row as V+**, boiler RX in the same row as GND.

Warning from Meewis (Circuitsonline, 11-12-2021): "in the Intergas manual TX and RX are swapped"
(translated). Labels "TX/RX" are therefore ambiguous (boiler or PC perspective). **Measuring comes
before pictures.**

![Pinout X5 with the latch on the left: V+ top-left, GND bottom-left, TX top-right, RX bottom-right](../images/connector-pinout-x5-hre.svg)

**Measured (November 2026) on an HRE 28/24 A from 2026:** with the latch on the left, GND is
bottom-left, in the column on the latch side. That fits the rule and all three sources
above. V+, TX and RX all measure 3.3 V, so only the position identifies TX and RX; the
[probe](../esphome/intergas-hre-probe.yaml) confirms them.

## Signal levels

| Observation | Source | What it says |
|---|---|---|
| IDS computes the reference voltage of IC2 with ×5/1024 and of IC3 with ×3.3/1024 | IDS v1.83 (CRC block, IC2 vs. IC3) | IC2 processor 5 V, IC3 processor 3.3 V (**derived**; X5 may be buffered) |
| IC2-HRE 28/24 (`ic2kknl01`) works with an FTDI TTL-232R-**5V** cable | snotneus (CO, 7-1-2022) | IC2 signals tolerate 5 V |
| HReco: ESP directly on X5, ESP powered from the "3.3 V of the X5 plug" (translated) | BAS_esp (CO, June and December 2025) | On (presumably) IC3 the signals are 3.3 V compatible |
| HRE adapter with LP2950 → 3.3 V on the boiler side, 4N25 + BC337 | Edwin Bontenbal (IC2), acfnews (HRE) | Same topology as 01-build-guide.md works on the HRE |
| "On the bottom 2 pins 5 V and GND; on the other two also 5 V with some junk" (translated) | melkman (CO, 2010, older HR) | Old burner controls: 5 V signals |
| Burner control contains PIC18F4520, can be driven with a MAX232 | Martin-B (CO, 2010) | 5 V microcontroller on old models |
| MAX3232 module (RS-232 levels) gave no communication; PL2303 TTL did | BAS_esp (CO, June 2025) | X5 is TTL, not RS-232 |
| Very old Kompakt HR (Furimat): 2400 baud 7E2, does not respond to `S?` | EmielA (CO, January 2022) | Not relevant for HRE A; but a reason why an old boiler does not answer |
| V+, TX and RX at rest each 3.3 V relative to GND, boiler in standby | Own measurement, HRE 28/24 A from 2026 (November 2026) | Signals 3.3 V; **V+ is also 3.3 V**, not the 5 V of the Xtreme and the older forum sources |

The installation manual (version 2025) describes the HRE ...A models with a modulating A pump.
Intergas supplies IDS for IC3 from appliances of 1 January 2013 (Intergas IDS product page).
An HRE A therefore almost certainly has an IC3 (**derived**; to be confirmed with `REV`).

## Preparation while soldering

Build according to [01-build-guide.md](./01-build-guide.md); the HRE step is in
[Block 1](./01-build-guide.md#block-1-power-boiler-side):

- C1 + **directly on the U2 OUT leg**, not on the "boiler 3.3 V" wire.
- **U2 OUT to the "boiler 3.3 V" wire via a separate bridge wire**, soldered at both ends.
  If the measurement on the boiler shows 5 V signals, you only move the U2 end of that
  bridge wire from OUT to IN. C1 stays on the output of U2 and the board does not have to
  be rebuilt.
- **Adapter already built** without a bridge wire: change nothing as long as boiler TX at rest measures ≈ 3.3 V.
  If you measure ≈ 5 V, interrupt the connection between U2 OUT and the "boiler 3.3 V" line and connect
  that line to U2 IN (+5 V). If C1 + was on the line, put it directly on U2 OUT. Then follow the
  5 V rule in [Measuring on the boiler](#measuring-on-the-boiler-before-connecting).

Otherwise unchanged: U1/U3 4N25, Q1/Q2 BC337, R2/R4 220 Ω, R1/R3 1 kΩ, C1 22 µF.

### Drawing: HRE with the ESP on the board

![Perfboard layout of the HRE adapter with the ESP32 on female headers and three NTC inputs](../images/adapter-perfboard-hre-x5-differences-from-xtreme.svg)

This drawing shows what differs from the Xtreme layout: what depends on the X5 measurement is in a
yellow ring. If X5 measures 3.3 V on V+, TX and RX (as on the measured HRE 28/24 A from 2026), use the
version without choices: [adapter-perfboard-hre-x5-3v3.svg](../images/adapter-perfboard-hre-x5-3v3.svg)
(bridge wire on U2 OUT, R1 1 kΩ, Block 6 with 3.3 V).

Same circuit and parts as in the [build guide](./01-build-guide.md), with the
HRE steps in it, the Joy-IT NodeMCU ESP32 (USB-C) flat on the board instead of loose
Dupont wires, and three optional NTC inputs. The board is divided into four quadrants:

| Quadrant | Content | Side |
|---|---|---|
| Top-left | U2, C1, Q1, R2, R1, cable to X5 | boiler |
| Top-right | R3, R4, Q2 | ESP |
| Bottom-right | ESP32 on female headers | ESP |
| Bottom-left | R5–R7 and a 6-pole screw terminal for the NTCs | ESP |

The isolation is therefore L-shaped: only U1 and U3 lie across it. The ESP sits with the antenna to
the left, four holes from the right edge, so that the whole ESP board including the USB-C fits
within the board. Top row: **TX2** (GPIO17) to Q2 B, **RX2** (GPIO16) to U1 pin 4 / R3, **GND** and
**3.3V**. Bottom row: only the NTC pins. Three wires cross (insulated wire, a small arc in the
drawing). The GND wire runs down to the left of the top header row and, like the
NTC wires, runs under the ESP; no wire runs through an unused header pin.

**Enclosure: one cable opening.** All cables go through one opening in the bottom wall of the box
(gland with multi-hole insert, or a slot with grommet), bottom-left, straight below the screw terminal:

| Cable | Route in the box |
|---|---|
| X5 to the boiler | Jacket fixed with a cable tie through two holes on the left edge of the board (strain relief), then along the left side to the opening; the cores run across the board to the four stubs |
| NTCs | Straight down out of the screw terminal |
| USB-C to the charger | Angled plug pointing down, along the right side and under the board to the opening; with a straight plug leave room for the plug and the cable bend |

The enclosure is drawn schematically, not to scale. Secure every cable inside the box
so that pulling on a cable does not reach the board or the screw terminal.

**NTCs (optional, can be added later).** The usual circuit for an NTC on the GND side:
supply GPIO → 10 kΩ → measuring point (ADC) → NTC → GND. NTC: 10 kΩ at 25 °C, B = 3435.
[intergas-hre-ntc.yaml](../esphome/intergas-hre-ntc.yaml) reads all three inputs, see
[05-ntc-inputs.md](./05-ntc-inputs.md).

| Terminal | Measuring pin | Resistor |
|---|---|---|
| NTC1 | GPIO33 (D33) | R5 |
| NTC2 | GPIO35 (D35) | R6 |
| NTC3 | GPIO34 (D34) | R7 |
| GND (3×, connected together) | ESP GND | — |

Supply of the dividers: **GPIO32** (D32), only on while measuring. All measuring pins are ADC1;
ADC2 does not work while Wi-Fi is on. This pin order keeps the wires under the ESP free
of crossings. `radiator_ntc` itself reads at most two inputs (`NUM_INPUTS = 2`) and stores the
calibration under one fixed key; for three inputs `intergas-hre-ntc.yaml` therefore uses the
standard ESPHome components `adc`, `resistance` and `ntc`, without 2-point calibration.

**Solder only after measuring X5** (yellow rings in the drawing):

| Part | At ≈ 3.3 V on TX | At ≈ 5 V on TX |
|---|---|---|
| U2 end of the bridge wire | on U2 OUT | on U2 IN |
| R1 | 1 kΩ | probably 2.2 kΩ; bench check boiler RX high ≥ 4 V |

**Do solder, but so that you can still swap them:** R2 and R4 (do not cut the legs short).
If Block 6 measures too low ([Block 6](./01-build-guide.md#block-6-bench-test-with-power)), they become
150 Ω.

**Do not solder:** the ESP itself. Solder two female headers (1 × 15, 2.54 mm pitch) and plug the
ESP into them; put the headers on the ESP first, then the row spacing is right by itself.

**Not on the parts list of 01-build-guide.md:** 2× female header 1 × 15; possibly 2× 150 Ω and
1× 2.2 kΩ; for the NTCs 3× 10 kΩ 1 % and a 6-pole screw terminal with 5.08 mm pitch (or three
2-pole ones side by side); for the enclosure a gland with multi-hole insert (or grommet),
cable ties and possibly an angled USB-C cable.

**Not in the boiler yet:** put the terminals in the Molex plug only after measuring X5, and
connect only when Blocks 5 and 6 are good.

## Bench checks

Carried out according to [01-build-guide.md § Block 5](./01-build-guide.md#block-5-checks-before-power) and
[§ Block 6](./01-build-guide.md#block-6-bench-test-with-power). Power the boiler side in Block 6 with the
voltage on X5 V+: **3.3 V** if V+ measures 3.3 V (as on the measured HRE 28/24 A), otherwise
5 V. In short:

| Measurement | Requirement | If it does not match |
|---|---|---|
| Boiler TX wire against "boiler 3.3 V" → voltage of GPIO16 relative to ESP GND | **≥ 2.5 V** | R2 220 Ω → 150 Ω |
| Loose GPIO17 wire (Q2 B) against ESP 3V3 → boiler RX wire relative to boiler GND | **≥ 2.5 V** | R4 220 Ω → 150 Ω |
| Continuity boiler GND ↔ ESP GND | no beep | look for a solder bridge |

### Why the first measurement is needed

| Quantity | Value | Source |
|---|---|---|
| ESP32 V<sub>IH</sub> | min. 0.75 × VDD = 2.475 V | Espressif ESP32 datasheet, table 5-3 |
| 4N25 CTR | min. 20 %, typical 50 % (at I<sub>F</sub> = 10 mA) | Vishay 4N25 datasheet |
| LED current U1 | Q1 as emitter follower on 3.3 V: V<sub>E</sub> ≈ 2.6 V → (2.6 − 1.2) / 220 Ω ≈ 6.4 mA | calculation |
| Output current U1 | 6.4 mA × 20 % ≈ 1.3 mA (minimum) to ≈ 3.2 mA (typical) | calculation |
| Voltage across R3 (1 kΩ) | 1.3 V (minimum CTR) up to saturation ≈ 3.3 V (typical) | calculation |

With a specimen with low CTR GPIO16 therefore does not reach the high threshold. With R2 = 150 Ω the
LED current becomes ≈ 9.3 mA (well below the 60 mA absolute maximum). The same holds in the other direction
(U3 → boiler RX); the bench measurement of the boiler RX wire covers that.

## Measuring on the boiler (before connecting)

Measure with the boiler **in standby, without heat demand**: room thermostat and radiator valves
temporarily low, tap comfort off, no hot water drawn. Do not use the "Off" position: whether X5 then
gives the same voltage is not known. Restore everything after measuring.

1. Unplug the boiler from the wall socket; tilt the burner control forward (§5.3).
2. Power the boiler again. **Measure on X5 only**; X2 carries 230 V.
3. Multimeter on **DC V** (20 V range). Find **GND**: black probe on one pin, red probe
   on the other three in turn. If all three are positive, the pin under the black probe is
   GND; if not, move the black probe to the next pin. Do not use the current setting (it shorts V+)
   or the Ω setting (not on a pin under voltage).
4. GND should be in the column on the latch side. If not: stop, the boiler then deviates
   from all sources.
5. The other pin in the same column is **V+**.
6. In the other column: **TX** is in the same row as V+, **RX** in the same row as GND. If
   V+, TX and RX measure the same voltage, only the position identifies TX and RX. Swapped gives no
   reply in the probe, but no damage thanks to the optocouplers.
7. Measure V+ and TX at rest (the boiler transmits only on request, so TX is high at rest):

| V+ | TX at rest | Action |
|---|---|---|
| ≈ 5 V | ≈ 3.3 V | Adapter as built (bridge wire on U2 OUT); the situation the sources lead you to expect |
| ≈ 3.3 V | ≈ 3.3 V | Adapter as built (bridge wire on U2 OUT, R1 1 kΩ); **measured on an HRE 28/24 A from 2026**. U2 gets 3.3 V on IN and works in dropout; the boiler side then gets ≈ 3.0–3.2 V (**derived** from the dropout of the LP2950 at a few mA, not measured). Block 6 with 3.3 V. If that does not reach 2.5 V: first R2/R4 to 150 Ω; if that does not help, the U2 end of the bridge wire to IN, so that the boiler side hangs directly on X5 V+ (as with Meewis and keesma) |
| ≈ 5 V | ≈ 5 V | U2 end of the bridge wire from OUT to IN. Then R1 probably 2.2 kΩ; **check on the bench** (Block 6, now with 5 V on the line) that boiler RX high reaches ≥ 4 V (Schmitt-trigger input of a 5 V microcontroller requires 0.8 × 5 V) before you connect |
| something else / unstable | | Do not connect; find out first |

A load test on V+ is not needed: the community adapters below also power their boiler side
from X5 V+, and BAS_esp powered a whole ESP from the 3.3 V of X5. The permissible current budget remains
undocumented (see [Power supply](#power-supply)).

8. Note the production year from the type plate (`******-yymm`, installation manual p. 3).

## Power supply

- **Never power the ESP from X5.** acfnews (CO, 26-8-2023): ESP + optocouplers from the 5 V of the HRE →
  boiler in fault 2 (= "S1 and S2 swapped", presumably due to a voltage dip on the
  sensor measurement). The boiler side of the adapter draws only the LED current of U1 (≈ 6–9 mA) plus the
  output current of U3 and ≈ 75 µA quiescent current of the LP2950 (TI datasheet).
- The permissible current budget of X5 is documented nowhere.

## ESP-specific points of attention

- rbohm (CO, August 2022) used a UART pin swap with the ESP8266 so that boot logging never goes to
  the boiler, and saw that an ESP8266 hanging directly on the boiler gets blocked at start-up.
  On an ESP32 the boot log goes via UART0 (GPIO1/3), not via UART2
  (GPIO16/17) (**derived**, not tested).
- Meewis placed a BC337 as emitter follower between ESP8266 TX and the optocoupler to prevent
  start-up problems; 01-build-guide.md already has that transistor (Q2).

## Adapters in community projects

Read from the schematics and code of the repositories (November 2026). None of them reports the
measured signal level of X5.

| Project | Boiler | Boiler TX → ESP | ESP → boiler RX | Boiler-side supply | ESP supply | Controller, pins |
|---|---|---|---|---|---|---|
| little-chef / this repo ([01-build-guide.md](./01-build-guide.md), same parts and schematic) | — | BC337 emitter follower (C on 3.3 V) → 220 Ω → 4N25; output 1 kΩ to GND | same mirrored | LP2950-3.3 from X5 V+ (on the measured HRE 28/24 A V+ is 3.3 V: U2 in dropout) | own USB | ESP32-WROOM-32 (NodeMCU-32S, or Joy-IT NodeMCU ESP32 USB-C), UART2 GPIO16/17 |
| Meewis (`intergas-esp8266.pdf`) | IC3 | BC337 emitter follower, **collector on X5 V+** → 220 Ω → 4N25; output 1 kΩ | BC337 emitter follower on 3.3 V → 220 Ω → 4N25; optocoupler collector on **X5 V+**, 1 kΩ to GND | no regulator: X5 V+ directly | LM117 → 3V3 from a separate "+V" supply on ESP ground; not connected to X5 V+ or X5 GND (supply itself not specified) | ESP-01, UART0 |
| Edwin Bontenbal (`InterGas.kicad_sch`, netlist read) | HRE IC2 | **Common emitter**: 68 kΩ base, LED + 220 Ω on 3.3 V; output 470 Ω | same mirrored | L78L33 from X5 +5 V; 100 nF / 10 nF | jumpers J4/J5 connect GND and +5 V to X5 (README: "run paricitair on the boiler x5 PCB connector (without external power)") | Wemos D1 mini, SoftwareSerial D6 (TX) / D7 (RX) |
| keesma (hand sketch + Wemos schematic) | Prestige CW6 | **Optocoupler LED directly from boiler TX** via 200–500 Ω; output 1 kΩ | 220–500 Ω → LED; optocoupler collector on X5 V+, 1 kΩ to GND | X5 V+ directly | HiLink 3.3 V | ESP8266, SoftwareSerial GPIO4 (RX) / GPIO5 (TX) |
| So871 | HRE 36/48 A / HReco | not documented | | | | ESP32, UART2 GPIO16/17 (same as the adapter in 01-build-guide.md) |
| Pluimvee | HRE 24/18 | no schematic in the repo | | | | Wemos D1 mini; Intergas2MQTT: RX on D7 (UART0 swapped, receive only), TX on D4 (UART1, transmit only); ESPHome version: GPIO1/3 with logger `baud_rate: 0` |
| rixvet | Prestige CW6 | FTDI TTL-232 5 V, without isolation | | V+ not connected | USB | Raspberry Pi |
| DereshBounce (B19, fork of rixvet) | Kombi Kompakt HRE 36/30 | FTDI TTL 5 V, without isolation | | Vcc not connected: "or the boiler will trip" | USB | Raspberry Pi 2B |

What follows from this for this adapter:

- **Topology confirmed.** On an HRE IC2 (Edwin) and an IC3 (Meewis) a 4N25 with a
  transistor in front and a 470 Ω–1 kΩ output resistor works. On a CW6 (keesma) the optocoupler works without
  transistor, directly from boiler TX. Boiler TX can thus deliver a few mA there.
- **Boiler RX high = X5 V+ (≈ 5 V) with Meewis and keesma.** Their boilers accept that. That 3.3 V
  also counts as high is shown by Edwin (IC2, via optocoupler) and BAS_esp (HReco, ESP directly on X5). On the
  measured HRE 28/24 A from 2026 boiler RX at rest is itself at 3.3 V; that this boiler accepts 3.3 V as high
  is therefore plausible (**derived**), but not yet confirmed with communication.
  Other boilers may have 5 V; that is why the bridge wire from
  [Preparation while soldering](#preparation-while-soldering) remains necessary.
- **Emitter follower or common emitter.** Edwin drives the LED with a switching
  transistor. With 68 kΩ the base current is ≈ (3.3 − 0.7) / 68 kΩ ≈ 38 µA. An LED current of ≈ 9 mA
  then requires h<sub>FE</sub> ≥ 240: a BC337-40 reaches that, but a BC337 or BC337-16 does not
  for certain. The emitter follower in 01-build-guide.md does not depend on h<sub>FE</sub>.
- **Pin numbering differs per source, the positions do not.** Meewis numbers 1 TX, 2 RX, 3 V+, 4 GND;
  Edwin 1 TX, 2 RX, 3 GND, 4 +5 V. Pluimvee reuses the picture of rixvet (PL2303 colours:
  white = "Rx", green = "Tx", black = GND, V+ not connected). All three fit the rule in
  [Pinout](#pinout).
- **Boot noise on ESP8266.** Pluimvee deliberately puts TX on D4 (UART1), because UART0 with pin swap puts TX on
  D8 and that pin must stay low at start-up. This problem does not exist with an ESP32 on
  UART2.
