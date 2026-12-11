# Read-write variant

Back to the [documentation index](./README.md). The default firmware only reads; this variant adds a few settings that Home Assistant can change.

The read-write configuration is the read-only one plus
[esphome/intergas-hre-write.yaml](../esphome/intergas-hre-write.yaml) and
[esphome/hre_write.h](../esphome/hre_write.h). Use it as a package; the file in
`config/esphome/intergas-hre-monitor.yaml` then contains only:

```yaml
packages:
  hre: !include intergas-kombi/esphome/intergas-hre-monitor-rw.yaml
```

What Home Assistant can then set (under the configuration entities; each entity is named like the
Dutch name below plus " instellen", for example "Tapwatertemperatuur instellen"), within the ranges of
the installation manual (§7.2):

| Setting | Entity (Dutch) | Position | Range | Must fit another parameter |
|---|---|---|---|---|
| Max. CH flow temperature | Max. CV-aanvoertemperatuur | 2 | 30–90 °C | ≤ parameter 5. |
| DHW temperature | Tapwatertemperatuur | 3 | 40–65 °C | – |
| Tap comfort (Off / Eco / On) | Tapcomfort (Uit / Eco / Aan) | 1 | 0 / 1 / 2 | – |
| Parameter 3 max. CH output | Parameter 3 max. CV-vermogen | 10 | 20–100 % | ≥ parameter c |
| Parameter 8 CH pump overrun time | Parameter 8 pompnadraaitijd CV | 15 | 0–15 min | – |
| Parameter c min. CH fan speed | Parameter c min. toerental CV | 20 | 20–50 % | ≤ parameter 3 |
| Parameter E min. flow temperature OT-RF | Parameter E min. aanvoertemperatuur OT-RF | 22 | 10–60 °C | – |
| Parameter P anti-cycling time | Parameter P antipendeltijd | 28 | 0–15 min | – |
| Parameter O. CH demand wait time | Parameter O. wachttijd CV-vraag | 38 | 0–15 min | – |
| Parameter c. min. pump capacity | Parameter c. min. pompcapaciteit | 51 | 15–100 % | ≤ parameter 3. |
| Parameter 3. max. pump capacity | Parameter 3. max. pompcapaciteit | 52 | 15–100 % | ≥ parameter c. |

Nothing else can be written: installation type, pump setting, parameters 4, d, h, F, F., b, C, A, o.,
E., P. and all other extended parameters are not in the firmware's list.

- **Switch "Schrijven toestaan" (allow writing).** Every change needs it. It is off after a restart and turns itself
  off after 5 minutes. Without it nothing is sent and "Schrijfstatus" (write status) says `Geblokkeerd` (blocked).
- **Limits per setting.** Each setting only accepts values between its limits. ESPHome rejects
  anything else before the firmware sees it, and the firmware refuses it again. The default limits are
  the ranges of the manual; narrow them in your device file under `substitutions:` (`hre_pNN_min` and
  `hre_pNN_max`, NN is the position from the table), for example to keep the tap water between 50 and
  60 °C:

  ```yaml
  substitutions:
    hre_p03_min: 50
    hre_p03_max: 60
  packages:
    hre: !include intergas-kombi/esphome/intergas-hre-monitor-rw.yaml
  ```

  A limit wider than the manual is cut back to the manual's range (a warning is logged at boot).
- **Read first.** A value is only sent if the parameter was read from the boiler before and the new
  value is inside its limits and fits the related parameter (the column "Must fit another parameter";
  the firmware checks that against the values it read, a fixed limit cannot). Otherwise it is refused
  and the entity jumps back.
- **Read-back.** The boiler does not answer a write command. The firmware reads the value back;
  "Schrijfstatus" then says `Bevestigd` (confirmed), or `Mislukt` (failed) after a second read.
- **One write at a time**, and none while the boiler is not connected.
- **Confirmed on an HRE 28/24 A (IC3 V2.56):** positions 3 (via `V?`) and 38 (via `V1`), each changed
  and restored; the boiler applied the value within 0.6 s and no other byte changed. Eco = 1 for
  tap comfort was seen. **Not tried:** positions 51 and 52, tap comfort Off/On, and refusal of a
  dependent value on a real boiler. See [O8](./uncertainties.md#o8-writing).
- **Use it by hand.** The boiler stores parameters in memory with a limited number of write cycles:
  do not drive this from an automation that keeps writing.

The write logic has a test that runs on a PC: `tests/test_hre_write.cpp` (see the first lines of the
file). Writing is on your own risk, like the rest of this project.
