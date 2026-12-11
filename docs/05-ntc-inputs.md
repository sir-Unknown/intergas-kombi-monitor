# Optional: three NTC inputs

Back to the [documentation index](./README.md).

The adapter has three optional NTC inputs (10 kΩ at 25 °C, B = 3435; wiring in
[02-hardware.md](./02-hardware.md)): NTC 1 on GPIO33, NTC 2 on GPIO35, NTC 3 on GPIO34,
supply on GPIO32. They are read by [esphome/intergas-hre-ntc.yaml](../esphome/intergas-hre-ntc.yaml),
which uses only standard ESPHome components. Add it as a package in
`config/esphome/intergas-hre-monitor.yaml`:

```yaml
<<: !include intergas-kombi/esphome/intergas-hre-monitor.yaml
packages:
  ntc: !include intergas-kombi/esphome/intergas-hre-ntc.yaml
```

This gives the sensors `NTC 1 (GPIO33)`, `NTC 2 (GPIO35)` and `NTC 3 (GPIO34)`. There is no
calibration: the readings are as accurate as the NTCs and the 10 kΩ resistors.

With the read-write variant use the `packages:` form for everything:

```yaml
packages:
  hre: !include intergas-kombi/esphome/intergas-hre-monitor-rw.yaml
  ntc: !include intergas-kombi/esphome/intergas-hre-ntc.yaml
```
