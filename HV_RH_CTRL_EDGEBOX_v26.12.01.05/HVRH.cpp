#include "HVRH.h"
#include "BoardConfig.h"
#include <esp_system.h>
#include <esp_mac.h>
namespace hvrh {
static IPAddress ipOf(const uint8_t* p) {return IPAddress(p[0],p[1],p[2],p[3]);}
void Node::log(const char* text,bool forward) {
  auto& e=logs_[logHead_];e.ms=millis();snprintf(e.text,sizeof(e.text),"%s",text);
  logHead_=(logHead_+1)%32;if(logCount_<32)++logCount_;
  // Bounded latest-line queues. No blocking Serial.print during the control loop.
  snprintf(serialOut_,sizeof(serialOut_),"[%lu] %s\n",(unsigned long)e.ms,e.text);serialPending_=true;
  if(forward && role_!=Role::Ctrl){snprintf(remoteLog_,sizeof(remoteLog_),"%s",e.text);remotePending_=true;}
}
void Node::begin() {
  Serial.begin(115200);config_=defaults(role_);nvs_=prefs_.begin("hvrh",false);
  bool restored=false;
  if(nvs_ && prefs_.getBytesLength("network")==CONFIG_BYTES){
    uint8_t b[CONFIG_BYTES];NetConfig loaded;
    if(prefs_.getBytes("network",b,sizeof(b))==sizeof(b) && decodeConfig(b,sizeof(b),role_,loaded)){
      config_=loaded;restored=true;
    }
  }
  esp_read_mac(id_,ESP_MAC_ETH);boot_=esp_random();if(!boot_)boot_=1;
  for(uint8_t i=0;i<2;i++){auto c=defaults(Role(i+1));endpoints_[i]=ipOf(c.ip);}
  Network.begin();if(role_==Role::Ctrl)hmi_.begin();else motorBus_.begin();
  log(restored?"Saved network configuration loaded":"Using default network configuration");
  startEthernet(millis());
}
void Node::startEthernet(uint32_t now) {
  lastStart_=now;
  if(!board::EdgeboxEsp100Confirmed){log("EdgeBox model unconfirmed; Ethernet driver INHIBITED");return;}
  SPI.begin(board::EthSck,board::EthMiso,board::EthMosi,board::EthCs);
  if(!ETH.begin(ETH_PHY_W5500,1,board::EthCs,board::EthIrq,board::EthReset,SPI)){
    log("Ethernet start failed; retry in 5 seconds");return;
  }
  char hostname[24];snprintf(hostname,sizeof(hostname),"hv-rh-%u",unsigned(role_));ETH.setHostname(hostname);
  configured_=ETH.config(ipOf(config_.ip),ipOf(config_.gateway),ipOf(config_.mask));
  if(!configured_){ETH.end();log("Ethernet static configuration failed; retry in 5 seconds");}
}
IPAddress Node::broadcast() const {
  return IPAddress(config_.ip[0]|uint8_t(~config_.mask[0]),config_.ip[1]|uint8_t(~config_.mask[1]),
    config_.ip[2]|uint8_t(~config_.mask[2]),config_.ip[3]|uint8_t(~config_.mask[3]));
}
bool Node::allowed(IPAddress ip) const {
  uint8_t b[4]={ip[0],ip[1],ip[2],ip[3]};uint32_t a=address(b),m=address(config_.mask),h=~m;
  return ip[0]>0 && ip[0]<224 && ip[0]!=127 && (a&m)==(address(config_.ip)&m) &&
    (a&h)!=0 && (a&h)!=h && ip!=ipOf(config_.ip);
}
bool Node::send(Type type,uint8_t dst,IPAddress ip,uint32_t token,const uint8_t* data,uint8_t len) {
  if(!bound_)return false;
  Packet p;p.type=type;p.src=role_;p.dst=dst;p.boot=boot_;p.seq=++seq_;p.uptime=millis();
  p.token=token;memcpy(p.id,id_,6);p.len=len;if(data && len<=MAX_PAYLOAD)memcpy(p.payload,data,len);
  uint8_t b[MAX_PACKET];size_t n=encode(p,b);
  if(!n || !udp_.beginPacket(ip,PORT))return false;
  if(udp_.write(b,n)!=n){udp_.endPacket();return false;}return udp_.endPacket()==1;
}
void Node::discovery() {
  send(Type::Discover,0,broadcast());
  // Static endpoint probes remain available where subnet broadcasts are filtered.
}
uint32_t Node::flags() const {
  uint32_t f=Inhibited|HardwareUnconfigured|EstopUnknown;
  bool healthy=bound_;
  for(uint8_t i=0;i<2;i++){
    if(peers_[i].conflict)f|=RoleConflict;
    if(i==uint8_t(role_)-1)continue;
    if(role_==Role::Ctrl || i==0)healthy=healthy && peers_[i].online;
  }
  if(!healthy)f|=CommunicationLost;
  if(role_==Role::Ctrl && !hmi_.online())f|=HmiOffline;
  return f;
}
void Node::receive(uint32_t now) {
  // Bound the work under packet floods. Never allocate based on a received length.
  for(int count=0;count<8;count++){
    int size=udp_.parsePacket();if(size<=0)break;
    IPAddress source=udp_.remoteIP();uint16_t port=udp_.remotePort();
    uint8_t b[MAX_PACKET];int got=udp_.read(b,sizeof(b));udp_.clear();Packet p;
    if(port!=PORT || !allowed(source) || size>int(MAX_PACKET) || got!=size || !decode(b,size,p) ||
      (p.dst!=0 && p.dst!=uint8_t(role_)) || p.src==Role::Hmi){++badPackets_;continue;}
    if(!memcmp(p.id,id_,6))continue;
    if(p.src==role_){ // Two physical nodes configured with this role: inhibit, report once.
      auto& own=peers_[uint8_t(role_)-1];if(!own.conflict){own.conflict=true;log("CONFLICT: duplicate local role; reboot after correction");}
      continue;
    }
    uint8_t idx=uint8_t(p.src)-1;auto& peer=peers_[idx];
    switch(p.type){
      case Type::Discover:
      case Type::Announce:
        if(peer.seen && memcmp(peer.id,p.id,6)){peer.conflict=true;peer.online=false;}
        if(!peer.seen || !memcmp(peer.id,p.id,6))endpoints_[idx]=source;
        // Global rate limit to prevent discovery-response storms.
        if(p.type==Type::Discover && elapsed(now,lastAnnounce_)>=100){
          lastAnnounce_=now;send(Type::Announce,uint8_t(p.src),source);
        }break;
      case Type::Probe:{
        if(p.dst!=uint8_t(role_) || !p.token)break;
        uint8_t status[32]={};put32(status,flags());put32(status+4,ESP.getFreeHeap());
        snprintf(reinterpret_cast<char*>(status+8),24,"%s",VERSION);
        send(Type::Status,uint8_t(p.src),source,p.token,status,sizeof(status));break;
      }
      case Type::Status:
        if(p.dst==uint8_t(role_) && peer.accept(p,now)){
          endpoints_[idx]=source;auto& st=status_[idx];st.flags=get32(p.payload);
          st.freeHeap=get32(p.payload+4);st.uptime=p.uptime;
          memcpy(st.version,p.payload+8,23);st.version[23]=0;
        }
        break;
      case Type::Ack:break;
      case Type::Log:
        if(role_==Role::Ctrl && peer.online && source==endpoints_[idx] && p.boot==peer.boot &&
          !memcmp(p.id,peer.id,6) && elapsed(now,lastLogSend_)>=100){
          lastLogSend_=now;char msg[88];size_t prefix=snprintf(msg,sizeof(msg),"%s: ",roleName(p.src));
          size_t n=p.len;if(n>sizeof(msg)-prefix-1)n=sizeof(msg)-prefix-1;
          for(size_t j=0;j<n;j++)msg[prefix+j]=(p.payload[j]>=32 && p.payload[j]<127)?p.payload[j]:'?';
          msg[prefix+n]=0;log(msg,false);
        }break;
    }
  }
}
void Node::transitions(uint32_t now) {
  for(uint8_t i=0;i<2;i++){
    peers_[i].expire(now);
    uint8_t state=peers_[i].conflict?2:((i==uint8_t(role_)-1?bound_:peers_[i].online)?1:0);
    if(state!=lastState_[i]){lastState_[i]=state;char s[88];
      snprintf(s,sizeof(s),"%s %s",roleName(Role(i+1)),state==2?"ROLE CONFLICT (latched)":state==1?"Online":"Offline");log(s);
    }
  }
}
void Node::tick() {
  uint32_t now=millis();
  if(role_==Role::Ctrl)hmi_.tick();
  else {motorBus_.tick();safety_.tick(now);}
  if(board::EdgeboxEsp100Confirmed && !configured_ && elapsed(now,lastStart_)>=5000)startEthernet(now);
  bool ready=configured_ && ETH.linkUp() && ETH.hasIP() && ETH.localIP()==ipOf(config_.ip);
  if(ready!=link_){link_=ready;log(ready?"Ethernet link and static IP ready":"Ethernet link/IP lost");}
  if(!ready && bound_){udp_.stop();bound_=false;for(auto& p:peers_)p.disconnect();}
  if(ready && !bound_ && elapsed(now,lastBind_)>=1000){lastBind_=now;bound_=udp_.begin(PORT)==1;
    if(bound_){log("UDP 5000 ready; outputs INHIBITED");discovery();}else log("UDP bind failed; retrying");}
  if(bound_){
    receive(now);
    if(elapsed(now,lastBeat_)>=HEARTBEAT_MS){lastBeat_=now;
      for(uint8_t i=0;i<2;i++){if(i==uint8_t(role_)-1)continue;
        peers_[i].challenge(now,esp_random());send(Type::Probe,i+1,endpoints_[i],peers_[i].token);
      }
    }
    if(elapsed(now,lastDiscovery_)>=DISCOVERY_MS){lastDiscovery_=now;discovery();}
    if(remotePending_ && role_!=Role::Ctrl && peers_[0].online && elapsed(now,lastLogSend_)>=100){
      lastLogSend_=now;send(Type::Log,1,endpoints_[0],0,reinterpret_cast<uint8_t*>(remoteLog_),strlen(remoteLog_));remotePending_=false;
    }
  }
  if(ready){updater_.begin(imageTag_);updater_.tick();}
  transitions(now);serialTick();
}
void Node::serialTick() {
  if(serialPending_ && Serial.availableForWrite()>=int(strlen(serialOut_))){
    Serial.write(reinterpret_cast<const uint8_t*>(serialOut_),strlen(serialOut_));serialPending_=false;
  }
  for(int i=0;i<32 && Serial.available();i++){
    char c=Serial.read();if(c=='\r')continue;
    if(c=='\n') {if(!serialOverflow_){serial_[serialUsed_]=0;command();}else log("Serial command too long");
      serialUsed_=0;serialOverflow_=false;
    }else if(serialUsed_<sizeof(serial_)-1)serial_[serialUsed_++]=c;else serialOverflow_=true;
  }
}
void Node::command() {
  if(!strcmp(serial_,"show")){
    char s[88];snprintf(s,sizeof(s),"%s IP %s flags=0x%lx bad=%lu",roleName(role_),ipOf(config_.ip).toString().c_str(),
      (unsigned long)flags(),(unsigned long)badPackets_);log(s);
  }else if(!strcmp(serial_,"version"))log(VERSION);
  else if(!strcmp(serial_,"peers")){
    // Entries retained in log ring; one compact serial line avoids overwriting queued lines.
    char s[88];snprintf(s,sizeof(s),"CTRL=%u RH=%u CTRL-TS=%u (0 offline 1 online 2 conflict)",
      lastState_[0],lastState_[1],hmi_.online()?1u:0u);log(s);
  }else if(!strcmp(serial_,"defaults")){staged_=defaults(role_);hasStaged_=true;log("Defaults staged; save to persist; reboot manually to apply");}
  else if(!strncmp(serial_,"network ",8)){
    NetConfig c;bool valid=parseNetwork(serial_+8,c);
    if(valid){staged_=c;hasStaged_=true;}
    if(!valid)hasStaged_=false;
    log(valid?"Network staged; save to persist; reboot manually to apply":"Invalid network configuration; staging cleared");
  }else if(!strcmp(serial_,"save")){
    if(!nvs_ || !hasStaged_){log("Nothing staged, or NVS unavailable");return;}
    uint8_t b[CONFIG_BYTES];encodeConfig(staged_,role_,b);
    if(prefs_.putBytes("network",b,sizeof(b))==sizeof(b)){hasStaged_=false;log("Configuration saved; reboot manually to apply");}
    else log("Configuration save FAILED; active configuration retained");
  }else log("Commands: version, show, peers, network IP MASK GW, defaults, save");
}
}
