#pragma once
#include <stdint.h>
#include <stddef.h>
namespace hvrh {
inline uint16_t modbusCrc(const uint8_t* p,size_t n){uint16_t c=0xffff;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xa001:0);}return c;}
inline size_t readDriverStatus(uint8_t address,uint8_t* b){if(address<1||address>247)return 0;uint8_t p[]={address,3,4,0x4c,0,5};for(int i=0;i<6;i++)b[i]=p[i];auto c=modbusCrc(b,6);b[6]=uint8_t(c);b[7]=c>>8;return 8;}
// C-series protocol v2.2 adapter. EM-368C's exact supplied firmware must be
// checked before enabling writes: the published shared list omits EM-368C.
inline size_t driverCommand(uint8_t address,int16_t demand,uint8_t normalDeciamps,bool verified,uint8_t* b){
 if(!verified||address<1||address>247||demand<-1000||demand>1000||normalDeciamps<10||normalDeciamps>80)return 0;
 uint8_t direction=demand==0?2:demand>0?1:3;
 unsigned speed=unsigned(demand<0?-demand:demand)*255/1000;
 // Explicit STOP is essential: speed=0 means use stored speed on this protocol.
 if(speed==0)direction=2;
 uint8_t p[]={address,16,3,0xe8,0,2,4,2,direction,uint8_t(speed),normalDeciamps};
 for(int i=0;i<11;i++){b[i]=p[i];}
 auto c=modbusCrc(b,11);b[11]=uint8_t(c);b[12]=c>>8;return 13;
}
inline bool validDriverReply(const uint8_t* b,size_t n,uint8_t address){return n>=5&&b[0]==address&&modbusCrc(b,n)==0;}
}
