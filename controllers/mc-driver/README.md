# Independent controller reference driver

The development controller uses ESP32-P4 with an ESP32-S3 radio bridge and CC1101. It can send native F1 commands and receive KB1 RF100 telemetry. This directory is reserved for the portable driver, not the private master-controller firmware. The final public MC driver handoff has not been received; no implementation is claimed here.

Implementations must preserve the [wire contract](../../docs/RF100.md): RF100 outbound decoding, original F1 timing, exact counter correlation and durable reservation, STOP priority, safe destructive deadlines and no automatic destructive retries. Ordinary movement must remain available without administration capability probing.
