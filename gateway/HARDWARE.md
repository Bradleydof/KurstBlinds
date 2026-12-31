# Gateway hardware

These are **module PCB pad numbers**, not IC package pins. Tested board: Tuya CBU / BK7231N and SH4 / CMT2300A. Verify drawings and traces on your board before soldering.

| Signal | CBU GPIO | CBU pad | SH4 pad |
|---|---:|---:|---:|
| SCLK | P14 | 1 | 4 |
| MOSI through 1 kΩ | P16 | 2 | 5 SDIO |
| MISO direct | P17 | 20 | 5 SDIO |
| Register CSB | P6 | 10 | 6 |
| FIFO FCSB | P26 | 11 | 7 |
| Radio GPIO1 | P20 | 3 | 11 |
| Radio GPIO2 | P22 | 4 | 10 |
| 3.3 V | Supply | 14 | 8 |
| GND | Ground | 13 | 3,9,14 |
| Hardware SPI CSN (unused) | P15 | 21 | no connection |

CBU pad 2 / P16 -- existing 1 kΩ -- SH4 pad 5 SDIO

CBU pad 20 / P17 -- new 0 Ω link -- same SDIO node

CBU pad 21 / P15 remains isolated, unused.

Disconnect power before work; never work on a live mains board. Identify the existing 1 kΩ and unpopulated MISO link. The tested specimen had an unintended factory solder bridge between CBU pads 20 and 21; remove only if verified present. Do not connect these pins. Bridge the verified empty MISO link footprint, preserving the 1 kΩ MOSI series resistor. With power off verify CBU 20 to SH4 5 continuity, approximately 1 kΩ CBU 2 to CBU 20, and no 20/21 short. Check adjacent pads and rails. Test existing GPIO firmware before flashing; stop if reception/control fails. CSB and FCSB remain software-controlled. Clock rates nominal, not scope-qualified across all boards.
