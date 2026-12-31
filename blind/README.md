# HC32L130 blind extension — R17

The tested AC1109/M100CE blind retains its stock receive path, motor protection, calibration and remote compatibility. Added raw OOK TX on MTX/PD00 with optional active-high EN on MRX/PD01. Both EN-equipped and DATA-only transmitters use the same R17 build. See [wiring](../docs/R17-R67.md).

## Persistent state and installation boundary

64 KiB flash, original application/boot bytes 0000–EFFF, native persistent region F000–FFFF. Preserve all 4 KiB of the unit's native state:
- F400 paired remote identities and freshness records.
- F600 endpoints, orientation, preset and factory settings.
- F800 saved encoder position.
- A3FC is the custom telemetry ID (outside native state); assign a unique ID locally.

Never clone another blind's native state. Obtain two identical full reads and hash them before programming. Electrically isolate motor, verify exact stock profile, halted safe context and flash idle. Write only application sectors, verify each sector and full readback. Do not reset after uncertain writes. Restore only a verified same-unit image; older counter snapshots can be stale.

Supported stock application SHA256 (0000–EFFF):
9cf5dfde5715c28d52dd9a4bd8865836325b39c82c7f642f122959198d593413

## R17 changes

DMA ownership helper recognizes inactive count residue 0–529 only with zero companion configuration/source/destination. It does not forcibly acquire active channels. Retry cooldown 11/22/66 seconds; native motor safety and F1 RX retained. TIM2 nominal 16 MHz ARR=1599 and compare=800; active completion timeout 160 native ticks. R17 changes 13 sectors relative to R16. Both development units installed; scope observed clean 100 us preamble. Transient TX disappearance and recovery remain under investigation.

[Original extension source, five host-test suites, an independently compiled R17 scheduler and exact offline R16-to-R17 reconstruction](source/README.md) are available. The original factory application, historical unclear-provenance patch bytes and flash writer remain withheld. This is not a stock-to-production installer; never use the independent extension alone as a flash image. Offline reconstruction does not perform hardware writes. Generic stock-to-production installation has not been independently hardware-qualified.

See [protocol](../docs/RF100.md), [remote RE](../docs/REMOTE-RE02.md), and [historical GreatFET read notes](../tools/greatfet/README.md).
