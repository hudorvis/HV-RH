#include "Motion.h"
#include "Electromen.h"
#include <assert.h>
#include <stdio.h>
using namespace hvrh;
int main(){Safety s;assert(!s.arm(0,true));s.commissioned=s.estopReleased=s.inputValid=s.driverHealthy=true;s.hasCommand=true;s.lastCommand=0;assert(!s.arm(0,false));assert(s.arm(0,true));assert(s.tick(149));assert(!s.tick(150));s.lastCommand=151;assert(!s.tick(151));assert(s.arm(151,true));s.estopReleased=false;assert(!s.tick(152));s.estopReleased=true;assert(!s.tick(153));
Axis a;AxisSettings cfg;assert(a.step(1,cfg,.02,true)>0);assert(a.step(1,cfg,.02,false)==0);assert(a.step(NAN,cfg,.02,true)==0);cfg.rampSeconds=0;assert(a.step(1,cfg,.02,true)==.25f);assert(a.step(-1,cfg,.02,true)==0);assert(a.step(-1,cfg,.02,true)==-.25f);assert(normalLimitDeciamps(10000)==80);assert(normalLimitDeciamps(10001)==0);assert(normalLimitDeciamps(1000)==0);
cfg.rampSeconds=1;cfg.speed=0;assert(a.step(1,cfg,.02,true)==0);
a.value=.8f;cfg.speed=.1f;assert(a.step(1,cfg,.02,true)<=.1f);
cfg.deadband=.25f;assert(validAxis(cfg));assert(a.step(1,cfg,.02,false)==0);
cfg.deadband=.251f;assert(!validAxis(cfg));assert(a.step(1,cfg,.02,true)==0);
uint8_t b[32];assert(!driverCommand(1,1000,9,true,b));assert(normalLimitDeciamps(1250)==10);assert(!driverCommand(1,1000,80,false,b));assert(driverCommand(1,0,80,true,b)==13);assert(b[8]==2);assert(modbusCrc(b,13)==0);assert(driverCommand(1,1,80,true,b)==13&&b[8]==2);assert(!driverCommand(1,1000,81,true,b));assert(readDriverStatus(1,b)==8&&modbusCrc(b,8)==0);puts("PASS motion: stale command, neutral arm, no auto-rearm, immediate stop, reversal, bounds, current setpoint ceiling, explicit Modbus STOP and CRC");}
