# AC1109 RF and UART protocol notes

These are observations from the original private gateway logs and motor static audit, not measured on-air timing or a verified controller.

## RF representation

The captured gateway data contains a 30-byte representation: `FF FE`, 27 encoded bytes, `00`. Read encoded bits MSB first; every triple is `100` for logical zero and `110` for logical one. The 72 decoded bits are eight ciphertext bytes followed by one CRC-8/MAXIM byte (reflected polynomial 0x8C, init 0, xorout 0). The residue over all nine bytes is zero.

Decrypt the first eight bytes as two big-endian 32-bit words with the observed 32-round TEA variant. The decrypted layout is a little-endian 24-bit numerical value, little-endian 32-bit remote identity, and an 8-bit command. The numerical field is checked for freshness by the factory motor; the captured sample values happened to equal their command values. Do not infer universal replayability.

The reference decoder accepts an externally supplied local 64 KiB firmware image from the studied revision to obtain constants; they are not embedded in this repository. It refuses malformed framing, illegal symbols and CRC failures. A successful CRC is not authentication. The tool is offline and does not transmit or pair a device.

| Gateway command label | Command sequence | Observed repeats |
|---|---|---|
| Up | 05, 01 | 3, 4 |
| Down | 05, 03 | 3, 4 |
| Dimmer up | 01, 04 | 2, 4 |
| Dimmer down | 03, 06 | 2, 4 |
| Stop/pause | 05, 02 | 3, 4 |
| Pair attempt | 05, 5D | 2, 4 |

Gateway captures do not establish successful transmission, enrollment or exact RF timing. Preserve physical enrollment and factory freshness checks. Internal tagged events in the audit are not interchangeable with raw RF commands.

## UART observations

38400 baud, 8N1. Outgoing header 0x68, inbound header 0x86; address, class, command, payload length, payload, CRC16/X-25 little-endian. Total length payload + 7. Status class 02 command 01 length 16: direction at full-frame offset 5, logical 0–100 percentage at offset 6, raw position count LE32 at offset 10. See V1/V3 audit for remaining observations and uncertainty. UART is not the intended final transport.
