#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace hvrh {
constexpr char VERSION[] = "HV RH v26.12.01.04";
constexpr uint16_t PORT = 5000;
constexpr uint32_t HEARTBEAT_MS = 500, OFFLINE_MS = 2000, DISCOVERY_MS = 2000;
constexpr size_t HEADER = 32, MAX_PAYLOAD = 96, MAX_PACKET = HEADER + MAX_PAYLOAD + 4;
enum class Role : uint8_t { Ctrl=1, Rh=2, Hmi=3 };
enum class Type : uint8_t { Discover=1, Announce=2, Probe=3, Status=4, Log=5, Ack=6 };
enum Flags : uint32_t { Inhibited=1, HardwareUnconfigured=2, EstopUnknown=4,
  CommunicationLost=8, RoleConflict=16, HmiOffline=32 };
inline bool validRole(uint8_t r) { return r>=1 && r<=3; }
inline const char* roleName(Role r) {
  switch(r) { case Role::Ctrl:return "CTRL"; case Role::Rh:return "RH";
    case Role::Hmi:return "CTRL-TS"; }

  return "Unknown";
}
inline uint32_t elapsed(uint32_t now,uint32_t then) { return now-then; }
inline bool newer(uint32_t a,uint32_t b) { uint32_t d=a-b; return d!=0 && d<0x80000000u; }
inline void put32(uint8_t* p,uint32_t v) { for(int i=0;i<4;++i)p[i]=uint8_t(v>>(24-i*8)); }
inline uint32_t get32(const uint8_t* p) { return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3]; }
inline uint32_t crc32(const uint8_t* p,size_t n) {
  uint32_t c=0xffffffffu;
  while(n--) {c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320u:0);}
  return ~c;
}
struct Packet {
  Type type=Type::Discover; Role src=Role::Ctrl; uint8_t dst=0;
  uint32_t boot=0,seq=0,uptime=0,token=0; uint8_t id[6]={};
  uint8_t len=0,payload[MAX_PAYLOAD]={};
};
inline bool validShape(const Packet& p) {
  switch(p.type) {
    case Type::Discover:case Type::Announce:case Type::Probe:case Type::Ack:return p.len==0;
    case Type::Status:return p.len==32;
    case Type::Log:return p.len>=1 && p.len<=MAX_PAYLOAD;
  } return false;
}
inline size_t encode(const Packet& p,uint8_t* b) {
  if(p.len>MAX_PAYLOAD || !validRole(uint8_t(p.src)) || p.dst>3 || !validShape(p))return 0;
  memcpy(b,"HVRH",4); b[4]=1;b[5]=uint8_t(p.type);b[6]=uint8_t(p.src);b[7]=p.dst;
  put32(b+8,p.boot);put32(b+12,p.seq);put32(b+16,p.uptime);put32(b+20,p.token);
  memcpy(b+24,p.id,6);b[30]=p.len;b[31]=0;
  memcpy(b+HEADER,p.payload,p.len);put32(b+HEADER+p.len,crc32(b,HEADER+p.len));
  return HEADER+p.len+4;
}
inline bool decode(const uint8_t* b,size_t n,Packet& p) {
  if(n<HEADER+4 || n>MAX_PACKET || memcmp(b,"HVRH",4) || b[4]!=1 || b[31]!=0 ||
    !validRole(b[6]) || b[7]>3 || b[30]>MAX_PAYLOAD || n!=HEADER+b[30]+4 ||
    get32(b+n-4)!=crc32(b,n-4)) return false;
  p.type=Type(b[5]);p.src=Role(b[6]);p.dst=b[7];p.boot=get32(b+8);p.seq=get32(b+12);
  p.uptime=get32(b+16);p.token=get32(b+20);memcpy(p.id,b+24,6);p.len=b[30];
  memcpy(p.payload,b+HEADER,p.len);return validShape(p);
}
// Online requires a reply to an outstanding, locally generated probe, not a link or advertisement.
struct Peer {
  bool seen=false,online=false,conflict=false,pending=false;
  uint8_t id[6]={}; uint32_t boot=0,seq=0,lastReply=0,token=0,probeAt=0;
  bool challenge(uint32_t now,uint32_t nonce) {
    if(pending && elapsed(now,probeAt)<OFFLINE_MS)return false;
    pending=true;token=nonce?nonce:1;probeAt=now;return true;
  }
  bool accept(const Packet& p,uint32_t now) {
    if(!pending || p.token!=token || elapsed(now,probeAt)>=OFFLINE_MS)return false;
    if(seen && memcmp(id,p.id,6)) {conflict=true;online=false;pending=false;return false;}
    if(seen && p.boot==boot && !newer(p.seq,seq))return false;
    pending=false;seen=true;memcpy(id,p.id,6);boot=p.boot;seq=p.seq;lastReply=now;
    online=!conflict;return online;
  }
  bool expire(uint32_t now) {if(online && elapsed(now,lastReply)>=OFFLINE_MS){online=false;return true;}return false;}
  void disconnect() {online=false;pending=false;}
};
struct NetConfig { uint8_t ip[4],mask[4],gateway[4]; };
inline uint32_t address(const uint8_t* p) {return get32(p);}
inline bool validConfig(const NetConfig& c) {
  uint32_t ip=address(c.ip),m=address(c.mask),g=address(c.gateway),host=~m;
  // /8 through /30; unicast host and gateway on the same subnet.
  return m>=0xff000000u && host>=3 && ((host+1)&host)==0 &&
    c.ip[0]>0 && c.ip[0]<224 && c.ip[0]!=127 &&
    (ip&host)!=0 && (ip&host)!=host &&
    (g&m)==(ip&m) && (g&host)!=0 && (g&host)!=host && g!=ip;
}
inline NetConfig defaults(Role role) {return {{172,20,1,uint8_t(100+uint8_t(role))},{255,255,0,0},{172,20,1,1}};}
// Strict decimal IPv4 parsing; rejects overflow, missing octets and trailing text.
inline bool parseNetwork(const char* text,NetConfig& c) {
  uint8_t octets[12];
  for(int group=0;group<3;group++){
    if(group){if(*text!=' ')return false;while(*text==' ')++text;}
    for(int part=0;part<4;part++){
      if(*text<'0' || *text>'9')return false;
      unsigned v=0;
      do {v=v*10+unsigned(*text++-'0');if(v>255)return false;}while(*text>='0' && *text<='9');
      octets[group*4+part]=uint8_t(v);
      if(part<3 && *text++!='.')return false;
    }
  }
  if(*text)return false;
  memcpy(c.ip,octets,4);memcpy(c.mask,octets+4,4);memcpy(c.gateway,octets+8,4);
  return validConfig(c);
}
constexpr size_t CONFIG_BYTES=24;
inline void encodeConfig(const NetConfig& c,Role role,uint8_t* b) {
  memcpy(b,"RHCF",4);b[4]=1;b[5]=uint8_t(role);b[6]=b[7]=0;
  memcpy(b+8,c.ip,4);memcpy(b+12,c.mask,4);memcpy(b+16,c.gateway,4);put32(b+20,crc32(b,20));
}
inline bool decodeConfig(const uint8_t* b,size_t n,Role role,NetConfig& c) {
  if(n!=CONFIG_BYTES || memcmp(b,"RHCF",4) || b[4]!=1 || b[5]!=uint8_t(role) ||
    b[6] || b[7] || get32(b+20)!=crc32(b,20))return false;
  memcpy(c.ip,b+8,4);memcpy(c.mask,b+12,4);memcpy(c.gateway,b+16,4);return validConfig(c);
}
} // namespace hvrh
