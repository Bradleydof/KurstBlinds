# R67 build provenance and distribution

Pinned upstream:
- [OpenBK7231T_App](https://github.com/openshwprojects/OpenBK7231T_App/tree/2d1e67227bb21eba531d422e5c0434c21793951a)
- [OpenBK7231N SDK](https://github.com/openshwprojects/OpenBK7231N/tree/07fd9e0e2da0aabaddab00be2a897589be235158) at sdk/OpenBK7231N
- [Berry](https://github.com/berry-lang/berry/tree/b9ce913d9d43bb296d9604bc0cb4f2f68a6b703f) at libraries/berry
- mbed TLS 2.28.5 source; Arm GNU 10.3-2021.10, Linux x86-64, Python 3, make, OpenSSL.

Gateway Dev supplied an overlay of 48 changed files and rebuilt RBL/UART application binaries. Public variant differs in an illustrative UI ID and fixtures. Nine host suites and OTA checks reported passed; independent fresh upstream reconstruction and physical smoke test of the exact public binary not established.

**Distribution gate:** the handoff explicitly says recovered app and SDK checkouts do not have a clear top-level general redistribution license. See [upstream licensing discussion](https://github.com/openshwprojects/OpenBK7231T_App/issues/191). Existing third-party notices must be preserved. This project does not assign its MIT license to upstream code or linked binaries. Embedded factory compatibility key material is also withheld. Until reviewed, the overlay and firmware images are not distributed here. No claim that this document alone constitutes a complete build or firmware download.

Intended image names after clearance: OpenBK7231N_1.0.79-GW003R67.rbl (OTA) and OpenBK7231N_UA_1.0.79-GW003R67.bin (UART app at 0x11000). They are different formats.
