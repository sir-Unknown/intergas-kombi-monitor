# Documentation

Documentation for the Intergas **Kombi Kompakt HRE** monitor (24/18 A, 28/24 A, 36/30 A, 36/48 A).
Start with the [root README](../README.md) for an overview. Everything is in English.

## Build and use

Documents 01 to 05 are numbered in the order you need them; 04 and 05 are optional. The reference documents below are not sequential.

| Document | Content |
|---|---|
| [01-build-guide.md](./01-build-guide.md) | Step-by-step adapter build on perfboard, bench test, link test |
| [02-hardware.md](./02-hardware.md) | X5 connector, pinout, signal levels, measurements before connecting, HRE wiring map |
| [03-installation.md](./03-installation.md) | Install the firmware with ESPHome, OTA encryption, migrating from an OTA password |
| [04-read-write.md](./04-read-write.md) | Optional read-write variant: which settings, limits, safeguards |
| [05-ntc-inputs.md](./05-ntc-inputs.md) | Optional package for the three NTC inputs of the adapter |
| [../esphome/intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml) | Read-only test configuration for the first connection: logs the raw bytes of every read command |

Recommended order:

1. Solder the adapter as in [01-build-guide.md](./01-build-guide.md), with the preparation from
   [02-hardware.md § Preparation while soldering](./02-hardware.md#preparation-while-soldering).
2. Bench checks: [02-hardware.md](./02-hardware.md#bench-checks).
3. Measure X5 on the boiler: [02-hardware.md § Measuring on the boiler](./02-hardware.md#measuring-on-the-boiler-before-connecting).
4. Flash the [probe](../esphome/intergas-hre-probe.yaml) and log one full round.
5. Compare the log with the boiler display, see
   [implementation-plan.md § Verification on the boiler](./implementation-plan.md#verification-on-the-boiler).
6. Install the full firmware: [03-installation.md](./03-installation.md).

## Reference and background

| Document | Content |
|---|---|
| [protocol.md](./protocol.md) | Full protocol description: commands, byte layout, parameters, operating codes, dangerous commands |
| [differences-xtreme.md](./differences-xtreme.md) | Concrete differences between the Xtreme code (backup) and the HRE, with line references |
| [verification.md](./verification.md) | Check of the firmware against IDS v1.83: results, errors found, deliberate differences |
| [uncertainties.md](./uncertainties.md) | Everything that is not (fully) established, and how to verify it |
| [implementation-plan.md](./implementation-plan.md) | Work packages with acceptance criteria and the verification procedure on the boiler |
| [sources.md](./sources.md) | All sources used, what was taken from them, reliability, checksums |

## Findings in short

Analysis date: November 2026. Firmware: [esphome/intergas-hre-monitor.yaml](../esphome/intergas-hre-monitor.yaml)
and [esphome/hre_ids.h](../esphome/hre_ids.h). The original Xtreme firmware is kept unchanged in
[backup/xtreme](../backup/xtreme/esphome/).

### Conclusions

| Subject | Conclusion | Confidence |
|---|---|---|
| Xtreme firmware on an HRE | **Do not use.** Different protocol (checksum), different commands, different byte layout, different parameter addresses; writes end up on the wrong parameters. | High (IDS source vs. Xtreme code) |
| Adapter ([01-build-guide.md](./01-build-guide.md)) | The circuit is usable. X5 measured on an HRE 28/24 A from 2026: V+, TX and RX 3.3 V; adapter as built, bench check with 3.3 V. | Medium; communication not yet tested at the time of writing, see [implementation-plan.md](./implementation-plan.md) for the current status |
| Connection | **X5** ("Computer interface") instead of X14; same Molex Mini-Fit Jr 2×2. | High |
| Protocol | IDS protocol **without checksum**, 9600 8N1, 32-byte replies. Fully established from the official Intergas Diagnostic Software (IDS) v1.83. | High |
| Parameters | All installer parameters from the manual are in `V?` (0–30) and `V1` (32–63), with names from IDS. | High |
| Writing | `P` + position + value (3 bytes, no reply). | High (IDS) / medium (in practice: one user) |
| Firmware | Separate, HRE-specific implementation without code shared with the Xtreme. Two variants: read-only (`intergas-hre-monitor.yaml`, contains no write command) and read-write (`intergas-hre-monitor-rw.yaml`, eleven settings behind a switch). Status in [implementation-plan.md](./implementation-plan.md). | — |

## Not in this repository

The Intergas Diagnostic Software itself is **not** included in the repository (Intergas copyright).
[sources.md](./sources.md#b1-intergas-diagnostic-software-ids-v183) describes where to download it.
