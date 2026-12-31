# KURST // BLINDS

**I bought the damn blinds. I did not subscribe to the privilege of opening my own window.**

Independent reverse engineering and local-control development for the AC1109/M100CE OOK motor controller and the Tuya BK7231N / SH4 radio gateway found in the tested Allesin blinds. The purpose is repair, interoperability and ownership — not another cloud account.

## December 31, 2026 — R17 / R67

Two development blinds have been modified and operated with the original physical remote and independent local controllers. The blind firmware adds real position and battery telemetry, configuration administration and calibrated targeting while retaining native motor protection. The R67 gateway engineering build provides a local browser interface, MQTT and Home Assistant cover discovery.

**The R67 gateway source-only local build kit is available:** [download it here](gateway/KurstBlinds_R67_Source_Kit.zip). It includes original KurstBlinds code, hash-locked integration recipes, host tests and local build tools; obtain pinned third-party dependencies from their original sources. A fresh full target build from the published kit and pinned dependencies passed; see [build verification](gateway/BUILD-VERIFICATION.md). No new physical qualification was performed. No linked firmware image is distributed. The original [blind R14a–R17 extension source, tests and offline R16-to-R17 reconstruction](blind/source/README.md) is available; a turnkey stock-to-R17 installer is still withheld due to historical patch and flash-writer provenance. The project does not include an MC reference driver or private MC firmware.

## Start here

| Area | Documentation |
|---|---|
| Current system and transmitter wiring | [R17 / R67 overview](docs/R17-R67.md) |
| Bidirectional interoperability | [RF100 / KB1 protocol](docs/RF100.md) |
| Blind MCU and persistent state | [R17 blind extension](blind/README.md) |
| Physical remote | [RE02 — all 60 command-table entries](docs/REMOTE-RE02.md) |
| Tuya gateway | [R67 overview](gateway/README.md) |
| Gateway SPI hardware | [Hardware modifications](gateway/HARDWARE.md) |
| MQTT and Home Assistant | [Gateway operation](gateway/OPERATIONS.md) |
| SDKs and build provenance | [Original vendor/upstream downloads](gateway/BUILD.md) |
| Historical research | [Original protocol notes](docs/protocol.md), [audit V3](audit/v3/README.md), [history](docs/history.md) |

The existing offline decoder can be checked with:

```sh
python tools/rf_decode.py --self-test
```

For historical readout tooling see [GreatFET notes](tools/greatfet/README.md). This is not the final production installer.

## Hardware

| Component | Tested identification |
|---|---|
| Motor firmware | AC1109 / M100CE |
| Motor MCU | HC32L130F8UA (64 KiB flash) |
| Original receiver | MAX1473, 433.92 MHz ASK/OOK |
| Added outbound radio | Raw OOK, optional active-high EN; STX882 DATA-only tested |
| Gateway | Tuya CBU / BK7231N + SH4 / CMT2300A |

The same R17 firmware supports transmitters with EN and those without it. MTX/PD00 drives DATA, MRX/PD01 drives active-high EN if used; leave MRX disconnected with a DATA-only transmitter. Verify supply, logic, idle behavior and applicable RF regulations. See the detailed wiring guide before modifying hardware.

Native factory F1 command reception remains separate from the custom RF100 Manchester telemetry (100 microsecond half-bit, 5 kbps effective). Similar retail names do not establish hardware or protocol compatibility.

## Evidence, not marketing bullshit

Both development blinds were installed and operated. R17's nominal 100 microsecond preamble was observed on a scope. Replacing the inexpensive transmitter with an STX882 in one installation improved reported RSSI from below -100 dBm to about -70 dBm and approximately 90% packet reception. These are owner-reported installation measurements, not calibrated RF power or a range guarantee. Intermittent TX silence and spontaneous recovery remain under investigation. Long-term sleep/recovery and all administrative combinations are not fully qualified. The gateway's sanitized candidate is not the exact physically tested engineering binary.

## Distribution and safety

We do not redistribute material where redistribution rights are uncertain. Obtain manufacturer SDKs, toolchains and upstream packages directly from their original sources using [the dependency list](gateway/BUILD.md). Factory firmware dumps, embedded keys, private identifiers, private logs and unclear-provenance patch/SDK material remain excluded. The R67 source kit supplies the integration recipes needed in addition to upstream dependencies. No combined blind application, stock-to-R17 installer or complete linked R67 firmware is redistributed.

Use equipment you own or are authorized to modify. Keep a verified same-unit stock backup; preserve native pairing, calibration, freshness records and independent motor protections. Isolate the motor before programming. Do not expose the local gateway console or RF laboratory to the internet. No support promise, universal compatibility, factory safety or RF certification is implied.

**Local control. Your hardware. Your rules. No damn cloud required.**

Independent project, not affiliated with the manufacturers or Tuya. [MIT](LICENSE) applies only to independently authored materials for which the project has distribution rights.
