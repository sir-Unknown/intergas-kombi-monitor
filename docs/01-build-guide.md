# Building the IDS adapter: a step-by-step guide

This guide is for people who want to build the adapter for an Intergas **Kombi Kompakt HRE** but are
new to electronics. It turns the [schematic](../images/adapter-schematic.png) into a perfboard layout,
explains every connection by component and pin number, and ends with the bench test and the plug.
The adapter circuit comes from the original
[intergas-xtreme-monitor](https://github.com/little-chef/intergas-xtreme-monitor) project; the layout,
the X5 handling and the HRE specifics here are new.

There is no PCB design in this repository (the `.kicad_pcb` file is empty), so this guide uses a
piece of perfboard (a prototyping PCB board: stripless, 2.54 mm grid). The boiler connector is **X5**
("Computer interface"). What this guide does not repeat: the pinout of X5, the signal levels and how to
measure them are in [02-hardware.md](./02-hardware.md); the first link test and the firmware are in
[03-installation.md](./03-installation.md).

Nothing here is supported by Intergas. X5 sits next to a connector with **230 V** (X2) on the burner
control board, and a wiring mistake on the boiler side can damage that board, so take the checks
seriously.

<!-- toc -->
**Contents**

- [How it works](#how-it-works)
- [Parts](#parts)
- [Know your parts](#know-your-parts)
- [Every connection, by component and pin](#every-connection-by-component-and-pin)
- [Wiring map](#wiring-map)
- [Before you solder: what depends on the X5 level](#before-you-solder-what-depends-on-the-x5-level)
- [Build it, one block at a time](#build-it-one-block-at-a-time)
  - [Block 1: power (boiler side)](#block-1-power-boiler-side)
  - [Block 2: boiler to ESP channel (top half)](#block-2-boiler-to-esp-channel-top-half)
  - [Block 3: ESP to boiler channel (bottom half)](#block-3-esp-to-boiler-channel-bottom-half)
  - [Block 4: the ESP headers and the boiler cable](#block-4-the-esp-headers-and-the-boiler-cable)
  - [Block 5: checks before power](#block-5-checks-before-power)
  - [Block 6: bench test with power](#block-6-bench-test-with-power)
- [Bench power](#bench-power)
- [The X5 plug](#the-x5-plug)
- [Next: link test and firmware](#next-link-test-and-firmware)
<!-- tocstop -->

## How it works

The adapter has two halves that never touch electrically:

- **Boiler side.** Powered by the boiler's own supply from X5 (pin V+). A small regulator (U2)
  turns that into the voltage for the boiler-side signals.
- **ESP side.** The ESP32 and its own USB power supply.

The two halves only talk through two **optocouplers** (4N25): a small LED and a light sensor in
one chip. One carries data from the boiler to the ESP, the other from the ESP to the boiler.
Because only light crosses between them, a fault on one side can't travel to the other.

Two rules follow from this, and they protect your boiler:

1. **Never connect the ESP32's 5V/VIN pin to anything on this board, and never power the ESP from
   X5.** The ESP gets its own USB power, also at the boiler.
2. **Nothing may bridge the gap between the halves** (no wire, solder blob or leg), except the
   two optocouplers.

## Parts

One table for the parts list and the shop. [Reichelt](https://www.reichelt.com/) sells the
electronic parts per piece, so you don't need assortment kits (order numbers as of October 2026).

| Ref | Qty | Part | Notes | Reichelt |
|---|---|---|---|---|
| U1, U3 | 2 | 4N25 optocoupler | 6-pin DIP | `4N 25`: [4N25](https://www.reichelt.com/nl/nl/shop/product/optocoupler-2509) |
| Q1, Q2 | 2 | BC337 NPN transistor | TO-92 | `BC 337-40 DIO`: [BC337-40](https://www.reichelt.com/nl/nl/shop/product/bipolaire_transistor_npn_45v_0_8a_0_625w_to-92-219126) |
| U2 | 1 | LP2950-3.3 regulator | TO-92, looks like the transistors | `LP 2950 ACZ3,3`: [LP2950-3.3](https://www.reichelt.com/nl/nl/shop/product/ldo-regelaar_vast_3_3_v_to-92-122756) |
| C1 | 1 | Electrolytic capacitor 22 µF, 10 V or more | has a + and a − leg | `RAD FC 22/25`: [22 µF / 25 V](https://www.reichelt.com/nl/nl/shop/product/elko_radiaal_22_f_25_v_105_c_lage_esr_5_x_7_mm_rm_2_5-84588) |
| R1, R3 | 2 | Resistor 1 kΩ | R1 becomes 2.2 kΩ if TX measures about 5 V, see [below](#before-you-solder-what-depends-on-the-x5-level) | `METALL 1,00K`: [1 kΩ](https://www.reichelt.com/nl/nl/shop/product/metaalfilmweerstand_1_00_k-ohm-11403) |
| R2, R4 | 2 | Resistor 220 Ω | keep two spare 150 Ω for the bench test | `METALL 220`: [220 Ω](https://www.reichelt.com/nl/nl/shop/product/metaalfilmweerstand_220_ohm-11627) |
| (spare) | 2 + 1 | Resistors 150 Ω and 2.2 kΩ | only used if the bench test or the X5 level needs them | – |
| J1 | 1 | Molex Mini-Fit Jr 2×2 housing | same type as on old ATX power supplies | `MOLEX 39012040`: [housing](https://www.reichelt.com/nl/nl/shop/product/molex-krimpbehuizing_-_mini-fit_jr_-_2x2-polig_-_bus-185702) |
| J1 | 4 (+1 spare) | Mini-Fit Jr female contact | crimp terminals | `MOLEX 39000039`: [contact](https://www.reichelt.com/nl/nl/shop/product/molex-krimpcontact_-_mini-fit_jr_-_bus-185722) |
| | 1 | Perfboard 100 × 100 mm | prototyping PCB board, 2.54 mm grid | `H25PR100`: [perfboard](https://www.reichelt.com/nl/nl/shop/product/breadboard_hardpapier_100x100mm-8270) |
| | 1 | ESP32 dev board | the map is drawn for a Joy-IT NodeMCU ESP32 (USB-C); any ESP32-WROOM-32 board with GPIO16/17 works (chip revision 3.1 or newer, see [03-installation.md](./03-installation.md#step-2-install-the-full-firmware)). Skip it if you already have one | `ESP32DEVKITC32E` or `DEBO JT ESP32-C`: [DevKitC (micro-USB)](https://www.reichelt.com/nl/nl/shop/product/ontwikkelbord_esp32-wroom-32e) or [USB-C](https://www.reichelt.com/nl/nl/shop/product/nodemcu_esp32_wifi-_en_bluetooth-module_usb-c_-395400) |
| | 2 | Female header 1×15, 2.54 mm | the ESP plugs in here and is not soldered | – |
| | 1 | Hook-up wire and a 4-core cable for X5 | | – |
| | 1 | USB power supply and cable for the ESP | any 5 V phone charger; never the X5 supply | – |

The schematic also shows an **RJ45** connector (an optional way to run the boiler cable over a
network cable). You don't need it. The optional sensors on the map (three NTC inputs, and the
DS18B20 alternative from the schematic) are described, with their parts, in
[05-ntc-inputs.md](./05-ntc-inputs.md).

## Know your parts

- **4N25.** Small black chip with six legs and a dot (or notch) at one end. The dot marks pin 1.
  Pins 1, 2, 3 run down the dot side; 4, 5, 6 come back up the other side, so pin 6 sits
  opposite pin 1.
- **BC337 and LP2950.** Both are small black "D" shapes with three legs. Read the tiny print on
  the flat face: `337` is a transistor, `2950` is the regulator. Hold one with the flat face
  toward you, legs down:
  - BC337: **C B E** (collector, base, emitter) left to right.
  - LP2950: **OUT GND IN** left to right.
- **Resistors.** Read the colour bands from the end where they are closest together. 1 kΩ is
  brown black black brown (then brown); 220 Ω is red red black black (then brown). If in doubt,
  measure on the Ω setting. Resistors have no direction.
- **22 µF capacitor.** It has a direction: the **long leg is +**, the side with the stripe is −.
  The wrong way round, it can pop.

## Every connection, by component and pin

This is the schematic as a list. Each row is one connection (a "net"): everything in the right
column gets wired together.

**Boiler side**

| Net | Connects |
|---|---|
| Boiler V+ (X5) | U2 IN |
| Boiler GND (X5) | U2 GND, C1 −, R1 (one end), U1 pin 2 |
| U2 output | U2 OUT, C1 + (directly on the leg) |
| Boiler 3.3 V | one end of the bridge wire (its other end goes to U2 OUT; to U2 IN if X5 TX measures about 5 V), Q1 C, U3 pin 5 |
| Boiler TX (X5, the boiler sends) | Q1 B |
| (Q1 to U1) | Q1 E, R2 (one end); R2 (other end), U1 pin 1 |
| Boiler RX (X5, the boiler receives) | U3 pin 4, R1 (other end) |

**ESP side**

| Net | Connects |
|---|---|
| ESP 3V3 | ESP "3V3" pin, U1 pin 5, Q2 C |
| ESP GND | ESP "GND" pin, U3 pin 2, R3 (one end) |
| GPIO16 (ESP receives, RX2) | U1 pin 4, R3 (other end) |
| GPIO17 (ESP sends, TX2) | Q2 B |
| (Q2 to U3) | Q2 E, R4 (one end); R4 (other end), U3 pin 1 |

**Not connected:** U1 pins 3 and 6, U3 pins 3 and 6.

**Why these parts.** The boiler's TX line and the ESP's GPIO17 can't drive an LED on their own,
so each one drives a transistor (Q1, Q2) that does it for them. R2 and R4 (220 Ω) set the LED
current to about 6 mA; the transistors need no extra base resistor in this circuit. R1 and R3
(1 kΩ) pull each optocoupler's output down to 0 V when its LED is off. Don't swap in larger
values: a larger R2/R4 means less LED current, and the 4N25 output is the weakest point of the
design. The one allowed change is a smaller R2 or R4 (150 Ω) when the bench test in
[block 6](#block-6-bench-test-with-power) reads too low
([02-hardware.md](./02-hardware.md#why-the-bench-test-needs-25-v) has the calculation).

## Wiring map

The board seen from the top, where the parts sit. Every brown dot is a solder joint; every
coloured line is one connection. Make each line with a piece of insulated wire, or bend one
part's leg over to its neighbour underneath and solder them together.

![Perfboard layout of the IDS adapter for the HRE with X5 at 3.3 V, with the ESP32 on the board](../images/adapter-perfboard-hre-x5-3v3.svg)

This map assumes X5 measures 3.3 V on V+, TX and RX (bridge wire on U2 OUT, R1 = 1 kΩ), like the
HRE 28/24 A from 2026 that was measured. If your boiler differs, or you have not measured yet, use the
[differences map](../images/adapter-perfboard-hre-x5-differences-from-xtreme.svg): it marks with a
yellow ring everything that depends on the X5 level.

Note that **U3 is turned around** compared to U1 (its dot is at the bottom-right), and **Q2's
flat face points up** while Q1's points down. That keeps the wires short.

**Layout.** The board is divided into four quadrants:

| Quadrant | Content | Side |
|---|---|---|
| Top-left | U2, C1, Q1, R2, R1, cable to X5 | boiler |
| Top-right | R3, R4, Q2 | ESP |
| Bottom-right | ESP32 on female headers | ESP |
| Bottom-left | R5–R7 and a 6-pole screw terminal for the NTCs (optional) | ESP |

The isolation is therefore L-shaped: only U1 and U3 lie across it. The ESP sits with the antenna to
the left, four holes from the right edge, so that the whole ESP board including the USB-C fits
within the board. Top row of the headers: **TX2** (GPIO17) to Q2 B, **RX2** (GPIO16) to U1 pin 4 / R3,
**GND** and **3.3V**. Bottom row: only the NTC pins. Three wires cross (insulated wire, a small arc in
the drawing). The GND wire runs down to the left of the top header row and, like the NTC wires, runs
under the ESP; no wire runs through an unused header pin.

**Enclosure: one cable opening.** All cables go through one opening in the bottom wall of the box
(gland with multi-hole insert, or a slot with grommet), bottom-left, straight below the screw terminal:

| Cable | Route in the box |
|---|---|
| X5 to the boiler | Jacket fixed with a cable tie through two holes on the left edge of the board (strain relief), then along the left side to the opening; the cores run across the board to the four stubs |
| NTCs | Straight down out of the screw terminal |
| USB-C to the charger | Angled plug pointing down, along the right side and under the board to the opening; with a straight plug leave room for the plug and the cable bend |

The enclosure is drawn schematically, not to scale. Secure every cable inside the box so that pulling
on a cable does not reach the board or the screw terminal.

## Before you solder: what depends on the X5 level

X5 is a 3.3 V interface on the HRE 28/24 A (2026) that was measured, including the supply pin V+;
older sources describe 5 V. Measure your boiler **before you connect** it
([02-hardware.md](./02-hardware.md#measuring-on-the-boiler-before-connecting) explains how and what
each result means). Only two parts of the build depend on the result:

| Part | V+ about 3.3 V or 5 V, TX about 3.3 V | TX about 5 V |
|---|---|---|
| U2 end of the bridge wire (U2 OUT to the boiler 3.3 V wire) | on U2 **OUT** | on U2 **IN** |
| R1 | 1 kΩ | probably 2.2 kΩ (check on the bench: boiler RX high ≥ 4 V) |

Anything else (V+, TX, RX not plausible or unstable): don't connect; find out why first.

Build in a way that lets you change this afterwards without rebuilding (this is Block 1): C1 +
directly on the U2 OUT leg, and the connection from U2 to the boiler 3.3 V wire as a separate,
short bridge wire soldered at both ends. If you cannot measure yet, solder everything except the
U2 end of the bridge wire and R1 (the yellow rings in the differences map). Do solder R2 and R4 but
don't cut their legs short: they may have to become 150 Ω.

If your adapter was already built without a bridge wire, change nothing while boiler TX at rest
measures about 3.3 V. If it measures about 5 V, interrupt the connection between U2 OUT and the boiler
3.3 V line, connect that line to U2 IN and put C1 + directly on U2 OUT.

## Build it, one block at a time

Build and test in this order, so a mistake shows up early.

### Block 1: power (boiler side)

- [ ] Place **U2 (LP2950)** near the left edge, flat face toward the bottom edge of the board, so
  its legs read OUT, GND, IN from left to right. Double-check before soldering: soldering it
  rotated puts the supply on its output and it won't work (an easy mistake to make).
- [ ] Place **C1** just below U2: long leg (+) to OUT (bend the leg over to the U2 OUT leg
  underneath the board, not to the boiler 3.3 V wire), striped leg (−) to GND.
- [ ] Make the **bridge wire** from U2 OUT to the boiler 3.3 V wire as one separate short wire,
  soldered at both ends (see [above](#before-you-solder-what-depends-on-the-x5-level); if you have
  not measured X5 yet, leave the U2 end open).
- [ ] Run the **boiler 3.3 V** wire from the bridge wire along the left edge. Its ends go to Q1 C
  and U3 pin 5 later.
- [ ] Run the **boiler GND** wire from U2 GND to the right. Its ends go to U1 pin 2 and R1 later.
- [ ] Solder two short temporary test wires: one next to U2 IN (V+), one onto the GND wire.
- [ ] **Test:** feed 5 V into those two wires (see [Bench power](#bench-power)). A multimeter
  between U2 OUT and GND should read about **3.3 V**. If it reads 5 V or 0 V, U2 is probably the
  wrong way round. If your X5 V+ is 3.3 V, U2 will sit in dropout there and the boiler side gets a
  little less than 3.3 V (about 3.0 to 3.2 V, **derived**, not measured); block 6 shows whether
  that is enough.

### Block 2: boiler to ESP channel (top half)

- [ ] Place **U1** across the middle, dot at the top-left. Solder all six pins (pins 3 and 6 stay
  unconnected, but soldering them holds the chip).
- [ ] Place **Q1 (BC337)** left of U1, flat face toward the bottom edge: C, B, E from left to
  right. Connect **C** to the boiler 3.3 V wire.
- [ ] Place **R2 (220 Ω)** between Q1 and U1. Join Q1 **E** to R2, and R2's other end to
  **U1 pin 1**. Don't cut its legs short: it may have to be replaced by 150 Ω.
- [ ] Connect **U1 pin 2** to the boiler GND wire.
- [ ] On the ESP side, place **R3 (1 kΩ)** below U1's right side. Connect **U1 pin 4** to R3's
  top end; a wire will go from there to ESP GPIO16.
- [ ] Connect **U1 pin 5** to the ESP 3.3 V wire (it runs along the top and down the right edge,
  to Q2 later).

### Block 3: ESP to boiler channel (bottom half)

- [ ] Place **U3** across the middle, **the other way round**: dot at the bottom-right, so pin 1
  is the bottom-right pin. Solder all six pins.
- [ ] Place **R1** left of U3 (1 kΩ; 2.2 kΩ if TX measures about 5 V, wait with the final value if
  you have not measured yet). Join one end to **U3 pin 4**, the other to the boiler GND wire.
- [ ] Connect **U3 pin 5** to the boiler 3.3 V wire.
- [ ] On the ESP side, place **R4 (220 Ω)** right of U3, and **Q2 (BC337)** right of it with
  its **flat face toward the top edge**, so its legs read E, B, C from left to right. Join
  U3 pin 1 to R4, and R4 to Q2 **E**. Don't cut R4's legs short either.
- [ ] Connect Q2 **C** to the ESP 3.3 V wire.
- [ ] Connect **U3 pin 2** to R3's bottom end with the ESP GND wire.

### Block 4: the ESP headers and the boiler cable

- [ ] **Don't solder the ESP itself.** Push the two female headers (1×15) onto the ESP's pins, put
  the whole thing into the board, and solder only the headers. That way the row spacing is
  right by itself. Then pull the ESP out again until the checks are done.
- [ ] Four connections to the headers: **ESP 3.3 V wire to "3V3"**, **ESP GND wire to "GND"**,
  **U1 pin 4 / R3 to "16"** (may be labelled RX2), **Q2 B to "17"** (may be labelled TX2).
  Leave the ESP's 5V/VIN pin unconnected. Lay the GND wire before the ESP goes in: it runs under
  the ESP.
- [ ] The boiler cable, one wire per signal: **V+ to U2 IN**, **GND to the boiler GND wire**,
  **TX to Q1 B**, **RX to U3 pin 4 / R1**. Write down your colours. Remove the temporary test
  wires from block 1. Fix the cable jacket to the board with a cable tie through two holes, so a
  pull can't reach the joints.

### Block 5: checks before power

- [ ] Look underneath with good light: no solder blobs joining neighbouring holes, especially
  between the two halves.
- [ ] Multimeter on continuity (beep): boiler GND to ESP GND must **not** beep. Boiler V+ and
  boiler 3.3 V to anything on the ESP side must **not** beep.
- [ ] Within each side, all points of one net beep to each other (for example all boiler GND
  points).

### Block 6: bench test with power

This checks that each optocoupler passes a clear high level (at least 2.5 V), before anything touches
the boiler. Feed the voltage you measured on X5 V+ into the boiler cable's **V+ and GND** wires (see
[Bench power](#bench-power)); on a boiler with 3.3 V on V+ that is 3.3 V, so the test covers the
lower supply. Power the ESP32 from its own USB cable (no firmware needed). Disconnect the wire on
ESP pin **17** for this test.

- [ ] Touch the **TX cable wire** (Q1 B) to the **boiler 3.3 V** wire. Measure **ESP pin 16**
  against ESP GND: it must read **at least 2.5 V**. Touch TX to **boiler GND** instead: about 0 V.
  If it stays below 2.5 V, replace **R2** (220 Ω) with **150 Ω**.
- [ ] Touch the loose **pin 17 wire** (Q2 B) to **ESP 3V3**. Measure the **RX cable wire** (U3
  pin 4) against **boiler GND**: at least 2.5 V (at least 4 V if the boiler runs at 5 V). Touch it
  to ESP GND instead: about 0 V. If it stays below 2.5 V, replace **R4** (220 Ω) with **150 Ω**.
- [ ] If R2/R4 at 150 Ω don't help on a 3.3 V boiler, move the U2 end of the bridge wire from OUT
  to IN: the boiler side then hangs directly on X5 V+.
- [ ] Reconnect pin 17, remove the bench power wires, and repeat the beep test from block 5.

## Bench power

For the bench tests the boiler side needs the voltage that X5 V+ will have (3.3 V on the measured
HRE, otherwise 5 V) on its V+ and GND wires. Best is a second USB charger with an old USB cable cut
open (red is +5 V, black is GND) for 5 V. If you don't have one, or you need 3.3 V, you can
borrow 5V or 3V3 and GND from the ESP32's own pins with two jumper wires, **only on the bench**:
remove them before the adapter goes near the boiler, because they bridge the isolation.

## The X5 plug

Crimp one terminal per wire and push them into the Molex housing until they click. Put the terminals
in the housing only after the X5 measurement, and connect the plug only after blocks 5 and 6 pass.
Hold the plug with its **latch on the left**, looking at the side where the wires go in:

| Position | Signal | On the board |
|---|---|---|
| top-left | V+ | U2 IN |
| bottom-left | GND | boiler GND wire |
| top-right | TX (boiler sends) | Q1 B |
| bottom-right | RX (boiler receives) | U3 pin 4 / R1 |

This is the layout measured on an HRE 28/24 A from 2026. Do **not** rely on it blindly: identify the
pins by measuring, see [02-hardware.md](./02-hardware.md#pinout) for the pinout and the
rule that holds however you look at the plug. Swapped TX and RX give no reply but do no harm.

## Next: link test and firmware

Test the link with the read-only probe, then install the full firmware:
[03-installation.md](./03-installation.md).
