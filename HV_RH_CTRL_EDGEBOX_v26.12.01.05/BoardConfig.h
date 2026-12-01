#pragma once
// EdgeBox ESP-100 and Waveshare ESP32-S3-Touch-LCD-5B selected. No field outputs are ever configured in revision 01.
// Set true ONLY after matching your hardware to the Seeed EdgeBox-ESP-100 S3
// manufacturer pin table. Other EdgeBox models need a separate hardware profile.
#ifndef HVRH_EDGEBOX_ESP100_CONFIRMED
#define HVRH_EDGEBOX_ESP100_CONFIRMED 1
#endif
namespace hvrh { namespace board {
constexpr bool EdgeboxEsp100Confirmed=HVRH_EDGEBOX_ESP100_CONFIRMED;
constexpr int EthCs=10,EthMiso=11,EthMosi=12,EthSck=13,EthIrq=14,EthReset=15;
// RS485 profile for CTRL (same confirmation as Ethernet).
constexpr int CtrlTx=17,CtrlRx=18,CtrlRts=8;
// Waveshare 5B RS485 profile; display rendering remains a separate adapter.
constexpr bool HmiRs485Confirmed=true;
constexpr int HmiTx=44,HmiRx=43,HmiRts=-1;
// Set true only for a confirmed automatic-direction transceiver, with HmiRts=-1.
constexpr bool HmiAutoDirection=true;
constexpr uint32_t Rs485Baud=115200;
// Unverified application assignments: no pinMode/digitalWrite/LEDC calls use these.
constexpr int Estop=-1,MotorEnable=-1;
constexpr int MotorPwm[4]={-1,-1,-1,-1},MotorDirection[4]={-1,-1,-1,-1};
}}
