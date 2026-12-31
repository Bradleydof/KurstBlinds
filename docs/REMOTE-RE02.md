# Factory remote reverse engineering (RE02)

The unmodified handset contains 16 KiB flash. Structural inventory: 9,634 instruction-candidate bytes (4,587 instructions), 986 bytes data/tables/vectors/padding, 5,755 erased bytes and 9 persistent bytes. Every byte accounted for does not mean every electrical behavior is proven.

A six-input 2×3 matrix and P32 selector choose normal (high) or administration (low). Physical labels are inferred from the owner's description and stock motor behavior. Approximate full scan 22 ms, three changed scans for debounce, holds 2.2 and 5.5 s. Four normal RF repeats; movement can extend repeat budget every ~220 ms. No transmitted release opcode identified.

All 60 normal table entries (hex); dash means no matching stock action established, not a universal no-op.

| Input | Normal short | Normal hold | Normal extended | Admin short | Admin hold | Admin extended |
|---|---|---|---|---|---|---|
| UP | 01 up | 11 — | 21 — | 41 admin up | 51 — | 61* |
| STOP | 02 stop | 12 preset recall | 22 — | 42 stop | 52 — | 62* |
| DOWN | 03 down | 13 — | 23 — | 43 admin down | 53 — | 63* |
| UP+STOP | 09 — | 19 clear temporary state | 29 — | 49 — | 59 — | 69* |
| STOP+DOWN | 0A — | 1A clear temporary state | 2A — | 4A — | 5A — | 6A* |
| All front | 0C — | 1C — | 2C — | 4C — | 5C — | 6C* |
| PROGRAM | 0D enrollment/removal transitions | 1D — | 2D — | 4D removal transitions | 5D enroll | 6D* |
| LIMIT 1 | 0E — | 1E — | 2E — | 4E stop | 5E save endpoint 1, jog | 6E* |
| LIMIT 2 | 0F — | 1F — | 2F — | 4F stop | 5F save endpoint 2, jog | 6F* |
| Both limits | 10 — | 20 save preset, jog | 30 — | 50 — | 60 reverse orientation, jog | 70* |

* No stock action established; these admin extended holds overlap patched remote slot query opcodes. Handset has no F5 selective removal opcode. Avoid assuming these holds are inert.

Native admin 41/43 invoke actions 14/15, alternate target ±20 encoder counts or distant target with timing control. Static landmarks 47CE/47D8 dispatch, 6EEA flag, 70F0/7118 target, 6CD4 timing; 50/101 cycle thresholds (~344/~694 ms). Owner reports short jog and sustained hold-to-move, but exact relationship of repeats, duplicate suppression and release is unqualified. Do not treat it as a verified dead-man control.

## Other observations

- 3A00 counter checkpoint (every 26 commands); 3C00 identity seed; 3E00 manufacturing flag B1 normal/A1 manufacturing.
- Command tables 27E0/285C, factory six-key sequence 28D8.
- Factory RF test B1 uses ten repeats and identity suffix F; no matching stock blind operation identified.
- Manufacturing state machine tests keys, selector, LED and RF then persists normal flag and resets.
- Dormant provisioning record builder, inverse cipher, erase/program and oscillator-trim utilities; no reachable normal UART parser or wireless flash operation established.
- Counter rollback up to 25 increments after battery removal if prior saves succeeded; save failures ignored. Do not emulate this persistence scheme.
- Single shared TX buffer can be overwritten by new commands before transmission finishes. Static path, not measured frequency of corruption.

The recovered codec matched 18 archived RF frames. Selected instruction-level tests verified the codec and all 60 dispatcher entries. RE02 added 93 checks. Original binaries, shared keys, raw listings and device identities remain private. Physical mappings, factory fixture behavior and complete replacement-firmware equivalence are not proven. No remote replacement firmware is necessary.

See [RF100 protocol](RF100.md).
