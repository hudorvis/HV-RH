#pragma once
#include <Arduino.h>
#include <ETH.h>
#include <SPI.h>
#include "HmiLink.h"
#include "MotorBus.h"
#include "Motion.h"
#include "UpdateService.h"
#include <NetworkUdp.h>
#include <Preferences.h>
#include "Protocol.h"
namespace hvrh {
struct PeerStatus {uint32_t flags=0,freeHeap=0,uptime=0;char version[24]={};};
struct LogEntry {uint32_t ms;char text[88];};
class Node {
 public:
  explicit Node(Role role):role_(role),updater_(role) {}
  void setImageTag(const char* tag){imageTag_=tag;}
  void begin();
  void tick();
  bool online(Role role) const {if(!validRole(uint8_t(role)))return false;if(role==Role::Hmi)return role_==Role::Ctrl && hmi_.online();return role==role_ ? bound_ && !peers_[uint8_t(role_)-1].conflict : peers_[uint8_t(role)-1].online;}
  const PeerStatus* peerStatus(Role role) const {return uint8_t(role)>=1 && uint8_t(role)<=2?&status_[uint8_t(role)-1]:nullptr;}
  bool operationalReady() const {return false;} // No live hardware path in this baseline.
  uint32_t flags() const;
  const LogEntry& logEntry(size_t newestOffset) const {return logs_[(logHead_+31-(newestOffset%32))%32];}
  size_t logCount() const {return logCount_;}
 private:
  Role role_;UpdateService updater_;const char* imageTag_=nullptr; NetConfig config_{},staged_{}; Preferences prefs_; NetworkUDP udp_;
  Peer peers_[2];PeerStatus status_[2];IPAddress endpoints_[2];
  MotorBus motorBus_;Safety safety_;Axis axes_[3];
  HmiLink hmi_{true};uint8_t id_[6]={};uint32_t boot_=0,seq_=0;
  bool configured_=false,bound_=false,link_=false,nvs_=false,hasStaged_=false;
  uint32_t lastStart_=0,lastBind_=0,lastBeat_=0,lastDiscovery_=0,lastLogSend_=0;
  uint32_t lastAnnounce_=0;uint8_t lastState_[2]={};
  uint32_t badPackets_=0;LogEntry logs_[32]{};size_t logHead_=0,logCount_=0;
  char serial_[128]={};size_t serialUsed_=0;bool serialOverflow_=false;
  char serialOut_[128]={};bool serialPending_=false;
  char remoteLog_[88]={};bool remotePending_=false;
  void log(const char* text,bool forward=true);void serialTick();void command();
  void startEthernet(uint32_t now);void receive(uint32_t now);void transitions(uint32_t now);
  bool send(Type type,uint8_t dst,IPAddress ip,uint32_t token=0,const uint8_t* data=nullptr,uint8_t len=0);
  void discovery();IPAddress broadcast() const;bool allowed(IPAddress ip) const;
};
}
