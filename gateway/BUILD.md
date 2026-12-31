# R67 build provenance — obtain dependencies yourself

**Distribution policy:** If redistribution rights are uncertain, KurstBlinds does not redistribute the material. Obtain SDKs, libraries, vendor utilities and toolchains directly from their original manufacturer or upstream maintainer and comply with their terms. No copies of disputed source, modified upstream files or linked firmware binaries are provided here.

## Exact development dependencies

| Component | Original source / version |
|---|---|
| Official Tuya BK7231N SDK | [Tuya's official SDK repository](https://github.com/tuya/tuya-iotos-embeded-sdk-wifi-ble-bk7231n) and [Tuya developer setup instructions](https://developer.tuya.com/en/docs/iot-device-dev/development-environment?id=Kaiuyfd4isvga) |
| OpenBeken application base actually used | [OpenBK7231T_App, pinned revision](https://github.com/openshwprojects/OpenBK7231T_App/tree/2d1e67227bb21eba531d422e5c0434c21793951a) |
| SDK fork actually used | [OpenBK7231N, pinned revision](https://github.com/openshwprojects/OpenBK7231N/tree/07fd9e0e2da0aabaddab00be2a897589be235158), at sdk/OpenBK7231N |
| Berry | [Original project, pinned revision](https://github.com/berry-lang/berry/tree/b9ce913d9d43bb296d9604bc0cb4f2f68a6b703f), at libraries/berry |
| Mbed TLS | [Upstream releases](https://github.com/Mbed-TLS/mbedtls/releases), historical development version 2.28.5 |
| Arm GNU compiler | [Arm official toolchain](https://developer.arm.com/Tools%20and%20Software/GNU%20Toolchain), historical version 10.3-2021.10 (GCC 10.3.1); consult [Arm support](https://support.arm.com/documentation/ka005611/1-0) for old releases |
| Build host | Linux x86-64, Python 3, make, OpenSSL |

The official Tuya SDK is the original vendor source, not a verified drop-in substitute for the pinned community SDK fork. Do not assume that a current SDK or a different toolchain reproduces R67. Obtain the exact historical upstream revisions if attempting reconstruction. The historical TLS dependency is not a current supported security baseline; keep development devices on a trusted LAN.

The private development build included 48 changed application/SDK files and locally generated RBL and UART application binaries. The sanitized candidate differs in an illustrative UI ID and test fixtures. Nine host suites and OTA checks were reported passed; a fresh upstream reconstruction and physical smoke test of the exact public candidate are not established.

The original handoff explicitly flags uncertain general redistribution permission. See [upstream licensing discussion](https://github.com/openshwprojects/OpenBK7231T_App/issues/191). Direct acquisition of an SDK does not grant permission to redistribute derivatives. Preserve applicable notices. KurstBlinds MIT applies only to independently authored materials for which the project has distribution rights. Factory compatibility key material is not supplied.

## Local build status

The dependency list documents provenance, not a complete build recipe. The necessary R67 overlay and linked images are withheld where rights are uncertain; merely downloading the listed upstream dependencies does not produce R67. A future independently distributable implementation or properly cleared integration would be required for a turnkey local build.

Historical output names (not downloadable from this repository): OpenBK7231N_1.0.79-GW003R67.rbl (OTA) and OpenBK7231N_UA_1.0.79-GW003R67.bin (UART application at 0x11000). Do not interchange these formats. No MC firmware or MC reference driver is part of this release.
