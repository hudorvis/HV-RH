# HV RH v26.12.01.01

First compiled EdgeBox motor-framework and firmware-updater development release. This is an incremental bench release; motor outputs remain inhibited.

## Included and verified in software

- CTRL and RH: EdgeBox ESP-100 Ethernet framework, static IPv4 configuration, UDP 5000 discovery, challenge/reply heartbeat, genuine reply-based peer status, duplicate-role conflict detection, bounded logging, CRC-protected persistent network settings.
- CTRL-TS: Waveshare 5B RS485 diagnostic endpoint. Display-independent link only; the HTML design is not native touchscreen firmware.
- RH: read-only Modbus status polling at 19200 8N1, addresses 1/2/3. No motor enable or demand writes. Separate tested safety/ramping/deadband/direction core and quarantined Electromen command encoder for later integration.
- HV RH SRVR: lightweight Python desktop/CLI application, automatic firmware-version mismatch updates for CTRL/RH, image digest and board/role checks, pairing key, reboot/version confirmation. Nodes run independently of SRVR.
- Updated HTML design: Slow/Fast/Canon use the same standard font and light-grey colour as the tabs, at a smaller size. Existing confirmation behaviour and layout retained.

## Build

Install Arduino CLI and Python 3.12. Install the pinned ESP32 Arduino core:

```sh
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.3.8
bash scripts/test.sh
bash scripts/build.sh
```

Run commands from this directory. No external Arduino libraries are required for this diagnostic release. `ARDUINO_CLI=/absolute/path/to/arduino-cli` overrides the executable. CTRL/RH FQBN is `esp32:esp32:Edgebox-ESP-100`; CTRL-TS uses generic S3 with USB CDC enabled, because UART0 GPIO43/44 belongs to RS485. The HMI build does not initialize the LCD or touch controller.

The build generates `dist/firmware_set.json` and per-node binaries. First installation is USB, using the matching board profile and the default dual OTA app partition scheme. For a board already using a different flash layout, use a full USB installation before attempting OTA. Do not send merged, bootloader or partition-table images to the HTTP OTA endpoint; it accepts only the matching `CTRL.ino.bin` or `RH.ino.bin`. Arduino CLI can upload from the build directory with `arduino-cli upload --fqbn esp32:esp32:Edgebox-ESP-100 --port YOUR_PORT --input-dir build/CTRL firmware/CTRL` (substitute RH as required).

## Run HV RH SRVR

```sh
python3 server/hv_rh_srvr.py --gui
python3 server/hv_rh_srvr.py --once --no-auto
python3 server/hv_rh_srvr.py --ctrl 172.20.1.101 --rh 172.20.1.102
```

GUI requires Python's Tkinter; CLI uses the standard library only. No standalone macOS/Windows executable is included. GUI/CLI poll configured node addresses every three seconds. UDP discovery belongs to the nodes; SRVR does not yet discover arbitrary changed IPs. Automatic mode treats the selected package as firmware authority: **any different version**, including a newer node version, is replaced by that package. Use `--no-auto` for monitoring only.

Public automated builds contain **no pairing key** and disable OTA upload. No existing private binary, key file or old ZIP is committed. Do not upload secret-bearing firmware artifacts to this public repository: even a GitHub Actions secret becomes extractable when compiled into a publicly downloadable binary. Private commissioned OTA builds require a restricted build/distribution channel. Existing paired devices are not replaced automatically by CI.

HTTP OTA is designed for a trusted isolated LAN; it is not signed firmware or secure boot.

CTRL-TS has no Ethernet interface in this topology. Automatic updates of the third module require a **CTRL-to-CTRL-TS RS485 firmware relay**, with bootloader recovery and an update-specific serial transfer protocol. That relay is not implemented here. SRVR deliberately excludes the HMI image from the update manifest.

## Defaults and operation

| Module | Interface | Default |
|---|---|---|
| CTRL | Ethernet | 172.20.1.101 |
| RH | Ethernet | 172.20.1.102 |
| CTRL-TS | RS485 to CTRL | 115200, 8N1 |
| RH motor bus | RS485 to drivers | 19200, 8N1, addresses 1–3 |

Subnet 255.255.0.0; gateway 172.20.1.1. UDP control/status port 5000. HTTP updater port 80. CTRL and RH use separate physical RS485 links; the display and motor drivers are not on one bus. Serial commands at 115200: `version`, `show`, `peers`, `network IP MASK GATEWAY`, `defaults`, `save`. Network changes are staged, validated and persisted only on `save`, then applied after a manual reboot.

## Deliberately unfinished

Live input acquisition and calibration, motor demand transport, driver configuration writes and enable wiring, closed-loop encoder control, native touchscreen rendering/settings synchronization/log display, lens outputs, audio, and CTRL-TS OTA relay are not implemented. This release cannot move a head. E-Stop and motor-enable application pin assignments remain -1; they are not invented. Axis settings in the tested core are not yet exposed or persisted by the runtime. The design HTML remains a reference.

See `docs/REVIEW.md`, `docs/HARDWARE.md`, and `docs/BENCH_TEST.md` before hardware testing.

## Automatic builds

The **HV RH** Actions workflow runs tests and compiles all three targets on pushes, pull requests and manual dispatch. Download the version-labelled build ZIP from the successful run under Actions → HV RH → Artifacts. It includes complete source, firmware, HV RH SRVR and instructions. CTRL-TS remains diagnostic only; motor outputs remain inhibited. No upload to physical devices occurs from GitHub.
