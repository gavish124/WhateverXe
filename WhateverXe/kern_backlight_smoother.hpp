// Backlight smoother with the behavior of WhateverGreen's BLS (kern_igfx_backlight.cpp).
// Every value is a raw panel level: the PWM duty register value, or 0..65535 on an AUX panel.
// A request starts at the level the panel has now, moves in `steps` equal parts of `interval` ms
// and ends with the exact target. A newer request starts again from the level reached so far.
#pragma once
#include <stdint.h>
namespace BacklightSmoother {
struct Config {
 uint32_t steps {35},interval {7},threshold {0},lower {0},upper {UINT32_MAX};
 void sanitize() {
  if(!steps)steps=35;
  if(lower>upper) {lower=0;upper=UINT32_MAX;}
 }
 uint32_t clamp(uint32_t v) const {return v<lower ? lower : v>upper ? upper : v;}
};
struct Ramp {
 uint32_t from {},to {},step {},steps {};
 bool active {};
 // Returns false when the panel is already at the requested level.
 bool begin(const Config &c,uint32_t current,uint32_t requested) {
  active=false;
  if(current==requested)return false;
  from=current;to=c.clamp(requested);steps=c.steps;
  const uint32_t distance=from>to ? from-to : to-from;
  step=distance>c.threshold ? 1 : steps;  // too short: only the final write
  active=true;return true;
 }
 // Used when the current level cannot be read.
 void direct(const Config &c,uint32_t requested) {
  from=to=c.clamp(requested);step=steps=1;active=true;
 }
 // The next value to write. The last one is the target and ends the ramp.
 uint32_t next() {
  if(step>=steps) {active=false;return to;}
  const uint64_t part=uint64_t(step++)*(from>to ? from-to : to-from)/steps;
  return from>to ? from-uint32_t(part) : from+uint32_t(part);
 }
};
}
