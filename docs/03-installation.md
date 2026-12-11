# Link test and software installation

Back to the [documentation index](./README.md). Prerequisite: the adapter is built and has passed the bench
test ([01-build-guide.md](./01-build-guide.md)) and X5 has been measured ([02-hardware.md](./02-hardware.md)).

<!-- toc -->
**Contents**

- [Step 1: read-only link test](#step-1-read-only-link-test)
- [Step 2: install the full firmware](#step-2-install-the-full-firmware)
<!-- tocstop -->

## Step 1: read-only link test

Before installing the full firmware, test the link with a configuration that can only read. The
repository contains one: [esphome/intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml). It
has no custom component and no writable entities. Once per minute it sends the read commands of the
IDS software one after the other (`S?`, `S2`, `V?`, `V1`, `HN`, `EN`, `REV`, three seconds apart)
and prints the raw bytes in both directions. It never sends write, burner test or reset commands.

You need [uv](https://docs.astral.sh/uv/) (or a normal ESPHome install, 2026.10.0 or newer; then
drop `uvx` from the commands below). Copy the file to a new folder and create `secrets.yaml` next to
it with the keys from [step 2](#step-2-install-the-full-firmware). Without Home Assistant, use any
32-byte base64 key (`openssl rand -base64 32`).

**On the bench.** Insert the ESP32 into the headers, connect it by USB and run:

```
uvx esphome run intergas-hre-probe.yaml
```

The log shows the ESP joining Wi-Fi (note its IP address) and, after about 15 seconds and then
every minute, a round of `--- S? ...` lines, each followed by `>>>` with the bytes sent. No `<<<`
reply comes back yet; that's expected.

Optional extra bench checks, with the boiler side powered as in block 6 of the build guide:

- Between the boiler RX wire and boiler GND: about the boiler-side voltage (GPIO17 rests high, and
  U3 passes it through).
- Touch the boiler TX wire to the boiler 3.3 V wire: ESP GPIO16 to ESP GND now reads about 3.3 V;
  let go and it drops to about 0 V.

**At the boiler.**

1. Measure X5 and finish blocks 5 and 6 first, see [02-hardware.md](./02-hardware.md).
2. Switch the boiler off and unplug it. Pull the burner control board forward as described in the
   installation manual; it tilts down. Touch **only X5**: X2 carries 230 V.
3. Plug the adapter into X5.
4. Power the ESP from its own USB supply.
5. Switch the boiler on.
6. Watch the log over Wi-Fi: `uvx esphome logs intergas-hre-probe.yaml --device <the ESP's IP>`.

Each request should now get a **32-byte** reply (no checksum on the HRE): after every `>>>` line
(the command bytes) a `<<<` line follows with 32 hex bytes. How to read the bytes is described in
[protocol.md](./protocol.md); the comparison with the boiler display is in
[implementation-plan.md](./implementation-plan.md#verification-on-the-boiler).

**Only `>>>` lines, no `<<<`?** Check that `dummy_receiver` is `true`, that the boiler was
switched on after plugging in, that TX and RX aren't swapped at the plug, and that the first round
has had time to finish (it takes about 25 seconds). Then do the bench checks above. An old boiler
may not answer at all; see [uncertainties.md](./uncertainties.md).

## Step 2: install the full firmware

Requires ESPHome **2026.10.0** or newer (the configuration sets `min_version`) and an ESP32 of chip
revision 3.1 or newer; for older chips remove the `advanced:` block under `esp32: framework:` in the
configuration. The probe uses the same device name and the same secrets as the full firmware, so the
ESPHome dashboard can install the full firmware over Wi-Fi after the test; otherwise install it by USB
the first time. Both configurations require encrypted updates.

1. Install the ESPHome add-on in Home Assistant.
2. Open an SSH session to Home Assistant, then:
   ```
   $ cd config
   $ git clone https://github.com/sir-Unknown/intergas-kombi-monitor.git esphome/intergas-kombi
   $ echo '<<: !include intergas-kombi/esphome/intergas-hre-monitor.yaml' > esphome/intergas-hre-monitor.yaml
   ```
   The configuration includes `intergas-kombi/esphome/hre_ids.h`, so keep the clone folder name
   `intergas-kombi`.
3. Create `config/esphome/secrets.yaml` with:
   ```
   esphome_hassio_api_encryption_key: my-32-byte-base64-encryption-key
   esphome_wifi_network_ssid: my-wifi-access-point
   esphome_wifi_network_password: my-wifi-password
   esphome_wifi_ap_fallback_password: my-fallback-password
   ```
   The API key is explained [here](https://esphome.io/components/api.html); one can be generated
   with `openssl rand -base64 32`. Over-the-air updates are encrypted with the same key, so there
   is no separate OTA password. Keep the key: a device that runs this firmware only accepts
   updates encrypted with it, otherwise it has to be flashed by USB again.
4. In the ESPHome dashboard, compile and install the firmware, then add the device in Home
   Assistant.

**Device installed earlier with an OTA password** (`esphome_hassio_ota_pw`): it does not offer
encryption yet, so the dashboard refuses the update. Install once with this override in
`config/esphome/intergas-hre-monitor.yaml`:

```yaml
<<: !include intergas-kombi/esphome/intergas-hre-monitor.yaml
ota:
  - platform: esphome
    password: !secret esphome_hassio_ota_pw
    encryption:
      allow_plaintext_upload: true
```

That one upload is sent unencrypted, the installed firmware requires encryption from then on.
Afterwards remove the `ota:` lines again, and `esphome_hassio_ota_pw` from `secrets.yaml`. See
[Enabling Encryption on an Existing Device](https://esphome.io/components/ota/esphome/#enabling-encryption-on-an-existing-device).
