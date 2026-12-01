#pragma once
#include <stdint.h>
#include <math.h>
namespace hvrh {
struct AxisSettings {float speed=0.25f,rampSeconds=1.0f,deadband=0.05f;bool inverted=false;};
inline bool validAxis(const AxisSettings& s){return isfinite(s.speed)&&s.speed>=0&&s.speed<=1&&isfinite(s.rampSeconds)&&s.rampSeconds>=0&&s.rampSeconds<=5&&isfinite(s.deadband)&&s.deadband>=0&&s.deadband<=0.25f;}
struct Safety {
 bool commissioned=false,estopReleased=false,inputValid=false,driverHealthy=false,updateActive=false;
 bool armed=false;uint32_t lastCommand=0;bool hasCommand=false;
 void stop(){armed=false;hasCommand=false;}
 bool ready(uint32_t now)const{return commissioned&&estopReleased&&inputValid&&driverHealthy&&!updateActive&&hasCommand&&uint32_t(now-lastCommand)<150;}
 bool arm(uint32_t now,bool neutral){armed=neutral&&ready(now);return armed;}
 bool tick(uint32_t now){if(!ready(now))armed=false;return armed;}
};
struct Axis {
 float value=0;
 float step(float input,const AxisSettings& s,float dt,bool enabled){
  if(!enabled||!validAxis(s)||!isfinite(input)||fabsf(input)>1||!isfinite(dt)||dt<=0||dt>0.15f||s.speed==0){value=0;return value;}
  float magnitude=fabsf(input),target=0;
  if(magnitude>s.deadband)target=copysignf((magnitude-s.deadband)/(1-s.deadband)*s.speed,input);
  if(s.inverted)target=-target;
  if(value*target<0)target=0;
  if(s.rampSeconds==0)value=target;
  else {float delta=dt*s.speed/s.rampSeconds;value+=fmaxf(-delta,fminf(delta,target-value));}
  value=fmaxf(-s.speed,fminf(s.speed,value));
  return value;
 }
};
// EM-368C's published 25% boost: 8 A normal gives a nominal 10 A boosted
// setpoint. Actual transient current/scaling still requires bench verification.
inline uint8_t normalLimitDeciamps(uint16_t maximumMilliamp){return (maximumMilliamp<1250||maximumMilliamp>10000)?0:uint8_t((uint32_t(maximumMilliamp)*4/5)/100);}
}
