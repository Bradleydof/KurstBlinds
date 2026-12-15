# Engineering history and factual baseline

## 1 — Gateway investigation

Original objective: eliminate Tuya cloud dependence for two motorized blinds while retaining the physical factory remotes. The transmitter is a Tuya IR/RF gateway with a CBU BK7231N 2 MiB flash and SH4/CMT2300A RF transceiver. Initial pin sketches were mirrored; rely on physical continuity and correct pinout: CBU TX1 P11 pin 15, RX1 P10 pin 16, CEN pin 18 active-low; UART2 log TX2 P0 pin 7 (gateway serial log 115200). Always check orientation before wiring.

Used `ltchiptool flash read -d COM3 beken-7231n tuya_original.bin` twice. Both reads matched byte-for-byte. BK7231Tools source supplied by Brad. Decrypted 941,344-byte app, firmware reported v2.0.5 `oem_bk7231n_smart_ir_rf_pro_ty`. Prior analysis identified dispatcher 0x5874C, JSON parser 0x595A0, pairing handler 0x5A2DC, RF TX 0x5EF08, DP201 writable string max 3072, DP202 raw read-only. Prior NVS examination found 12 keys, no RF codes; original extraction notes/source beyond available archives are not preserved. Address labels are inferred.

Built 168-byte RFJSON hook at the first parse call (BL site 0x586B8). Patch sectors 0x5D000, 0x105000, 0x129000; original sectors included for rollback. The device really emitted RFJSON logs after patching (120-byte chunks). Brad then reported blinds stopped responding and pairing also failed. Logs establish command receipt/JSON, not RF emission or motor reception. No confirmed rollback status; do not flash the logging hook as a production solution. The historical experiment predates this release.

## 2 — Native RF captures

Raw RFJSON captures and the original canonical verifier are retained privately. The CMT2300A register/config arrays are preserved in raw JSON. All observed frames use mode 13, sub_2g. Repeated captured JSON commands stable; factory code nonetheless checks numerical freshness for registered identities. Do not infer universal replayability. Decoded bytes: 24-bit LE numerical value, 32-bit LE remote identity, 8-bit command. On wire representation: FFFE prefix, 72 logical bits encoded as triples 100=0 / 110=1, trailing padding byte; 8 encrypted bytes + CRC8/MAXIM. Modified 32-round TEA; constants in motor flash at 0x9BC8 (128-bit key), 0x9BD8 (delta). Regression reads them directly from the original image. CRC-8/MAXIM verifies all 9 bytes. No on-air timing measurement in this archive.

| Label | Frame command sequence | Transmitter repetitions |
|---|---|---|
| Up | 05,01 | 3,4 |
| Down | 05,03 | 3,4 |
| Dimmer up | 01,04 | 2,4 |
| Dimmer down | 03,06 | 2,4 |
| Stop/pause | 05,02 | 3,4 |
| Pair | 05,5D | 2,4 |

Captured frames included two virtual remotes and failed pairing attempts; private identities withheld. Audit V3 resolves enrollment and freshness semantics; do not disable them. Enrollment 67A4, removal 6800, 20 slots at F400 / RAM 20000540. Local pairing state 1001 accepts event 305D into 1004; nominal window 41.25 s. Successful on-air enrollment is still not demonstrated. Original physical remote marking AC2100-01A candidate. Brad offered to dump remote; we agreed not necessary for current scope.

## 3 — Motor hardware and UART observations

Motor MCU HC32L130F8UA, Cortex-M0+, nominal max 48 MHz, 64 KiB flash, 8 KiB SRAM. Factory application runs nominal 16 MHz. MAX1473EUI ASK/OOK receive-only RF IC; no RF TX capability in stock hardware. Motor needs ribbon connected to boot/activity. Board pads MTX pin 4 PD00, MRX pin 5 PD01, KEY pin 25 PA15, LED pin 22 PA12 established by user continuity. Pin 22 LED state machine 5EC4 (analyst label; apparent active-low), pin 25 key debounce 7534. Datasheet reference https://unirec.ru/upload/datasheets/DS_HC32L13xSeriesDatasheet_Rev2.1.pdf (package diagram p28, SRAM/peripherals pp40–41). Remote MCU provisionally HC32F003C4UA (photo-based, not independently confirmed); datasheet reference https://www.zlgmcu.com/data/upload/file/Utilitymcu/HC32F003-005.pdf .

UART1 observed 38400 8N1, outbound frames start 68, inbound parser requires 86; payload length +7 total, CRC16/X-25 LE. Five known status frames in verifier. Actual movement percentage full frame offset 6; direction offset 5 (0 stopped,1 up,2 down); raw count offset 10–13 LE. Unit-specific endpoint values withheld. Remaining analog fields audited in V3. UART command maps are retained as research, NOT the intended Kurst transport. User explicitly doesn't care about UART and prefers repurposing pins.

## 4 — GreatFET SWD extraction

Brad has GreatFET One (LPC4330 204 MHz), passive protection board with selectable 220R/1k series and optional pull resistors. Windows install and USB driver setup in tools/greatfet/README.md. J1 pin 1 GND direct to motor H2; J1_P3 SWDIO through 1k to H3; J1_P4 SWCLK through 1k to H4; H1 motor 3.3V and H5 RESETB left disconnected. Independent motor power; no pull resistors. Motor H3 continuity to package pin 23, H4 pin 24, H5 to reset pin 6 through 10k. BOOT0 pin 31; not used in SWD read. SWD probe DPIDR 0x0BC11477, AP IDR 0x04770031, CPUID 0x410CC601. Read successful after correcting read bit sampling (sample before rising clock). AP CSW 0x03000052 readback, CTRL/STAT 0xF0000000 after power-up. Vector initial MSP 0x20000640, reset 0xDD, NMI 0xF7, hardfault 0x1001. Dump used 1 KiB MEM-AP auto-increment blocks, partial file per block. At 55 KiB read stalled ACK111 then WAIT; likely sleep, not proven. Recovery expanded WAIT retries to 50 and cleared sticky bits using DP ABORT 0x1F; pressed STOP to wake; resumed. Final 65,536 bytes (private image hash withheld). No second motor readback, no write. Original local scripts and reconstructed read-only implementation are included. Native LPC SWD acceleration not built.

## 5 — Static audit history

V1: 65 analyst-labeled functions, candidate xrefs, original Thumb disassembly, pairing table, verified 18 RF + 5 UART frames. V2: 14,894 candidate reachable instructions, 392 entry/call targets, 16,349 edges, 126 switch entries, 66 unresolved transfers; update mechanism and fault stops. V3: all 66 previous transfer sites classified (including runtime callbacks/returns), ordinary administrative commands mapped; factory fixture semantics partially uncertain; nominal clock timing and exact digital sensor formulas. Brad specified only those three static goals and accepted scope. Original archives are retained privately, not distributed.

Image layout: boot populated 0000–2357, FF 2358–2FFF; app 3000–9BEF (SP 20000958, reset 30D5, main 97F8; banner M100CE AC1109 Jul 26 2021); FF 9BF0–EFFF; F000–FFFF persistent/reserved (remote F400, config F600, position F800). Boot updater erases 3000–BFFF inclusive in 512-byte strides; 64-byte write and additive integrity check. Normal boot handoff at 2274 checks SP mask and jumps; no cryptographic signature found in inspected paths, not proof none exists. Keep calibration and pair table per unit. Factory initialized/zero memory through 20000957, potential 5800 bytes above MSP not proven free. V3 definitive static timings: nominal 16 MHz, SysTick 625 us, scheduler tasks 0.625/6.875/63.125/625.625 ms. Battery candidate ch2 ×2.46 mV/raw count, motor current candidate ch6 ×6.2 mA/raw count (R130/3.3V hypothesis), ch8 ×0.61 and ch27 ×1.83 physical units unproven. Eight-sample current update 55 ms nominal; suspected uninitialized R5 accumulator at 953E. Preserve fault shutdown; do not change threshold just because ADC bug suspected. V3 contains exact formula caveats. Local key debounce about 34 ms; nominal hold events 1.375/3.4375/6.875/10.3125 s. See V3 for state gating; user-observed manual jog timings may differ.

## 6 — Decision to add RF return channel

Brad wants bidirectional RF, actual position updates during moves, absolute position commands, battery at least twice daily and every move. Motor RX-only forces external TX module. Ordered five TX + five RX modules; two TX for blinds, spare experiments. Proposed MTX DATA, MRX EN; preserve KEY/LED/SWD. Product screenshot EN tied to VCC; investigate isolating trace. No bench measurement, physical modification or final protocol yet. Gateway CMT2300A is capable of RX/TX but reception not yet implemented/tested. Current work tabled until modules arrive. Resume via NEXT_WORK.md.


Public snapshot: references to captures and original firmware refer to private evidence, not repository files.
