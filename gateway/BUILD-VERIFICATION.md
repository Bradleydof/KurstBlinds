# R67 source kit — clean build verification (2026-12-31)

The original [R67 source-only kit](KurstBlinds_R67_Source_Kit.zip) was downloaded and compared byte-for-byte with the previously published archive. SHA256: `da6da6bc33876e3c47d2b67e4a807b12bb5227bd50ce779701c486997bb35f30`. Its SHA256SUMS checks passed. This report supersedes the earlier "full target build not verified" statement inside the unchanged historical kit.

## Verified inputs and steps

- Fresh checked-out copies from the archived upstream Git object databases at the three exact commits documented in [BUILD.md](BUILD.md); no old objects or prebuilt application were reused in the new target compilation.
- GNU Arm Embedded Toolchain 10.3-2021.10 (GCC 10.3.1), existing archived mbed TLS 2.28.5 dependency, SDK-provided packagers and local stock compatibility material. Third-party dependencies remain separate from this repository.
- All nine sanitized host suites passed, including MQTT commands, RF100 vectors, SPI, administration and post-capture RSSI validation.
- `prepare-r67.py --check-only` then normal preparation verified all 25 integration files against their exact upstream blobs and output hashes, reconstructed 21 original Kurst modules, and built a local preview. No owner-specific compatibility key was printed or published.
- The published `rebuild-r67.sh` ran to completion with exit code 0 on the fresh tree, including compilation, linking, SDK packaging and OTA packaging. The two unknown-provenance SHA utility files excluded from the kit were not needed.
- `verify_r67.py` passed on the resulting files, confirming header and payload CRC, AES/gzip decode equality with the raw binary, exact embedded UI, UART-offset equality and R67 revision identification.

## Produced locally (not distributed)

| Build artifact | Bytes |
|---|---:|
| Application | 996,556 |
| RBL OTA | 604,800 |
| UART application (offset 0x11000) | 1,150,832 |
| Combined QIO image | 1,220,464 |

These are observed build sizes, not guaranteed sizes for every future toolchain. The RBL was below the 679,936-byte limit enforced by the build script. The application and packages remain private; the public kit intentionally does not include any factory dump, private key, SDK checkout, linked image or manufacturer toolchain.

This demonstrates that the published source kit produces a complete R67 firmware locally; it does not demonstrate bit-identical reproduction of the previously flashed development build or on-hardware operation of this exact newly built image. No hardware changes, flashing, transmission, or new bench testing were performed.
