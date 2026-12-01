#pragma once
#include <Arduino.h>
#include "Electromen.h"
namespace hvrh {
class MotorBus {
 HardwareSerial uart_{1};uint8_t index_=0,rx_[32]={};size_t used_=0;uint32_t sent_=0,lastPoll_=0;
 bool active_=false,pending_=false;bool seen_[3]={};uint32_t last_[3]={};
 public:
 void begin(){uart_.setRxBufferSize(256);uart_.begin(19200,SERIAL_8N1,18,17);active_=uart_.setPins(18,17,-1,8)&&uart_.setMode(UART_MODE_RS485_HALF_DUPLEX);}
 bool online(unsigned axis,uint32_t now)const{return axis<3&&seen_[axis]&&uint32_t(now-last_[axis])<1000;}
 void tick(){
  if(!active_){return;}
  uint32_t now=millis();
  if(pending_&&uint32_t(now-sent_)>=100){pending_=false;used_=0;}
  for(int budget=0;budget<32&&uart_.available();budget++){
   uint8_t c=uint8_t(uart_.read());if(!pending_)continue;
   if(used_==0&&c!=index_+1)continue;
   rx_[used_++]=c;
   if(used_==2&&rx_[1]!=3){used_=0;continue;}
   if(used_==3&&rx_[2]!=10){used_=0;continue;}
   if(used_==15){if(validDriverReply(rx_,15,index_+1)){seen_[index_]=true;last_[index_]=now;pending_=false;}used_=0;}
  }
  if(pending_&&uint32_t(now-sent_)>=100){pending_=false;used_=0;}
  if(!pending_&&uint32_t(now-lastPoll_)>=120){
   index_=(index_+1)%3;uint8_t request[8];readDriverStatus(index_+1,request);
   if(uart_.availableForWrite()>=8){uart_.write(request,8);sent_=lastPoll_=now;pending_=true;used_=0;}
  }
 }
 // No write API: supplied controller protocol/current scaling has not been commissioned.
};
}
