# HV application delivery standard
User-approved on 2026-12-01: deliver ready-to-run Intel Mac, Apple Silicon Mac and Windows x64 applications from GitHub. No separately installed Python runtime or Python launch scripts for application users.
Naming: HV RH vYY.MM.DD.Rev for complete releases; platform application archives use HV RH SRVR vYY.MM.DD.Rev macOS Intel.zip, macOS Apple Silicon.zip, Windows x64.zip.
Baseline inspected: hudorvis/HV-P2P commit 028aebb89945593f88afe886c9f262bf6285fad6; .github/workflows/complete-build.yml.
Preserve P2P's separate firmware/app jobs, architecture verification, packaged startup checks, original application archives inside Complete Release, source provenance and SHA256 checksums.
HV-RH uses native C++/Qt instead of P2P's packaged Python/PySide/Nuitka backend, following the explicit user request. Firmware and SRVR use P2P-style versioned root folders; tools contains build helpers and the canonical shared framework. Shared Ethernet, status and HMI transport remain in tools/firmware_shared.
No change to HV-RH UDP port 5000, standalone operation, hardware commissioning requirements or missing CTRL-TS relay is implied by delivery changes.
