# Kurst / AC1109 factory firmware audit — pass 1

Input: `blind_original.bin`, 65,536 bytes (private image hash withheld). Original binary is not duplicated here. One SWD dump only; independent readback remains outstanding. No target changes were made.

## Evidence and boundaries

Actual ARM Thumb disassembly from the original image with LLVM objdump. `symbols.csv` contains 65 analyst-assigned labels; the evidence column describes the observed instructions. Candidate call and PC-relative literal indices are linear sweep aids, not proven complete control-flow graphs: embedded tables and literals can decode as fake instructions. The disassembly has analyst annotations at selected locations. The Keil-style switch helper at 0x8B20 consumes inline byte tables; the data after its calls is not ordinary code. The private original verifier independently decoded 18 unique RF frames and verified five UART frames. The public replacement uses synthetic tests; original captures are withheld.

## Image layout and startup

- 0000–2357: populated boot image. Initial SP 20000640, reset vector DD. Boot banner BL_AC1011_0.1, May 22 2021 10:16:58.
- 2358–2FFF: all FF.
- 3000–9BEF: populated application image. SP 20000958, reset vector 30D5. Banner M100CE, AC1109, Jul 26 2021 08:55:08. Main at 97F8. Data initialization descriptors 9AD0–9AEF: copy 0x100 bytes from 9AF0 to 20000000, zero-initialize 0x858 bytes starting 20000100. Thus initialized data plus zero-initialized range ends at 20000958, the initial stack address; do not assume any spare RAM near this boundary.
- 9BF0–EFFF: 21,520 bytes all FF in this image. Not verified to be unused by all update paths.
- F000–FFFF: persistent / reserved region. F000 contains 12 non-FF bytes, purpose unresolved; F400 remote table, F600 configuration, F800 saved position. Other areas erased in this snapshot.

Bootloader 2274 checks the application SP mask, disables IRQs, sets SP and calls the application's reset vector. Boot receive parser 3CC verifies inbound framing and CRC. The update code at D26–DBE writes application data and checks an additive byte sum via 750 before jumping. Do not infer that a patched image is safe to write just because no cryptographic signature has been observed on these paths. Complete update behavior, flash geometry and protection need checking before writing.

## Runtime and hardware

97F8 -> 88D8, 6494 then main loop 80F0 and either 781C or 7FB0. 781C services tasks at three counter thresholds, not proven wall-clock periods. 5FD0 contains WFI and low-power handling. This supports (but does not prove) the observed SWD sleep issue. Motor control state, position control, timer compare writes and ADC filtering are separated from RF parsing. 6E8C is a common action dispatcher reached by serial and RF paths, and 970C chooses motion direction/target. 6A80 performs directional bounds/target checks, calls 71A8 on stop condition. 6BF4 is bounded feedback adjustment, 7AD8 stops hardware timer output. 950C computes an eight-sample average from analog read routine with scaling. ADC units, GPIO and interrupt ownership, stall/overcurrent detection, watchdog, and timing bounds still need explicit audit.

## RF and registration

Wire structure in captures: FFFE prefix, 72 bits represented by 3 symbols each (100=0,110=1), trailing 00. Decoded 9-byte frame includes 8 ciphertext bytes and CRC8/MAXIM, checked over all 9 bytes. 90D8 calls CRC routine 3E2C then 32-round TEA-like routine 7EF8 with initialized constants; output fields are 24-bit little-endian numerical value, 32-bit little-endian remote ID, 8-bit command. All 18 unique frames verified. Repetition policy belongs to the transmitter and is not fully validated on-air.

Known virtual commands from labels: UP frames 05 x3 then 01 x4; DOWN 05 x3 then 03 x4; Dimmer UP 01 x2 then 04 x4; Dimmer DOWN 03 x2 then 06 x4; PAUSE 05 x3 then 02 x4. Captured pairing attempts each 05 x2 then 5D x4. All captured numerical values happen to equal command byte; not proof all remotes operate this way.

Remote table at RAM 20000540 and flash F400: 20 slots of two uint32 values (identity, numeric reference), count byte at +A0. Unit-specific registration values withheld. Lookup 4A40 checks exact or masked identities; 4AC0 compares freshness. 67A4 registers identity and sets reference then writes table; 6800 removes entry by moving last slot; 686C loads/clears; 68B4 persists numerical reference. 7720 filters repeated numeric values and calls 68B4 periodically. Keep this factory validation intact.

RF state processing 71D8 -> 5754 -> 4884 / 468C / 4924. Transition table at 9A48 contains 16 rows of four halfwords, zero terminator; raw rows exported. Candidate pairing path: local button events drive the state machine; 4884 handles state 1001 by setting a countdown and emitting notification; table contains event 305D while state 1001 -> 1004; state 1004 invokes enrollment function 67A4. This is strong static evidence for local enrollment gating and consistent with captured pair command 5D. Actual button timing, acceptance, and successful enrollment still need controlled motor test. Failed prior Tuya pairing logs demonstrate receipt at the transmitter, not reception at motor. Do not erase registrations to test this.

## UART (38400, observed 8N1)

Outbound: [68, address, class, command, payload_len, payload..., CRC16 low, high]. Inbound 3F2C requires header 86, total length payload+7, matching CRC and dispatches classes 01,02,03,A1,B1. CRC16/X-25 verified on five captured status frames; app hardware CRC routine 3DF0. Class 02 subcommand 01 invokes 934C status response; class 02 subcommand 03 invokes 9264 extended data response. Class 02/02 leads to a return-only stub. This is static evidence, not tested by sending packets. Class 01 handler 4FB0 reaches shared action dispatcher, some branches modify settings or reset; do not experiment with unclassified commands. Class 03 config, A1/B1 paths require more mapping.

Status frame class 02 command 01 length 16: payload offset 0 direction (0 stop,1 up,2 down), 1 actual percentage (00–64), 2 FF filler, 3 motion-derived measurement (units unknown), 4 state/config byte, 5–8 raw unsigned little-endian position counter, 9–10 filtered analog-related value, 11 settings flag byte, 12 status bitfield, 13–14 internal measurement/control value, 15 FF filler. Direction and percentage confirmed with user capture and firmware routines 6E4C/6DF4. 72FC calculates percentage from calibrated endpoints; 72C0 does inverse interpolation. Actual units of telemetry values not assigned without hardware mapping.

## Persistent data / calibration

F600 24-byte config record copied from RAM 200005E4. Endpoints at +8,+12 and another position parameter at +16. Unit-specific endpoint and position values withheld. Keep original limits and settings. 4634 disables interrupts, invokes erase and byte programming, then compares readback. Verify sector geometry and all other users before any patch. Never assume flash beyond apparent application length is safe during factory update.

## Engineering approach

1. Keep original image immutable, make an independent readback (faster SWD first), preserve configuration regions separately. Record firmware SHA and unit association.
2. Trace all motor safety logic and UART subcommands; match peripheral access to HC32 register definitions, and establish a code-vs-data control-flow graph with indirect jump tables. Test using offline emulation with stubbed MMIO and golden captures.
3. Prefer preserving original motor control and RF compatibility. Add a local command source at shared dispatcher rather than writing motor outputs directly. Consider using the existing serial interface before changing factory code.
4. Before binary patching: prove boot/update integrity rules, erase block size, live RAM/stack budget, interrupt and timing interactions, branch reach and Thumb ABI. Instrumentation-only patch first, then non-motion command; test with motor mechanically safe; finally verify limit, stall, reset, sleep, battery and remote regression behavior.

Not finished: complete recovered C, full function boundary and CFG coverage, peripheral map, precise timing, all admin commands, confirmed working pairing, safe reflash method, hardware validation. This pack is an audit baseline, not a replacement firmware or proof that arbitrary changes are safe.


**Public snapshot note:** Raw disassembly, vendor binaries, generated instruction/literal dumps and private fixtures mentioned above are not distributed. Only selected analyst-authored maps accompany these historical notes. V3 supersedes earlier findings.
