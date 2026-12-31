# Local gateway operation

Configure Wi-Fi and local MQTT broker through the browser UI on your trusted LAN. Pair using the compatible blind's local enrollment gate. Read back configuration and enumerate remotes to confirm mutations. A timeout means unknown outcome, not success.

R67 commands:
- KurstSPI: status; KurstSPI 1, 2 or 5 select nominal MHz; KurstSPI 0 selects GPIO bit-bang fallback. Runtime selections volatile; reboot defaults to 5 MHz with fallback on failed initialization. Rate changes reject while busy and qualify readback against GPIO.
- KurstRSSI: post-capture diagnostic. Reads, matched, low, late, slow, busy, inhibited, max_spi_us, last_raw. No default RSSI gating. Counts are not calibrated RF power or delivery statistics.
- /kurst_telemetry: live telemetry/diagnostics.
- /kurst_mqtt and /kurst_mqtt_set: UI configuration endpoints. Prefer UI for credentials.

MQTT discovery uses homeassistant/cover/kurst_<mac>_<blindid>/config and sensor discovery topics. Cover commands: <client>/kb1/<8hex-blind-id>/cmd with OPEN/CLOSE/STOP; <client>/kb1/<8hex-blind-id>/pos integer 0–100. Use actual discovered topics. Secure your broker and network. Never expose RF lab, OTA or local console to the public internet.

For an existing compatible build, OTA RBL belongs in /ota, not the UART app image. UART application image is for BK7231N offset 0x11000, not a full flash or bootloader. Back up your exact gateway and preserve factory/config data. See upstream [flashing notes](https://github.com/openshwprojects/OpenBK7231T_App/blob/main/FLASHING.md). No binaries are distributed in this documentation release.

See [RF100](../docs/RF100.md).
