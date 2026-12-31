# R67 source-only local reconstruction (experimental release candidate)

**[Download the source kit](KurstBlinds_R67_Source_Kit.zip)** · SHA256 `da6da6bc33876e3c47d2b67e4a807b12bb5227bd50ce779701c486997bb35f30`


The development handoff contains 48 changed files. This kit contains 21 KurstBlinds modules, 25 hash-locked integration recipes (only newly inserted/changed lines and numeric references to the user's local upstream files), the original host tests and local build/verification scripts. It deliberately contains no vendor SDK checkout, complete upstream files, toolchain, factory dump, prebuilt firmware, or factory compatibility key. Two copied Alibaba SHA-256 utility files are omitted because their license was not established and no caller was found in the handoff overlay. A clean full firmware build subsequently passed without these files; see [build verification](BUILD-VERIFICATION.md).

## Obtain dependencies directly

- [Tuya official BK7231N SDK](https://github.com/tuya/tuya-iotos-embeded-sdk-wifi-ble-bk7231n) (vendor reference; **not** a tested drop-in substitute for the community fork below).
- [OpenBK7231T_App](https://github.com/openshwprojects/OpenBK7231T_App/tree/2d1e67227bb21eba531d422e5c0434c21793951a), exact commit `2d1e67227bb21eba531d422e5c0434c21793951a`.
- [OpenBK7231N](https://github.com/openshwprojects/OpenBK7231N/tree/07fd9e0e2da0aabaddab00be2a897589be235158), exact commit `07fd9e0e2da0aabaddab00be2a897589be235158` at `sdk/OpenBK7231N` under the app checkout.
- [Berry](https://github.com/berry-lang/berry/tree/b9ce913d9d43bb296d9604bc0cb4f2f68a6b703f), exact commit `b9ce913d9d43bb296d9604bc0cb4f2f68a6b703f` at `libraries/berry`.
- [mbed TLS 2.28.5](https://github.com/Mbed-TLS/mbedtls/releases/tag/v2.28.5) source as `mbedtls-2.28.5.tar.gz` at the app root (verify archive provenance and expected top-level directory).
- [Arm GNU Toolchain](https://developer.arm.com/downloads/-/gnu-rm), historical version 10.3-2021.10, Linux x86-64, Python 3, make, host C compiler, OpenSSL, Git. Obtain the SDK's packaging utilities from their original source with applicable permissions.

Use exact pinned checkouts, including required submodules and packagers. Do not assume that arbitrary newer upstream or compiler versions reproduce this historical firmware. The historical TLS dependency is not a current supported security baseline; use a trusted LAN.

## Prepare and build

Set `KIT` to the absolute path of this source kit and `APP` to a clean local checkout of the pinned app. The stock dump must be an original verified 64 KiB flash dump of your own compatible AC1109/M100CE blind. It is never uploaded or modified.

```sh
python3 "$KIT/test-source-kit.py"
python3 "$KIT/prepare-r67.py" --app "$APP" --stock-dump /path/to/own_stock.bin --check-only
python3 "$KIT/prepare-r67.py" --app "$APP" --stock-dump /path/to/own_stock.bin
cd "$APP"
R43_CHANGED_FILES="$APP/.kurst-local/changed-files.txt" bash "$KIT/rebuild-r67.sh" /path/to/gcc-arm-none-eabi-10.3-2021.10/bin
python3 "$KIT/verify_r67.py" "$APP/output" "$APP/.kurst-local/gw003-preview.html"
```

The preparer checks the exact pinned revisions, original blob hashes and SHA256 of every reconstructed integration file before writing anything. It injects the compatibility key from the owner's verified original dump into the local C and UI templates. Keep the modified app tree, generated preview and firmware outputs private. No key is printed. A synthetic host-test key is never used for the target build.

The original build script produces `output/1.0.79-GW003R67/OpenBK7231N_1.0.79-GW003R67.rbl` (OTA) and `OpenBK7231N_UA_1.0.79-GW003R67.bin` (UART application at 0x11000). These are different formats. Do not flash until verification passes. Back up your exact gateway first.

## Verification and limitations

The original handoff manifest verified and all nine host suites reran successfully. All 25 pinned upstream file references were separately matched against the actual source retrieved through GitHub and checked by an aggregate 64-bit text fingerprint. The recipes were then round-tripped byte-for-byte against the handoff files with synthetic baseline fixtures. Local materialization verifies each real upstream blob and each resulting file using exact cryptographic hashes. All 21 Kurst modules are recovered byte-for-byte when the same compatible local key is substituted. The subsequent [clean-build verification](BUILD-VERIFICATION.md) established a successful end-to-end target compilation, linking, packaging and offline image verification using the exact published source kit, pinned upstream checkouts and GNU Arm 10.3.1. The two omitted SHA utilities were not required. The original ZIP remains byte-for-byte identical to the verified source input; its internal BUILD.md predates this later target verification. Physical qualification is still outstanding.

## Distribution boundary

Only original project code and its integration changes are intended for redistribution. No blanket license is asserted for upstream code or linked firmware. Obtain dependencies directly under their respective terms; see the upstream [license discussion](https://github.com/openshwprojects/OpenBK7231T_App/issues/191). The delta representation avoids copying unchanged third-party source into the package but is not a legal determination about every derivative. Preserve applicable notices. Do not distribute the generated full tree or linked images without permission. No MC driver or private MC firmware is included.
