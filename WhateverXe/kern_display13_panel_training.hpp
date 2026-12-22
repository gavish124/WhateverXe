// Built-in panel link training retry. The donor trains once and then takes the display offline.
// Linux intel_dp_start_link_train() trains again after a failure, with the port stopped in between
// (intel_ddi_prepare_link_retrain). A panel that was just powered on may need the extra time.
#pragma once
#include <stdint.h>
namespace Display13PanelTraining {
constexpr unsigned Attempts=6;
// Pause before attempt n. Together 310 ms, only spent when training fails.
inline unsigned pauseMs(unsigned attempt) {
 constexpr unsigned ms[Attempts]={0,10,30,60,90,120};
 return attempt<Attempts ? ms[attempt] : 0;
}
// Every second attempt uses training pattern 3 instead of 4, if the panel supports both.
inline bool pattern3(unsigned attempt,bool tps4,bool tps3) {return (attempt&1) && tps4 && tps3;}
// Stop the DDI buffer, wait for idle, then stop the training pattern. The next attempt starts both
// again. Refuses a running pipe: that is a live picture, not a failed start.
template<class Read,class Write,class Delay> bool stop(Read read,Write write,Delay delayUs,uint32_t ddi,uint32_t pipe) {
 if(ddi>1 || pipe>2)return false;
 const auto buffer=0x64000+0x100*ddi,control=0x60540+0x1000*pipe;
 const auto conf=read(0x70008+0x1000*pipe);
 auto value=read(buffer);const auto pattern=read(control);
 if(conf==UINT32_MAX || value==UINT32_MAX || pattern==UINT32_MAX || (conf&0xC0000000U))return false;
 if(value&0x80000000U)write(buffer,value&~0x80000000U);
 for(unsigned n=0;;++n) {
  value=read(buffer);
  if(value==UINT32_MAX || (value&0x80000000U))return false;
  if(value&0x80U)break;
  if(n==60)return false;
  delayUs(10);
 }
 if(pattern&0x80000000U)write(control,pattern&~0x80000000U);
 const auto after=read(control);
 return after!=UINT32_MAX && !(after&0x80000000U);
}
}
