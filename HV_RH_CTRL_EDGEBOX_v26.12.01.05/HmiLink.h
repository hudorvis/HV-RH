#pragma once
#include <Arduino.h>
#include "FrameParser.h"
namespace hvrh {
class HmiLink {
 public:
  explicit HmiLink(bool master):master_(master){}
  void begin();void tick();bool online() const {return active_ && peer_.online;}
  bool active() const{return active_;}
 private:
  HardwareSerial uart_{1};FrameParser parser_;Peer peer_;
  bool master_,active_=false;uint8_t id_[6]={};uint32_t boot_=0,seq_=0,lastPoll_=0;
  void send(Type type,uint32_t token);
};
}
