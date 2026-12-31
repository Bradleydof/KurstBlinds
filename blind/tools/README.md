# Offline configuration migration

These independently authored Python 3 utilities support the known stock, R14, R14a, R15, R16 and R17 source profiles. They do not access hardware and include no factory firmware or private device data.

Extract from your own verified full 64 KiB dump:

```sh
python blind_extract_state.py stock_read.bin blind_state.json
```

The JSON contains private pairing IDs, freshness records, calibration, saved encoder position and the complete native 4 KiB persistent area. Keep it private.

Apply only to the **same physical blind**, using your own exact supported, locally obtained full R16 or R17 template:

```sh
python blind_apply_state.py stock_read.bin blind_state.json migrated.bin --template local_r17.bin --blind-id 12345678 --same-unit
```

The illustrative hexadecimal ID must be replaced with a unique local ID; omit that argument when the source already has an expanded identity. The tool verifies the exact source and destination executable profiles, refuses mismatched state and preserves all native persistent bytes. Both R16 and R17 migration paths were tested offline with a real private stock dump; rejection of altered state and attempts to change an existing ID was also checked.

No firmware template or installer is included here. These utilities cannot generate the R17 executable from stock alone. Do not flash an offline image without a reviewed same-unit installation and recovery procedure. No cross-unit cloning.
