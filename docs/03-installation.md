# Software installation

Back to the [documentation index](./README.md). Prerequisite: the adapter is built and connected, see the [build guide](./01-build-guide.md) and [02-hardware.md](./02-hardware.md).

Requires ESPHome **2026.10.0** or newer (the configuration sets `min_version`).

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

For a first link test without the full firmware, use
[esphome/intergas-hre-probe.yaml](../esphome/intergas-hre-probe.yaml); it logs the raw bytes of all
read commands.
