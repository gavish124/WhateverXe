// Contract: the same register writes as WhateverGreen's BrightnessRequestEventSource::checkForWork().
#include "kern_backlight_smoother.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>
using namespace BacklightSmoother;
using Writes=std::vector<uint32_t>;
// WhateverGreen's loop, transcribed. `stop` writes happen before a newer request arrives.
static Writes reference(const Config &c,uint32_t current,uint32_t target,size_t stop=SIZE_MAX) {
 Writes w;
 if(current==target)return w;
 target=std::max(target,c.lower);target=std::min(target,c.upper);
 const uint32_t distance=std::max(current,target)-std::min(current,target);
 if(distance>c.threshold)for(uint32_t i=1;i<c.steps;i++) {
  if(w.size()==stop)return w;
  w.push_back(current<target ? current+uint32_t(uint64_t(i)*distance/c.steps) : current-uint32_t(uint64_t(i)*distance/c.steps));
 }
 if(w.size()!=stop)w.push_back(target);
 return w;
}
static Writes ours(const Config &c,uint32_t current,uint32_t target,size_t stop=SIZE_MAX) {
 Writes w;Ramp r;
 if(r.begin(c,current,target))while(r.active && w.size()!=stop)w.push_back(r.next());
 return w;
}
int main() {
 const uint32_t levels[] {0,1,2,34,35,36,100,300,301,4999,46791,65534,65535,96000,120000};
 Config configs[5];
 configs[1].steps=1;configs[2].steps=25;configs[2].threshold=300;
 configs[3].lower=100;configs[3].upper=50000;configs[4].steps=500;configs[4].threshold=1;
 for(auto &c:configs) {
  c.sanitize();
  for(auto a:levels)for(auto b:levels) {
   const auto w=ours(c,a,b);assert(w==reference(c,a,b));
   if(a!=b)assert(!w.empty() && w.back()==c.clamp(b));
   // A newer request starts from the level reached so far.
   for(size_t stop:{size_t(1),size_t(7)}) {
    const auto x=ours(c,a,b,stop),y=reference(c,a,b,stop);assert(x==y);
    if(!x.empty())for(auto d:levels)assert(ours(c,x.back(),d)==reference(c,y.back(),d));
   }
  }
 }
 // Defaults: 35 writes, so a change takes 34 * 7 ms whatever its size.
 assert(ours(Config{},0,65535).size()==35 && ours(Config{},100,110).size()==35);
 // The threshold itself still counts as too short.
 Config t;t.threshold=300;assert(ours(t,0,300).size()==1 && ours(t,0,301).size()==35);
 Config bad;bad.steps=0;bad.lower=10;bad.upper=5;bad.sanitize();
 assert(bad.steps==35 && bad.lower==0 && bad.upper==UINT32_MAX);
 // No overflow with large user values.
 Config big;big.steps=UINT32_MAX;Ramp r;assert(r.begin(big,0,UINT32_MAX));r.step=UINT32_MAX-1;
 assert(r.next()==UINT32_MAX-1 && r.next()==UINT32_MAX && !r.active);
 r.direct(t,42);assert(r.active && r.next()==42 && !r.active);
 puts("PASS: WhateverGreen write sequence, bounds, threshold, restart, direct write");
}
