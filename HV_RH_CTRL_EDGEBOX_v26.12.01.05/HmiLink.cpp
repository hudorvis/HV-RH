#include "HmiLink.h"
#include "BoardConfig.h"
#include <esp_mac.h>
#include <esp_system.h>
namespace hvrh {
void HmiLink::begin(){
 bool confirmed=master_?board::EdgeboxEsp100Confirmed:board::HmiRs485Confirmed;
 int rx=master_?board::CtrlRx:board::HmiRx,tx=master_?board::CtrlTx:board::HmiTx;
 int rts=master_?board::CtrlRts:board::HmiRts;
 bool automatic=!master_ && board::HmiAutoDirection;
 if(!confirmed || rx<0 || tx<0 || (!automatic && rts<0))return;
 esp_read_mac(id_,ESP_MAC_WIFI_STA);boot_=esp_random();if(!boot_)boot_=1;
 uart_.setRxBufferSize(512);uart_.begin(board::Rs485Baud,SERIAL_8N1,rx,tx);
 if(!automatic && (!uart_.setPins(rx,tx,-1,rts) || !uart_.setMode(UART_MODE_RS485_HALF_DUPLEX)))return;
 active_=true;
}
void HmiLink::send(Type type,uint32_t token){
 Packet p;p.type=type;p.src=master_?Role::Ctrl:Role::Hmi;p.dst=master_?3:1;
 p.boot=boot_;p.seq=++seq_;p.token=token;p.uptime=millis();memcpy(p.id,id_,6);
 if(type==Type::Status){p.len=32;put32(p.payload,Inhibited|HardwareUnconfigured|EstopUnknown);
  put32(p.payload+4,ESP.getFreeHeap());snprintf(reinterpret_cast<char*>(p.payload+8),24,"%s",VERSION);}
 uint8_t b[MAX_PACKET];size_t n=encode(p,b);
 if(n && uart_.availableForWrite()>=int(n))uart_.write(b,n);
 // Hardware RTS controls turnaround; no busy-wait for TX drain.
}
void HmiLink::tick(){
 if(!active_)return;
 uint32_t now=millis();Packet p;
 for(int i=0;i<96 && uart_.available();i++){
  if(!parser_.feed(uint8_t(uart_.read()),now,p))continue;
  if(p.dst!=(master_?1:3) || p.src!=(master_?Role::Hmi:Role::Ctrl))continue;
  if(master_ && p.type==Type::Status && peer_.accept(p,now))send(Type::Ack,p.token);
  if(!master_ && p.type==Type::Ack)peer_.accept(p,now);
  if(!master_ && p.type==Type::Probe && p.token){
   // Master acknowledgment confirms the reply made the return trip.
   peer_.pending=false;peer_.challenge(now,p.token);send(Type::Status,p.token);
  }
 }
 if(master_ && elapsed(now,lastPoll_)>=100){lastPoll_=now;
  if(peer_.pending && elapsed(now,peer_.probeAt)>=500)peer_.pending=false;
  peer_.challenge(now,esp_random());send(Type::Probe,peer_.token);
 }
 if(peer_.online && elapsed(now,peer_.lastReply)>=500)peer_.disconnect();
}
}
