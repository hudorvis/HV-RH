# HV RH v26.12.01.04 — SRVR
Native C++/Qt 6 desktop application; no Python interpreter or Python runtime is required.

Download GitHub Actions → HV RH SRVR → successful run → Artifacts:
- HV RH v26.12.01.04 - SRVR - Intel Mac.dmg (x86_64)
- HV RH v26.12.01.04 - SRVR - Arm Mac.dmg (Apple Silicon arm64)
- HV RH v26.12.01.04 - SRVR - Windows.zip (x64)
Each includes the complete SRVR source ZIP. Mac: drag the .app to Applications. Minimum deployment target macOS 12. Mac development packages are ad-hoc signed, not Developer ID signed or notarized.
Windows: extract the whole ZIP and keep DLLs/plugins beside the .exe. Install the included official Microsoft vc_redist.x64.exe if the runtime is missing. Windows app signing is not configured.

## Operation
Choose firmware_set.json from an extracted firmware package; its relative image folders must remain beside it. Enter CTRL/RH IPv4 addresses and the existing device pairing key (session only, never saved/logged). HV_RH_UPDATE_KEY is an optional environment override. Start updater to poll every three seconds. Automatic mode treats the selected package as authority: any different node version, including a newer one, is eligible. Uncheck automatic to monitor only.
Stop/close SRVR without affecting node operation. Upload cancellation requires checking the node version again after restart.
The app validates sizes, SHA256, board/role markers and path containment; requires idle/motion_locked/ota_ready flags; rejects redirects; bypasses proxies; logs 10% progress and confirms version after reboot. Package and host settings lock during operation.
The public firmware has no pairing key and refuses OTA; native packaging does not change this. Commissioned firmware requires a restricted build/distribution path. HTTP OTA is for a trusted LAN.
Only CTRL/RH OTA is implemented. CTRL-TS RS485 relay remains pending. No motion commands are sent.

## Source builds and checks
Qt 6.8.3 Widgets/Network, CMake >=3.21, Ninja, C++17:
cmake -S server/native -B native-build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build native-build
ctest --test-dir native-build --output-on-failure
Deploy shared runtime using macdeployqt / windeployqt. CI compiles/tests each platform and smoke-tests the packaged app; Ethernet OTA and physical-machine interaction still require bench testing.
Python may be used by CI dependency installation and firmware build/test helpers. It is not used to implement or run the native SRVR application. The old Python updater is retained for comparison and superseded by server/native; it is not in the native application downloads.
