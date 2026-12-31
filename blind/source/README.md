# Blind extension source (R14a–R17)

This is the independently authored source retained from the development packages, not a dump of the motor controller. The code uses the exact native ABI and fixed memory addresses identified on the tested AC1109/M100CE / HC32L130F8UA. R14a, R15 and R16 are historical source snapshots; R17 is the current scheduler. Their original logic is preserved; host-test device identities have been replaced with synthetic fixtures and the R16 header include adjusted for this layout.

- `r14a/`: administrative extension and packet encoder.
- `r15/`: transactional administration, adapter and native-state verification.
- `r16/`: hourly reporting and sleep scheduler.
- `r17/`: RF100 scheduling, bounded DMA residue handling, failure cooldown and native sleep integration. Contains the 1,826-byte independently compiled scheduler/guard extension and its corresponding source, not a combined image.

Run the five host suites:

```sh
cd blind/source
sh run-host-tests.sh
```

The public source subset passed the R14a 101-value/25-group mock, R15 70-assertion and 33-assertion adapter suites, R16 46-assertion mock, and R17 62-assertion mock. ASAN/UBSAN were enabled where the original tests used them; leak checking is disabled in the sandbox. These are offline tests, not hardware qualification.

## Exact offline R16 → R17 reconstruction

This is **not a stock-to-R17 installer**. Use only your own same-unit, double-read verified complete 64 KiB flash dump of the exact compatible already-installed R16 revision. The tool cryptographically checks the application after zero-normalizing only its telemetry ID field; all other bytes must match. It uses the independent R17 scheduler and 58 bytes of project-authored instruction replacements, checks the exact normalized output, and preserves your local telemetry identity and all 4 KiB of native persistent state.

```sh
python3 r17/apply_r17_offline.py --input /private/own-r16.bin --output /private/own-r17.bin
```

Offline reconstruction was checked against the private accepted R17 candidate using two synthetic identities and synthetic native-state bytes: exact application equality, all 13 expected changed sectors and state preservation. Invalid length, modified R16 application, wrong extension and R17-as-input were refused.

The provided extension was compiled in the original R17 development session from the corresponding C/assembly sources. To attempt an exact independent rebuild, obtain Clang, LLD and LLVM binary utilities from [LLVM's official releases](https://github.com/llvm/llvm-project/releases). Run `sh r17/build-extension.sh`. The script rejects a differing compiler output; a fresh exact ARM rebuild was not demonstrated here. No separate stock firmware, reconstructed native binary, original flash writer, device captures, compatibility keys or unit-specific images are included.

Do **not** flash the extension by itself. Do not use the offline output as a universal installer. Stock-to-R16 still depends on historical patch and flash-writer material with incomplete source/provenance; we are not redistributing it. The output image contains your original factory data and must remain private. No new flashing or hardware validation was carried out. See [blind safety and state documentation](../README.md).

Only independently authored material is distributed under the repository's MIT license. Original factory software and third-party tools retain their own rights. No affiliation with manufacturer.
