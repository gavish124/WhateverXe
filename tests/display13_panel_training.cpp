// Contract: Linux v6.12 intel_ddi_prepare_link_retrain() order: buffer off, idle, pattern off.
// Not covered here: AUX, the panel and the PHY.
#include "kern_display13_panel_training.hpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <vector>
using namespace Display13PanelTraining;
int main() {
 unsigned total=0;
 for(unsigned n=0;n<Attempts;++n){total+=pauseMs(n);assert(!n || pauseMs(n)>pauseMs(n-1));}
 assert(!pauseMs(0) && total==310 && !pauseMs(Attempts));
 assert(!pattern3(0,true,true) && pattern3(1,true,true) && !pattern3(2,true,true));
 assert(!pattern3(1,false,true) && !pattern3(1,true,false));
 for(unsigned ddi=0;ddi<2;++ddi)for(unsigned pipe=0;pipe<3;++pipe)for(unsigned idleAfter:{0U,3U,1000U}) {
  const auto buffer=0x64000+0x100*ddi,control=0x60540+0x1000*pipe,conf=0x70008+0x1000*pipe;
  std::map<uint32_t,uint32_t> regs{{buffer,0x80000006},{control,0x80040200},{conf,0}};
  std::vector<uint32_t> writes;unsigned waits=0;
  const auto read=[&](uint32_t r){return regs.at(r);};
  const auto idle=[&]{if(!(regs[buffer]&0x80000000U) && waits>=idleAfter)regs[buffer]|=0x80;};
  const auto write=[&](uint32_t r,uint32_t v){regs.at(r)=v;writes.push_back(r);idle();};
  const auto delay=[&](unsigned us){assert(us==10);++waits;idle();};
  const bool ok=stop(read,write,delay,ddi,pipe);
  assert(ok==(idleAfter<1000));
  assert(!(regs[buffer]&0x80000000U) && writes[0]==buffer);
  if(ok)assert(writes.size()==2 && writes[1]==control && regs[control]==0x00040200);
  else assert(writes.size()==1 && regs[control]==0x80040200);
  // A running pipe or an unreadable register is left alone.
  regs[buffer]=0x80000006;regs[control]=0x80040200;regs[conf]=0xC0000000;writes.clear();
  assert(!stop(read,write,delay,ddi,pipe) && writes.empty());
  regs[conf]=UINT32_MAX;assert(!stop(read,write,delay,ddi,pipe) && writes.empty());
 }
 puts("PASS: attempts, pauses, pattern choice, stop order, busy buffer, running pipe");
}
