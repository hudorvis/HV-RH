# Hardware decisions and remaining checks

## Controller shortlist

Use one addressed RS485 controller per axis. Electromen EM-368C remains a provisional candidate: its main specification lists nominal 12–48 V and adjustable current limiting. However, its own connection instructions also state 20–55 V and contain inherited EM-348C labels and inconsistent values. Obtain confirmation of the exact supplied unit, 12 V operation, register map and current scaling before ordering for the Jimmy Jib motors or enabling command writes. EM-348C is not interchangeable by assumption.

Official references:
- https://electromen.com/application/files/6817/3210/2825/EN_em-368C.pdf
- https://electromen.com/application/files/7817/3209/1529/Modbus_EM-C_Drivers_19.10.2020.pdf
- https://electromen.com/application/files/6917/3192/1808/Modbus_common_part_10.2.2021.pdf

The EM-368C specification states a 25% startup current-limit boost and 1 A minimum normal setting. For the requested maximum 10 A target the adapter permits no more than 8 A normal (80 deciamps), yielding a nominal 10 A boosted target. Lower requested ceilings below 1.25 A are rejected because the inferred normal limit would fall below the specified minimum. This arithmetic is not an experimentally verified hard cap. Verify transient behaviour, tolerances, boost and start-kick disabling using a current-limited bench supply and appropriate measurement. Supply voltage must match the motor: firmware does not make a 24 V supply safe for a 12 V motor.

The shared C-series Modbus document linked by the manufacturer omits EM-368C from its supported-model list. Consequently the write encoder requires a verified flag, and the runtime never calls it. Read-only polling uses holding register offset 0x044c for five registers, addresses 1/2/3. Treat reply receipt as diagnostic connectivity, not proof of correct unit, fault-free drive, scaling, commissioning or movement readiness.

The generic C-series bus mode timeout is much slower than the 150 ms software stale-command target. A physical E-Stop/disable chain and independent driver watchdog must prevent continued motion during RH software failure. Firmware alone cannot provide that guarantee. Disable start kick and auto reverse, verify power-on disabled behaviour and select brake/coast handling appropriate to the mechanics. A brake/holding strategy must address gravity on tilt independently of Ethernet availability.

## Pin allocation

| Function | GPIOs | Status |
|---|---|---|
| EdgeBox W5500 | CS10 MISO11 MOSI12 SCK13 IRQ14 RESET15 | Selected ESP-100 profile |
| EdgeBox RS485 | TX17 RX18 RTS8 | CTRL HMI bus or RH motor bus |
| Waveshare 5B RS485 | TX44 RX43, automatic direction | Selected display module profile |
| E-Stop / motor enable | -1 / -1 | Unassigned; application outputs inhibited |
| Joystick / rocker / encoders | Unassigned | Input terminals/modules not verified |
| Broadcast lens interface | Unassigned | No connector or voltage assumptions |

Confirm the exact ESP-100 hardware revision against the board manufacturer's pin table before flashing. Original Olimex pin maps do not apply. Never connect motor voltages to ESP GPIO. Confirm A/B polarity by manufacturer labels, bus reference/common and isolation; use termination at the two physical bus ends and one appropriate bias arrangement. Verify 5B power requirements separately; RS485 does not provide power.

Model references: https://wiki.seeedstudio.com/Edgebox-ESP-100/ and https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-5B . The display interface remains modular; adding LVGL requires a tested panel/touch adapter under the approved core 3.3.8.
