#pragma once
#include "Protocol.h"
namespace hvrh {
// Fixed memory stream framing for RS485: HVRH header + bounded length + CRC32.
class FrameParser {
 uint8_t b_[MAX_PACKET]={};size_t used_=0;uint32_t last_=0;
 public:
 bool feed(uint8_t c,uint32_t now,Packet& p) {
  if(used_ && elapsed(now,last_)>20)used_=0;
  last_=now;
  if(used_<4){
   if(c==uint8_t("HVRH"[used_]))b_[used_++]=c;
   else {used_=c=='H'?1:0;if(used_)b_[0]=c;}
   return false;
  }
  b_[used_++]=c;
  if(used_==HEADER && (b_[30]>MAX_PAYLOAD || b_[4]!=1 || b_[31])){used_=0;return false;}
  if(used_>=HEADER && used_==HEADER+b_[30]+4){size_t n=used_;used_=0;return decode(b_,n,p);}
  return false;
 }
};
}
