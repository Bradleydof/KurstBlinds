# Kurst AC1109 — firmware audit, pass 2

Source: original 65,536-byte SWD dump (private image hash withheld). This is an incremental static audit, not a flashable image. Original remains unchanged. Pass 1 included separately in archive. No target execution or independent second readback was performed.

## Control flow and compiler structure

The new worklist traversal starts from both vector tables and explicit startup/indirect initializer roots. It follows direct branches and calls and handles the two compiler switch helpers at 1FF0 and 8B20. For each helper, the first byte after BL is count N; following N+1 bytes encode halfword offsets relative to the following byte address (Thumb bit removed for instruction lookup). The last entry is default. This avoids decoding those particular inline data tables as fallthrough instructions. LLVM is restarted at addresses missing from the original linear decode. This pass finds 14,894 candidate reachable instruction addresses, 392 entry/call targets (including IRQ wrappers), 851 direct call sites, 16,349 edges, 126 switch case entries across 15 switch sites, 1,585 PC-relative literal references and 66 unresolved indirect transfer sites. These are analysis counts, not proven function counts or coverage percentages. Indirect dispatch, tail-call ownership, data/code collisions and infeasible paths still need manual refinement. Some unresolved sites are known returns or switch helper branches; they remain visible rather than silently dropped.

Files: reachable_instructions.csv, cfg_edges.csv, call_targets.csv, switch_cases.csv, unresolved.csv, vectors.csv, reachable_literals.csv. `audit_v2.py` reconstructs them given original binary, LLVM objdump, blind.elf and full_disassembly.txt. Use `python audit_v2.py /path/to/blind_original.bin` from the archive directory. ELF is only a wrapper around original flash; it contains no original symbols.

## Boot/update discovery — critical

- Normal boot handoff at 2274 masks SP using 2FFE0000 and compares to 20000000, disables interrupts, loads application reset vector and MSP, and calls reset handler. No whole-application cryptographic check occurs in this particular function. Do not equate that with proof no other verification exists.
- Update path D26–D60 interprets a 16-bit image-relative offset; if zero, calls 76E with start 3000, end C000; then programs 64 bytes at application base + offset. This directly demonstrates the updater erases 3000–BFFF inclusive, including 9BF0–BFFF, which is currently empty. Do not put an extension there and expect a factory update to preserve it. C000–EFFF is outside this particular erase range but not proven reserved for extensions or safe from other paths.
- Erase loop 76E increments 512 bytes and verifies erased bytes afterward. Application 4634 erases a sector, programs bytes, verifies them. This proves firmware's expected sector stride; hardware geometry should also be verified against vendor programming documentation before writing.
- Update completion D62–DBE computes additive unsigned byte sum over [3000,3000+length) with 750; compares to supplied value before successful handoff. This is a transfer integrity check, not evidence of digital signature verification.
- Application A1 handler at 55E4 includes update-related operations. Do not exercise this class while testing control commands.
- flash_sectors.csv includes SHA-256 for each of the 128 512-byte sectors for eventual independent readback checks and sector-specific rollback verification.

## Memory budget

Vendor HC32L13x datasheet Rev2.1 pp40–41: 8 KiB SRAM at 20000000–20001FFF. Source: https://unirec.ru/upload/datasheets/DS_HC32L13xSeriesDatasheet_Rev2.1.pdf . Application scatter descriptors at 9AD0 / 9AE0 initialize 0x100 bytes of data and zero 0x858 bytes, through 20000957 inclusive. Initial MSP is 20000958. The zeroed area may include stack reservation; do not allocate it as free. Above MSP, 0x16A8 = 5800 bytes remain physically available; candidate extension RAM, NOT established free. Highest directly loaded SRAM address in this traversal is 20000958; dynamic addresses still need verification. Application and bootloader share RAM at different times. Confirm stack low-water mark, IRQ nesting and live memory before reserving RAM. Use dedicated linker region for any eventual extension; do not relocate factory stack blindly.

## UART control classification

3F2C checks inbound frame header, length and CRC. It then stores lower six bits of address, refreshes an awake timer, dispatches classes. Class 02 subcommands 01 status (934C), 02 stub (9260), 03 extended report (9264), 04 copies 64 bytes of internal data into an outgoing report (9430). Class 01 contains direction, stop, position and settings actions via 6E8C. `switch_cases.csv` resolves the exact branch addresses for the dense command tables at 4FC0 and 4FDE, and motor dispatcher 6FA6. Additional sparse cases are handled by compares. Class 03/01 modifies persistent configuration (4F38 -> 68EC); payload reads include offsets 0,2,3,4,5,6. This is not a read query. Class B1 (5164) contains manufacturing/test-like functions; class A1 (55E4) includes update paths. No administrative operation should be tried blindly. Use read-only status query first; no arbitrary input fuzzing on powered motor.

## Safety paths — preserve

- 6A80 checks actual position and commanded target in both directions and invokes 71A8 if exceeded. Calibrated limits are also checked when a specific motion-state flag is set. Do not assume every factory operating mode applies the same endpoint logic.
- 6B0C is a separate fault-related stop path called from scheduler after analog sampling. While moving, after a progress-related threshold it compares a measured halfword to a configuration halfword. It also independently stops if a 32-bit measurement reaches 10000. Both stop branches call 9130, which increments a direction-dependent persistent statistics field. Exact physical units and threshold meanings require hardware evidence; do not label them as calibrated amps or stall times.
- 6CD4 handles timed motion/step sequencing and can issue a stop independently; preserve its counters and state flags.
- 71A8 invokes 7AD8 for active motion states. 7AD8 changes direction-specific timer compare and channel enable state and clears motion flags; it then returns via normal reporting paths. Preserve this path for all Kurst stops.
- 88D8 writes 1E then E1 to 40000F80, consistent with watchdog servicing. It is called from the periodic scheduler. Vendor peripheral map groups this address with timers and watchdog. Timeout configuration and actual behavior under failed extension execution still require validation.
- SysTick vector at 7B38 increments periodic counters; scheduler 781C uses thresholds >0, >10, >100, >1000. Real clock period is not yet established. 5FD0 executes WFI and manages sleep, consistent with observed SWD stalling. Avoid blocking logging or networking within motor timing paths.

## Peripheral references

mmio_candidates.csv lists reachable literal addresses in peripheral and ARM system regions. Grouped by vendor datasheet p40: 40000000 UART/LPUART block; 40000C00 timer/watchdog block; 40002400 analog block; 40020000 flash controller; 40020800 includes CRC region at 40020900; 40020C00 port control. Some observed addresses fall in reserved ranges or have offsets that must be resolved against the reference manual. This is not yet a netlist or a complete register-level map. Verified user continuity: UART MTX/MRX and local KEY/LED plus SWD header. Board driver/sensor pin mapping needs measurement or schematic tracing.

## Remaining release gates

1. Independent flash readback comparison, motor isolated mechanically before debug/programming, confirm exact target sector erase and safe restore procedure.
2. Test ordinary physical remote and local UART query with stock firmware. Confirm response, motion/limit direction, sleep/wake, supply measurements. Pairing state machine reconstructed statically in pass 1, successful enrollment on actual motor not yet established.
3. Resolve remaining indirect control transfers, all command payload semantics, clock/interrupt configuration, sensor units, live RAM/stack margin and all flash writer call paths.
4. Prefer native local UART bridge if appropriate; otherwise design narrow additive extension at factory command dispatcher with no bypass of enrollment checks or motor protections. Validate in offline harness and staged physical tests. No flashable patch is supplied.

## Regression

Pass 1 verifier was rerun against the original input and all 18 distinct RF captures and 5 UART captures passed. This verifies the offline algorithms against known examples, not the full motor application or on-air operation. No hardware validation or complete recovered C source is claimed.


**Public snapshot note:** Raw disassembly, vendor binaries, generated instruction/literal dumps and private fixtures mentioned above are not distributed. Only selected analyst-authored maps accompany these historical notes. V3 supersedes earlier findings.
