# Optional: three NTC inputs

Back to the [documentation index](./README.md).

The adapter has three optional NTC inputs, for example for temperatures on the heating pipes. They live
on the ESP side of the board (bottom-left quadrant of the
[wiring map](./01-build-guide.md#wiring-map)) and are read by
[esphome/intergas-hre-ntc.yaml](../esphome/intergas-hre-ntc.yaml), which uses only standard ESPHome
components.

<!-- toc -->
**Contents**

- [Parts](#parts)
- [Wiring](#wiring)
- [Configuration](#configuration)
- [Alternative: DS18B20 sensors](#alternative-ds18b20-sensors)
<!-- tocstop -->

## Parts

| Qty | Part | Notes |
|---|---|---|
| 3 | NTC sensor, 10 kΩ at 25 °C, B = 3435 | used: [NTC temperature sensor G12/G18, pipe-clamp type](https://nl.aliexpress.com/item/1005006046162256.html) (AliExpress), variant **G18, 10K**. Any NTC with 10 kΩ and B = 3435 works; for another B value change `b_constant` in `esphome/intergas-hre-ntc.yaml` |
| 3 | Resistor 10 kΩ, 1 %, metal film (R5–R7) | the same series as R1/R3 in the build guide |
| 1 | 6-pole screw terminal, 5.08 mm pitch | or three 2-pole ones side by side |

Reichelt does not sell this clamp-on probe with cable. The closest it has is the bare glass NTC element
[VARIOHM ENTC-G1B-10K3435-1](https://www.reichelt.com/nl/nl/shop/product/thermistor_ntc_-40_tot_250_c_-350473)
(`ENTC-10K3435-1`: 10 kΩ, ±1 %, "3435" in the type number): it has no housing or cable, so you would have to
mount and insulate it yourself.

## Wiring

The usual circuit for an NTC on the GND side, per input: supply GPIO → 10 kΩ → measuring point (ADC) →
NTC → GND.

| Terminal | Measuring pin | Resistor |
|---|---|---|
| NTC 1 | GPIO33 (D33) | R5 |
| NTC 2 | GPIO35 (D35) | R6 |
| NTC 3 | GPIO34 (D34) | R7 |
| GND (3×, connected together) | ESP GND | — |

The supply of the three dividers is **GPIO32** (D32), only on while measuring (every 10 s, 200 ms) to avoid
self-heating. All measuring pins are ADC1; ADC2 does not work while Wi-Fi is on. This pin order keeps the
wires under the ESP free of crossings. The NTC cables leave the box straight down out of the screw terminal
([enclosure](./01-build-guide.md#wiring-map)).

## Configuration

Add the package next to the main configuration in `config/esphome/intergas-hre-monitor.yaml`:

```yaml
<<: !include intergas-kombi/esphome/intergas-hre-monitor.yaml
packages:
  ntc: !include intergas-kombi/esphome/intergas-hre-ntc.yaml
```

With the read-write variant use the `packages:` form for everything:

```yaml
packages:
  hre: !include intergas-kombi/esphome/intergas-hre-monitor-rw.yaml
  ntc: !include intergas-kombi/esphome/intergas-hre-ntc.yaml
```

This gives the sensors `NTC 1 (GPIO33)`, `NTC 2 (GPIO35)` and `NTC 3 (GPIO34)`. There is no
calibration: the readings are as accurate as the NTCs and the 10 kΩ resistors. The standard ESPHome
components `adc`, `resistance` and `ntc` are used, because the external `radiator_ntc` component reads at
most two inputs and stores its calibration under one fixed key.

## Alternative: DS18B20 sensors

The schematic has an optional block with three DS18B20 one-wire temperature sensors instead. They live on
the ESP side too: the sensors share one bus, each sensor's VDD to ESP 3V3, GND to ESP GND and DQ (data)
to **GPIO27**, with a single 4.7 kΩ resistor between DQ and 3V3. Enable them in the commented one-wire
block at the end of [intergas-hre-monitor.yaml](../esphome/intergas-hre-monitor.yaml). The perfboard
map has no room for this block; it is meant for the NTC inputs.
