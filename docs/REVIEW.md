# Code review and validation — HV RH v26.12.01.01

## Review findings addressed

1. A generic C-series speed byte of zero can select stored speed. The command encoder explicitly selects STOP for zero or quantized-to-zero demands; tested with CRC and exact fields.
2. A 10 A normal limit can exceed the desired target during startup boost. The adapter caps the inferred normal setpoint at 8 A and rejects settings below the specified 1 A normal minimum. Hardware scaling remains quarantined.
3. Communication recovery must not re-arm motion. Safety core latches disarm at 150 ms stale command or any failed prerequisite, requires neutral input plus a fresh explicit arm, and stops immediately on invalid data or invalid timing. Runtime never commissions or arms it.
4. Wrong-node OTA is rejected by role metadata and a compiled board/role marker, in addition to image size, SHA256, pairing key and ESP image validation. Interrupted writes abort the update; SHA state is freed. Application images only; no network partition-table changes.
5. SRVR verifies manifest paths stay inside the package and validates image digest/magic/marker before networking. It bypasses environment proxies to avoid exposing the LAN pairing header through a proxy.
6. USB serial must not share the 5B RS485 UART pins. HMI diagnostic builds use USB CDC.

## Validation performed

- Arduino CLI 1.6.0, ESP32 core 3.3.8: CTRL, RH and CTRL-TS diagnostic builds.
- Native C++ AddressSanitizer/UndefinedBehaviorSanitizer tests: packet codec, corruption, truncation, replay, stale replies, timeout, restart, duplicate role, millisecond wrap, configuration validation and 100,000 malformed frames; stream parser coverage.
- Motion/Modbus tests: prerequisite arm, neutral arm, stale timeout, no automatic rearm, immediate inhibit, NaN input, reversal through zero, current bounds, zero-demand STOP, register encoding CRC.
- Python loopback HTTP integration tests: automatic update to a different version, pairing headers and image transfer, subsequent version match without repeat upload, modified image rejection and traversal rejection.

## Limits of evidence

Compilation and host tests do not verify W5500 link behaviour, RS485 polarity/turnaround, actual OTA flash/reboot/power interruption, current limit behaviour, display rendering, mechanical stopping or a physical E-Stop. No hardware was attached. Python tests exercise SRVR against a fake node, not the ESP HTTP upload handler on hardware. The firmware uses synchronous WebServer upload handling, which can interrupt normal heartbeat processing during OTA; this release is permanently motion-inhibited. A future live-motion release must gate OTA behind physically verified disable and ensure safe independent watchdog behaviour.

HTTP identity and UDP CRC are not cryptographic authentication. This release is for an isolated trusted LAN. No signed manifests, TLS, secure boot, automatic rollback, native app bundles, HMI OTA relay or live motion command path is claimed. `/api/info` reports idle and motion_locked as true because no motor-write or enable path exists; these fields MUST be tied to verified physical/runtime state before any live output path is introduced.

Upstream ESP32 core/TinyUSB initializer warnings and a board-generated macro warning remain. Project misleading-indentation warnings were corrected. Neither warning class is represented as hardware validation.
