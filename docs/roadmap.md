# Local-control roadmap (not implemented)

The stock MAX1473 radio is receive-only. The proposed next step is an external 433.92 MHz OOK transmitter, using original UART pads MTX (PD00, package pin 4) for DATA and MRX (PD01, pin 5) for EN if electrical tests support this. Keep LED, local key, SWD, physical remotes, calibrated endpoints and factory protections intact. Verify power, logic levels, enable behavior, current, timing and radio compliance before wiring. No additional MCU if practical.

Desired features: open/close/stop, absolute 0–100% position targets, actual position reports during motion and on stop, battery reports around movements and periodically. Candidate telemetry cadence: 500 ms during motion, battery at start/end and every 12 h. This is a design direction, not a finalized protocol or tested hardware. Do not copy pairing or calibration sectors between units. Do not erase registrations or disable freshness checks. Preserve the existing dispatcher and fault/stop paths. Use local authorized hardware and qualify changes before installation.

The intended future C++ reference controller is not present in the original archive. No fabricated implementation is included in this release.
