# HV RH v26.12.01.05 — code review

Scope: all current framework, Ethernet/RS485 parsing, configuration persistence,
read-only motor diagnostics, motion core, firmware OTA handler, native SRVR,
manifest validation, build workflow and complete-release packaging source.
Reference layout: HV-P2P main f125be48b002c3b8cb33effc0f34cf6e928a9016.

## Fixed for this revision

- Motion Speed=0 could retain an existing non-zero ramped value. It now forces
  immediate zero. Reducing the speed ceiling also clamps existing demand.
- Firmware deadband accepted up to 49%; it now matches the requested 0–25%.
  Speed remains 0–100%; ramping remains 0.0–5.0 s. Preview uses 0.1 s increments.
- Invalid role arguments could index before peer-status arrays. Public accessors
  now reject invalid role values.
- Buffered driver replies could be accepted after a delayed loop exceeded the
  request timeout. Pending responses expire before buffered-byte processing.
- Firmware OTA completion state is consumed before responding/rebooting.
- Native SRVR did not require a manifest's version text to appear in its image.
  It now checks formatted version identity as well as digest, board and role.
- Missing status version or non-boolean readiness flags cannot authorize upload.
  Status decisions are factored into tested code used by the live client.
- Native HTTP reply buffers are bounded for status and upload responses; hard
  request deadlines remain 2.5/30 seconds. Redirects/proxies remain disabled.
- Packaged startup checks previously swallowed bundled-firmware validation errors.
  Startup smoke mode now fails unless both CTRL and RH bundles load correctly.
- Volume-root manifest prefix handling was corrected; reserved IPv4 address
  classes are rejected. Canonical path/digest checks remain enforced.
- Native application version comes from VERSION.txt. Mac bundle short/build
  metadata now uses valid three-part numeric fields.
- Versioned root sketches/SRVR/tools follow P2P; shared framework copies are
  verified byte-for-byte before building.
- Complete Release publication checks all three application archives against
  the standalone firmware, records source commit and hashes every payload.
- Branch pushes no longer duplicate pull-request build runs. Intermediate
  firmware is labelled BUILD ONLY and kept briefly; the Complete Release is
  the recommended download. Native platform ZIPs remain separately available.

## Preserved protections and remaining limitations

The runtime still has no motor-write/enable path and operationalReady is false.
Unverified E-Stop/enable pin assignments stay -1. Lens pins/voltages are not
invented. The current-limit adapter is quarantined pending real driver/current
verification. Nodes do not depend on SRVR for normal diagnostic operation.
Public binaries contain no pairing key and refuse OTA. The HTTP OTA protocol
is trusted-LAN only, not signed firmware or secure boot. Firmware reports idle
and motion_locked true because outputs are permanently inhibited; these must
be linked to verified physical state before introducing live motion.
CTRL-TS is a diagnostic RS485 endpoint; native display rendering, operational
settings synchronisation and the HMI OTA relay remain unfinished. The preview
is not the device GUI. Hardware Ethernet, RS485 turnaround, interrupted flash,
current limiting and mechanical stopping still require bench verification.

## Evidence

Native C++ ASan/UBSan tests cover packet codec, malformed/truncated frames,
CRC, reply freshness, timeout/restart/conflict/wrap, configuration, 100,000
malformed inputs, neutral-arm/no-auto-rearm, zero-speed stop, reduced-speed
clamp, deadband bounds, reversal and Modbus STOP/current/CRC.
Host packaging tests reject missing platforms and mismatched embedded firmware;
archive-staging tests exercise checksums/retries/cache handling.
GitHub compiles the three firmware targets with ESP32 core 3.3.8, builds native
C++ SRVR on all three platforms, runs manifest/status validation tests and
checks deployed application startup. Mac archives are extracted, signature
checked and reopened. Complete Release is gated on all these jobs succeeding.
No new hardware verification or actual-node OTA result is claimed. Native
network upload is reviewed and startup-tested; automated tests of readiness
use the live decision function, not a physical ESP32 or real flash operation.
