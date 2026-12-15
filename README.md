# KURST // BLINDS

**I bought the damn blinds. I did not subscribe to the privilege of opening my own window.**

A public reverse-engineering research dump for the AC1109 motor firmware and its Tuya BK7231N / SH4 433.92 MHz RF gateway. The purpose is local interoperability, repair and ownership—not yet another cloud account, API subscription, or proprietary ecosystem holding a perfectly good motor hostage.

I wanted to move two blinds. Somehow that turned into reading a microcontroller over SWD, dissecting its ARM Thumb firmware, instrumenting a gateway, and finding a modified TEA cipher hiding behind what looks like ordinary 433 MHz traffic. Apparently opening a window requires a cryptography department now.

If you have been trying to make these things work with a generic RF bridge, here is what I wish someone had published before I started. Take the research, build on it, share what you learn. Nobody should have to repeat this entire exercise.

## What this actually contains

- AC1109 / M100CE motor firmware analysis (banner dated July 26, 2021), HC32L130F8UA, MAX1473 receive-only radio.
- The RF frame structure: 72 logical bits, 8 encrypted bytes plus CRC-8/MAXIM, three-bit symbol coding, modified 32-round TEA with a 128-bit key. See [protocol notes](docs/protocol.md).
- Three generations of static audit, selected function/event maps, timing, UART status format, position conversion, battery/current measurement hypotheses and factory protections. See [audit V3](audit/v3/README.md) first; it supersedes earlier uncertainties.
- GreatFET SWD read tooling and board wiring notes, a historical gateway instrumentation source experiment, and a new offline reference decoder with synthetic self-tests.
- A [research history](docs/history.md) and [roadmap](docs/roadmap.md) for eventual native local position and battery telemetry.

## What it does NOT contain

- A turnkey ESPHome or Home Assistant integration, a ready-to-flash motor image, or a working on-air remote implementation. No claim of broad compatibility with similarly named blinds.
- Factory firmware, decrypted vendor images, raw device captures, private pairing identifiers, encryption key material, or photos from the original private archive. Obtain your own lawful device dump for local analysis; do not commit it.
- A promise of support. This is a snapshot of research, not a maintained product or a commitment to fix your particular model. Fork it if useful.

## Evidence, not marketing bullshit

The private original regression passed **18 RF captures and 5 UART status frames**. Both gateway reads were byte-identical; the motor was read once. The gateway RFJSON hook produced real logs, but normal blind control and pairing subsequently failed. The logs establish command receipt, not radio transmission or motor acceptance. Actual on-air enrollment, timing, and the new controller are not proven in this snapshot. No motor firmware modifications have been made.

The public decoder matched the original on all 18 private RF fixtures during packaging and has separate synthetic tests; the original private captures are intentionally not redistributed. Factory pairing, freshness checks, endpoints and independent motor protection are to be preserved, not defeated. Use only equipment you own or are authorized to work on. Keep backups specific to each unit.

## Start here

```sh
python tools/rf_decode.py --self-test
```

For local decoding, see `python tools/rf_decode.py --help`. No device I/O occurs. For hardware readout, read [GreatFET notes](tools/greatfet/README.md) before connecting anything. The historic gateway hook is not recommended for deployment.

## Hardware identifiers

| Component | Identification |
|---|---|
| Motor firmware | AC1109 / M100CE |
| Motor MCU | HC32L130F8UA (64 KiB flash) |
| Motor receiver | MAX1473 ASK/OOK, RX only |
| Gateway | Tuya CBU / BK7231N + SH4 / CMT2300A |
| Physical remote | AC2100-01A candidate; not independently confirmed |

Different retail brands and remote revisions may use different protocols. In particular, an AC2101-01A FSK implementation is not evidence of compatibility with this OOK receiver.

## Why publish it?

Because hardware ownership should mean hardware ownership. A cloud service should be optional. An undocumented radio protocol should not condemn an otherwise functional device to electronic waste when some server, app or business model disappears.

**Local control. Your hardware. Your rules. No damn cloud required as the end goal.**

Independent research; not affiliated with the manufacturers or Tuya. See [release notes](RELEASE_NOTES.md) for the public/private boundary and limitations.

License: [MIT](LICENSE), for independently authored materials only.
