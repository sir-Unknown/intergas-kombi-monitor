# Sources

Reliability classes:

- **Primary** — official Intergas software; behaviour straight from the code.
- **Official document** — Intergas manual or dealer document.
- **Community code** — working third-party code, often tested on a single boiler.
- **Forum** — observation or claim of a user.
- **Measurement** — own multimeter measurement on one boiler.

<!-- toc -->
**Contents**

- [Primary sources](#primary-sources)
- [Official documents](#official-documents)
- [Community code](#community-code)
- [Forums](#forums)
- [Measurements](#measurements)
- [Datasheets](#datasheets)
- [Repository](#repository)
<!-- tocstop -->

## Primary sources

### B1 Intergas Diagnostic Software (IDS) v1.83

- **Class:** primary. Official download from Intergas (confirmed by the user: downloaded via the
  Intergas link).
- **URL:** <https://www.intergas-verwarming.nl/app/uploads/2021/02/ids-v1.83.zip> (reached via an
  Intergas mail link; redirects to this URL).
- **SHA-256 zip:** `e6f3006bbcc6da11c848112b153ae084d1d99c2d95b58e205b52a428a6df02a2`
- **SHA-256 `IDS.exe`:** `9f76e7101b0e22618d24f5cc5d2033ccbedc13c5ad02366b69ac6bd149112dda`
  (`IDS Win32 V1.83/IDS.exe`). The zip also contains a variant `BDS Win32 V1.83/IDS.exe` (not
  compared further) and the USB cable driver (FTDI CDM 2.04.06).
- **Used for:** commands, byte layout, decoding, write format and timing of the serial interface;
  IC2/IC3 detection, version thresholds, `HN` variant; the extended parameter list (position,
  default, min, max, name); field names (NL/EN) and the mapping of operating codes to labels.

### B1b Intergas Diagnostic Software (IDS) v1.84

- **Class:** primary, but origin not officially confirmed: Google Drive file
  (`1tVNWh7s8zMSbDaJpdOmLinMk5EoUVSJd`, the link of the "IDS 1.84 Software (20 MB .zip)" in the
  archive version of theintergasshop.co.uk, B7). The zip contains `Intergas IDS Win32 V1.84/IDS.exe`
  and reports itself as 1.84.
- **SHA-256 zip:** `1a5de3e58a8e20acd4120009ff8e7baff1cfc3666aca4cd9e71a3da6375713e8`
- **SHA-256 IDS.exe:** `369959be1ff59d88d7b13969ee38371ec715366ec7ffebd125c444324da6984b`
- **Comparison with v1.83 (B1):** the communication behaviour is identical; the differences are
  cosmetic: presentation of labels (spaces, column width), a typo fixed in the memory dump file,
  dumps in a separate folder, and shifted index numbers in the translation table. No command,
  field layout or version threshold is different; the analysis in [protocol.md](./protocol.md)
  therefore holds for 1.83 and 1.84.
- **Example dump:** `memory_1606e08200_04-04-2018 12-49.txt` (folder `memory_dumps`), a real IC3:
  `ic3mk1   *P160422*`, **software V2.30**, ROM checksums `d5232adc` / `a15f5ea0`, 75 °C max. CH,
  parameter 3 = 99, water meter 0. The decoder processes this reply correctly (version `V2.30`,
  IC3, all IDS thresholds met). IC3 therefore also occurs with 2.x version numbers. The dump also contains the
  extended parameters (`Param31`–`Param63`, without names); positions 40, 42, 45 and 47 fall outside
  the range of the IDS list (see [protocol.md §8.2](./protocol.md#82-extended-parameters-ic3--position-31-via-l-3263-via-v1r)). The verification
  ([verification.md](./verification.md)) already covered IC3 versions from 0.99 to 3.x.

### B2 IDS 1.8 (dealer download)

- **Class:** primary (older build); used for comparison and for the memory dumps.
- **URL:** <https://img1.wsimg.com/blobby/go/b12ed59b-2083-4ff0-b97a-e6e57cbba677/downloads/IDS%201.8-20170509T111851Z-001.zip?ver=1772614120768>
  via <https://intergasstore.co.uk/downloads>
- **SHA-256 zip:** `0cf3c3a93cb575f3ee960ca7c3af5e32f3e7baf4dfae021f200bdd9729e938da`
- **SHA-256 `IDSprog.exe`:** `ec883ff1addafa4c6943c1f16f20990ea3d6c33b68e2fff8bba7c4bdaee86854`
- **Findings:** communication behaviour identical to v1.83. The extended parameter list differs
  only in that v1.83 adds positions 61 and 62. The operating code list is identical.
- **Extra contents:** two IC3 memory dumps, used as a plausibility check:
  - **D1** `memory_1309d14637_17-06-2015 10-19.txt`: `ic3mk1 *P130213*`, V1.81
  - **D2** `memory_1404s01060_27-05-2015 17-21.txt`: `ic3mk2 *P131024*`, V1.84

  Also a folder `IDS Win32 V1.72 UK` and a test log `datainput-il.txt` from 2009.

### B3 IDS X Range 1.05 (ICX)

- **Class:** primary for the X range (Xtreme/Xclusive); **not** for the HRE.
- **URL:** <https://img1.wsimg.com/blobby/go/b12ed59b-2083-4ff0-b97a-e6e57cbba677/downloads/IDS_ICXbeta_softwar%201.05_2018.zip?ver=1772614120768>
- **SHA-256:** `18555a2024680d8e3dd0d017be85f38a66d69da6cc06ca3a5ff87700b21eff54`
- **Findings:** the X range software adds an XOR checksum by default (`REV` without).
  Commands `S?`, `S2`, `D2`, `REV`, `REW`, `CRC`, `H<n>`, `E<n>`, `B?`, `B1`, `V<n>`, `Q<n>`
  (write block), `P`, `G0`/`G1`, `Z0`/`Z1`, `RDP`, `I<n>`, `W<n>`, `N<n>`, plus thermostat and
  outside temperature override. This is the protocol of the Xtreme firmware in `backup/xtreme`.

## Official documents

### B4 Installation manual Kombi Kompakt HRE 24/18 A – 36/48 A

- **URL:** <https://www.intergas-verwarming.nl/app/uploads/2018/01/88557809-Installatievoorschrift-Kombi-Kompakt-HRE.pdf>
- **SHA-256 (downloaded November 2026):** `65b66db2102911e96d40f1f21b0dc6939ace933e9d72e19f3d42ac7ac66d8bf9`; © 2025.
- **Used:**
  - §2.5 IDS
  - §2.6 test programs (L/h/H)
  - §3 components (S1, S2, S3, S5 flow sensor, S7 pressure sensor)
  - §5.3 opening the burner control, X4 connections
  - §7.1 ranges CH 30–90 °C and DHW 40–65 °C
  - §7.2 parameter table with factory values
  - §8.1 showing the last fault
  - §8.2 fault codes
  - §10.2 X2 230 V, X4, **X5 "Computer interface"**
  - p. 3 type plate

### B5 HRE Parameters version 6 (JDL, 14-02-2020), "Intergas boilers iC3 PCB"

- **Class:** dealer document (UK).
- **URL:** <https://img1.wsimg.com/blobby/go/b12ed59b-2083-4ff0-b97a-e6e57cbba677/downloads/HRE%20Parameters%20version%206%20jdl%2014.02.2020.pdf?ver=1772614120669>
- **SHA-256:** `dd1d8c37b58a0f15af84786102d846a8db81eb8de85194cb6a48c78d2bda3bc1`
- **Used:**
  - Parameter list iC3 with ranges: 3., 5., c., L, n., O., o., o., P., q, r
  - Fault codes 0, 0.0, 1, 2, 4, 5, 6, 8, 10–14, 20–27, 29, 30
- **Note:** UK default values differ from the NL manual (e.g. E = 40, 5. = 80).

### B6 Intergas IDS product page

- **URLs:** <https://www.intergas-verwarming.nl/zakelijk/producten/ids/> (NL, last changed
  19-2-2018) and <https://www.intergas-verwarming.nl/en/trade/products/ids/> (EN, changed
  9-3-2026). Both read in November 2026.
- **Used:** IDS is meant to read an IC2 and/or IC3 burner control of a Kombi Kompakt HRE or
  HReco. Under "Suitability" it says that the set was put together for boilers with an
  **IC3**: Kombi Kompakt HR(E) from 1 January 2013 and all HReco. "For reading the
  other Kombi Kompakt HR(E) boilers" (translated) Intergas refers to the **USB read cable
  burner control**, a different tool.
- **Reading:** officially IDS is therefore for IC3 (from 2013). That an IC2 (`ic2kknl01*P100331*`, B13)
  does answer follows from the forum sources, not from Intergas. Boilers from before 2013 fall outside
  the official support, which fits the 52-byte reply of an HR from 2006 (B17,
  [O19](./uncertainties.md#o19-older-hr-boilers-with-a-different-reply-format)).

### B6b Intergas "End of support"

- **URL:** <https://www.intergas-verwarming.nl/consument/end-of-support/> (last updated
  27-8-2026; read November 2026).
- **Used:**
  - **HRE / HREco (IC3): produced 2008 – present**, status supported. For CH boilers Intergas
    names only two burner control families: IC3 (HRE/HREco) and ICX (Xtreme/Xclusive, 2017 –
    present). No newer generation is mentioned.
  - Boiler updates go "via Intergas service engineer" (translated), so field updates of the
    burner control software exist and the software version in a boiler need not
    match the production date (cf. the IC3 with `V2.30` in B1b).
  - The HRE itself has no internet connection; only indirectly via the RF gateway (see `B?`/`B2`,
    the RF info block in [protocol.md](./protocol.md)). Gateway V1 (2013–2018) and V2 (2017–2025) have
    expired; Gateway V3 and an LTE gateway are from 2026.
- **Deviation:** the table names the HRE as IC3 from 2008, whereas [B6](#b6-intergas-ids-product-page)
  names IC3 from 2013 and an HRE 28/24 from 2010 had an IC2 (B13). The table is probably
  simplified; the type follows from the `REV` reply.

### B7 theintergasshop.co.uk — Intergas boiler manuals

- **URL:** <https://theintergasshop.co.uk/content/181-intergas-boiler-manuals> — **404** when
  checked (November 2026).
- **Archive:** <http://web.archive.org/web/20260520075658/https://theintergasshop.co.uk/content/181-intergas-boiler-manuals>
  links to "IDS 1.84 Software" and "IDS X Range Software" on Google Drive. Those downloads were not
  used; the same kind of files come from B1–B3.

## Community code

| # | Source | Boiler | Used | Agreement with IDS |
|---|---|---|---|---|
| B8 | [keesma/Intergas-Central-Heating-Monitor-Homie](https://github.com/keesma/Intergas-Central-Heating-Monitor-Homie) (`src/homie_ch_intergas_reader.ino`) | Prestige CW6 | `S?\r` without checksum, 32 bytes, flow = bytes 2–3, t2 = 4–5 | Complete |
| B9 | [rixvet/IntergasBoilerReader](https://github.com/rixvet/IntergasBoilerReader) (was rickvanderzwet) | Prestige CW6 | X5 pinout picture; 9600 8N1; bit names bytes 26/28 including non-IDS bits | Temperature labels t1–t6 consecutive on bytes 0–11 **deviate** from IDS; operating codes 51/204 swapped |
| B10 | [Meewis/ESP8266_MQTT_INTERGAS](https://github.com/Meewis/ESP8266_MQTT_INTERGAS) (`.ino`, `Command_Sxx`, `command_REV.txt`, `intergas-esp8266.pdf`) | Intergas, type not stated (IC3: REV bytes = `ic3mk1 *P190517*V2.53`) | Example replies without checksum; raw pass-through; adapter schematic (see [02-hardware.md](./02-hardware.md#adapters-in-community-projects)) | Yes. The ASCII translation "ic2mk0" in his forum post does not match his own bytes |
| B11 | [So871/intergasHrE-esphome-reader](https://github.com/So871/intergasHrE-esphome-reader) | HRE 36/48 A / HReco 40 (IC3) | ESPHome variant of this repo for the HRE: `S?`, `S2`, `V?`, `HN`, `REV` without checksum | Mostly; publishes some temperatures under Xtreme names |
| B12 | [EdwinBontenbal/InterGasGateway](https://github.com/EdwinBontenbal/InterGasGateway) | HRE (IC2) | Cable schematic X5 (pin 1 TX, 2 RX, 3 GND, 4 +5 V), adapter 3V3 + 4N25 + BC337 (see [02-hardware.md](./02-hardware.md#adapters-in-community-projects)), IC2 command table, operating codes | Yes; sensor test 58 instead of IDS 85; reads `io_curr` from bytes 21/22 instead of 23/22 |
| B15 | [RichieB2B/intergas-exporter](https://github.com/RichieB2B/intergas-exporter) (`intergas-exporter.py`, Prometheus) | Intergas with IC3 values (water meter, gas meters, `V?` parameters) | Read commands only `S?\r`, `S2\r`, `CRC`, `HN\r`, `V?\r`, 9600 baud; reply accepted only at exactly 32 bytes; parameter names `param_3`, `param_c` etc. (per the manual, not the IDS names) | Yes; no checksum, same commands and length |
| B16 | [keesma/Central-Heating-Intergas-Reader](https://github.com/keesma/Central-Heating-Intergas-Reader) | Prestige CW6 | Predecessor of B8 (ESP8266, MQTT, openHAB); 4N25, 220 Ω in / 1 kΩ out, 9600 baud, four poles Vcc/GND/Tx/Rx | Same boiler and approach as B8; the README says B8 replaces it. Not used further |
| B18 | [Pluimvee/esphome-intergas](https://github.com/Pluimvee/esphome-intergas) (ESPHome component) and the predecessor [Pluimvee/Intergas2MQTT](https://github.com/Pluimvee/Intergas2MQTT) (`Protocol.txt`, `WemosSerial.h`, `X5 connector.png`) | HRE 24/18 | `S?\r`, `S2\r`, `HN\r` without checksum, frame only at exactly 32 bytes; log with real values (S1, S2, `temp_flow`, pressure, fan speed, tap flow); unconnected S4/S5 = −50.81; Wemos D1 mini | Bytes, scale and `S2` yes. **Bit order bytes 26/28 reversed** and byte-28 bits read from byte 26 ([protocol.md §4.1](./protocol.md#41-bit-fields)); code 0 = "heating/standby" (IDS: OpenTherm); `io_curr` × 1.361 as "power"; gas meter ÷ 11619.27 instead of ÷ 10000 |
| B19 | [DereshBounce/IntergasHREBoilerReader](https://github.com/DereshBounce/IntergasHREBoilerReader) (`intergas_hre.py`, fork of B9) | Kombi Kompakt HRE 36/30 | Python, 9600 baud; every 2 s `S?\r` and `S2\r`, every 60 s `HN\r`, every 15 min `V?\r` and `V1\r`; reply only at exactly 32 bytes; refuses `P` commands (read only); FTDI 5 V without isolation, do not connect Vcc "or the boiler will trip" | `S?` bytes, scale, bit order 26/28 and `HN` variant C (including bytes 30/31) yes. Bytes 0–1 are called "heat_exchanger_temp (not sure)" (IDS: S1), 8–9 "t5" (IDS: S4); `fan_pwm` as "watts?"; code 0 = "Central Heating active" (IDS: OpenTherm), 51 = "Hot water ramp down" (IDS: DHW int.), 102 = anti-block run (IDS: CH) |
| B20 | [jjwbruijn/intergasHrE-esphome-reader-ng](https://github.com/jjwbruijn/intergasHrE-esphome-reader-ng) (ESPHome component, fork of B11) | HRE (not specified) | Only an adaptation for ESPHome 2026.9 (`disabled_by_default` via the entity configuration); protocol code unchanged | As B11. `STATE_BLOCK_COUNT = 2`: only `HN` and `S?` are alternated, `S2` and `V?` are never requested (its own COMPATIBILITY.md says so). Bytes 2–3 published as `temperature_t2` (IDS: `temp_flow`; S2 = 4–5); code 0 = "Central Heating"; hours without byte 30. Not used further |
| B21 | [eddgrant/lan2rf-gateway-stats](https://github.com/eddgrant/lan2rf-gateway-stats) (`StatusData.kt`, Kotlin/InfluxDB) | Via LAN2RF gateway, not X5 | Reads `/data.json` from the gateway (HTTP, no X5); field names and codes derived from Domoticz `InComfort.cpp` | Operating code table equal to IDS ([protocol.md §10](./protocol.md#10-operating-codes-byte-24-of-s)) except 205 (HReco). Confirms §10 independently; otherwise not usable for X5 |

## Forums

### B13 Circuitsonline — "PC aansluiting (RS 232?) op Intergas CV ketel HR 28/24"

<https://www.circuitsonline.net/forum/view/80667> — all 12 pages read (November 2026).

| Date | Author | Content (used in) |
|---|---|---|
| 9-1-2010 | NikNeem | 4-pin connector like an ATX power supply (hardware) |
| 6-2-2010 | melkman | 5 V supply on two pins, data also 5 V (hardware, old HR) |
| 29-10-2010 | Martin-B | PIC18F4520, MAX232 (hardware, old HR) |
| 11-3-2016 | Leo van der Kallen | `53 3F 0D` → 32 bytes, example reply |
| 8-4-2016 | Leo van der Kallen | VB6 decoding with PE9SMS; bits 26/28 including non-IDS bits (O4) |
| 1-10-2019 | marcgk | Kombi Kompakt HR 36/30 (2006): bytes 0–1 = S1, 4–5 = S2 (unplugged → −31.81); bytes 2–3 calculated ≈ (S1 + 2·S2)/3 and shown by display/IDS |
| 23-10-2021 | Meewis | BC337 as emitter follower for ESP8266 boot |
| 11-12-2021 | Meewis | **TX and RX in the Intergas manual swapped** relative to the connector |
| 23-12-2021 | snotneus | IC2 `REV`: `ic2kknl01*P100331*V3.70` |
| 2-1-2022 | Meewis | `REV` reply (bytes = `ic3mk1`) |
| 4/7-1-2022 | snotneus | Works on HRE with FTDI TTL-232R-**5V**; `temp_set` 0 out of operation |
| 11-1-2022 | So871 | "overrun CH and DHW were the wrong way round" (translated) in Meewis's original code |
| 12/13-1-2022 | EmielA | Old Kompakt HR (Furimat): no reaction to `S?`; 2400 7E2 |
| 27-1-2022 | Johnny321_nl | Water meter = non-contiguous bytes incl. byte 28 |
| 28-1-2022 | snotneus | Own boiler: HRE 28/24 with IC2; `HN` last 10 bytes 0 (no water meter); So871 has IC3 |
| 23-2-2022 | rbohm | Xtreme FW 1.80 requires checksum; IDS 1.83/1.84 gets no further than `REV` on Xtreme |
| 4-8-2022 | rbohm | "HRE series speaks a different protocol … far fewer CRC checks, data in other places" (translated); ESP8266 directly → blocks at boot |
| 5-1-2023 | edwin4b | ATOM-RS232-KIT with inverted serial, power from the boiler, code from rbohm (boiler: presumably Xtreme) |
| 26-8-2023 | acfnews | HRE: Xtreme software "not compatible" (translated); **ESP + optocouplers from the boiler's 5 V → fault 2** |
| 10-6-2025 | BAS_esp | MAX3232 does not work, PL2303 does; ESP directly on X5 (3.3 V) |
| 13-6-2025 | BAS_esp | Write captured from IDS: `50 03 3C` = DHW temperature 60 °C |
| 24-7-2025 | _fgj_ | Writing works |
| 15-8-2025 | EB_74 | InterGasGateway board (B12) |
| 7-12-2025 | BAS_esp | ESP powered from the "3.3 V of the X5 plug" (translated) |

### B14 Tweakers — "UDP Data ontcijferen Intergas LAN2RF Gateway"

<https://gathering.tweakers.net/forum/list_messages/2056344>

| Date | Author | Content |
|---|---|---|
| 27-2-2021 | Blihi | Data blocks of IDS (status, extra status, version, CRC, hours, faults, parameters, info blocks) |
| 23-11-2021 | RichieB | HRE commands `S?\r`, `S2\r`, `REV`, `CRC`, `HN\r`, `EN\r`, `V?\r`, `LX?`, `B?\r`, `B2\r`; X range uses ICX software |
| 23-11-2021 | Blihi | Xtreme sniff: `S?`+`a`, `S2`+`l`, `D2`+`{` (checksum), `REV`, `REW@`, `H0` … |
| 23-11-2021 | RichieB (best answer) | `D2` ICX only; HRE uses `HN` instead of `H0`; on the HRE `V?` gives all settings from the manual |

### B17 Tweakers — "Intergas CV data uitlezen"

<https://gathering.tweakers.net/forum/list_messages/2170490> — one post, no replies (read November 2026).

| Date | Author | Content |
|---|---|---|
| 24-1-2023 | thys | Kombi Kompakt **HR 28/24 from 2006**. Reply to `S?\r` (9600 8N1) is **52 bytes** instead of 32; starts with `3f 00`, 24 example lines at 10 s interval. IDS cannot decode the data. Expects set temperature 65 and a mode that alternates between 1 and 5. No solution in the topic. Mentions B13, B14, B15, B9 and B16. |

Consequence: a boiler that returns 52 bytes to `S?` is not an HRE with IC2/IC3 and falls outside the protocol of this analysis (see [O19](./uncertainties.md#o19-older-hr-boilers-with-a-different-reply-format)). The firmware rejects such a reply with a length warning.

## Measurements

### M1 X5 on a Kombi Kompakt HRE 28/24 A (year of manufacture 2026)

- **Class:** measurement (November 2026), one boiler, multimeter DC V, boiler in standby without
  heat demand.
- **Result:** with the latch on the left GND is bottom-left; V+ (top-left), TX (top-right)
  and RX (bottom-right) each measure 3.3 V relative to GND. TX and RX are assigned by position, not yet
  confirmed with communication.
- **Used in:** [02-hardware.md](./02-hardware.md#pinout) (pinout, signal levels, measuring on the boiler),
  [images/connector-pinout-x5-hre.svg](../images/connector-pinout-x5-hre.svg),
  [uncertainties.md](./uncertainties.md) O2 and O3.

## Datasheets

| Source | Used |
|---|---|
| [Vishay 4N25](https://www.vishay.com/docs/83725/4n25.pdf) | CTR min. 20 % / typ. 50 % at 10 mA; I<sub>F</sub> max. 60 mA |
| [Espressif ESP32 datasheet v5.3](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf), table 5-3 | V<sub>IH</sub> min. 0.75 × VDD |
| [TI LP2950-N](https://www.ti.com/product/LP2950-N) | 100 mA, quiescent current 75 µA, min. 1 µF output capacitor |

## Repository

[README.md](../README.md), [01-build-guide.md](./01-build-guide.md),
[images/adapter-schematic.png](../images/adapter-schematic.png) and the Xtreme code in
[backup/xtreme/esphome/](../backup/xtreme/esphome/).
