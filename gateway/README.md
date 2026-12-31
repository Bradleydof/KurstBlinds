# KurstBlinds — Tuya gateway, liberated

**GW003R67 / 1.0.79 | BK7231N + CMT2300A | Local control | RF100**

The gateway I wanted in the first place: local control, real telemetry, local MQTT/Home Assistant integration and a radio I can diagnose. No mandatory vendor cloud.

- Local browser UI: pairing, movement, STOP, target, battery/telemetry, supported configuration and remote administration.
- Local MQTT with Home Assistant cover discovery.
- Native hardware SPI nominal 5 MHz on modified hardware, selectable 1/2/5 MHz with GPIO fallback. Post-capture RSSI with hardware SPI, disabled in fallback.
- RF100 reception; original F1 command transmission unchanged.

Not a universal Tuya or stock blind compatibility promise. Targets CBU (BK7231N) + SH4 (CMT2300A).

Engineering R66 reported 160,721 completed SPI transfers at nominal 5 MHz without reported SPI error or boot fallback while receiving telemetry. R67 reported 33 RSSI reads, 31 matched and no late/slow samples. RSSI is a post-capture estimate, not calibrated peak power or a packet-delivery statistic. The sanitized public candidate is a distinct build (neutral UI ID); the handoff reports nine host suites and integrity checks passed, but no independent physical smoke test of that exact binary.

Start with [hardware](HARDWARE.md) and [operations](OPERATIONS.md). [Build and distribution status](BUILD.md) explains the outstanding redistribution review. The [R67 source-only build kit](KurstBlinds_R67_Source_Kit.zip) is available. It includes our new modules, changed-line integration recipes and local build scripts; it does not include upstream SDK copies or compiled firmware. A fresh clean target build completed successfully, including OTA and UART verification. See [build verification](BUILD-VERIFICATION.md). No physical test of the locally reconstructed image is claimed.

This work builds on OpenBeken and its BK7231N SDK; credit where due.

You can take my iron, but you can never take my freedom from the cloud.
