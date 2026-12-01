HV RH v26.12.01.05 — reviewed bench-test release

DOWNLOAD THIS: HV RH v26.12.01.05 Complete Release
This one artifact includes all three native SRVR apps, matching firmware,
complete source, checksums and bench instructions. BUILD ONLY artifacts are
short-lived CI inputs; they are not additional release revisions.

Repository layout follows HV-P2P:
HV_RH_CTRL_EDGEBOX_v26.12.01.05/ — CTRL Arduino sketch and shared files
HV_RH_RH_EDGEBOX_v26.12.01.05/ — RH Arduino sketch and shared files
HV_RH_CTRL_TS_v26.12.01.05/ — touchscreen RS485 diagnostic sketch
SRVR_GitHub_v26.12.01.05/ — native C++ desktop app, tests, licences, UI preview
tools/ — build/test/package helpers; firmware_shared is the canonical framework
.github/workflows/complete-build.yml — firmware, three native apps, complete package

SRVR platforms: macOS Intel, macOS Apple Silicon, Windows x64. Extract the
appropriate ZIP. Move the Mac .app to Applications; on Windows keep the
.exe with its DLL/plugin folders. Python is not needed to run SRVR.
Mac apps are ad-hoc signed; Developer ID notarisation is not configured.
Windows package includes the official VC++ runtime installer if required.

Start with the bundled firmware in SRVR, enter device IPs, press Start updater.
To monitor only, untick automatic updates. Any different firmware version is
eligible for replacement by the selected package, including a downgrade.

BENCH LIMITATIONS: motors remain inhibited; E-Stop/input assignments remain
unverified. CTRL-TS has no native rendered UI or RS485 OTA relay yet. The HTML
preview is a design reference. Public firmware has no pairing key and refuses
OTA uploads: first bench installation is USB. SRVR can be tested for startup,
bundle validation, connection/status and unpaired-update handling. Live OTA
requires separately commissioned paired firmware. No hardware tests are claimed.

Complete Release: FIRMWARE/, SRVR/ (three unextracted app ZIPs), SOURCE/,
README_FIRST.txt, COMMIT.txt, BUILD.json and SHA256SUMS.txt.
See NATIVE_BUILD_AND_BENCH_CHECKLIST_v26.12.01.05.md before connecting hardware.
