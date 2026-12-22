// Type-C hot-plug retry. The native handler asks a new sink for its DPCD about 20 times within
// 0.15 s and then returns for good. Unpowered USB-C to HDMI converters need longer to start.
// Linux intel_ddi_hotplug() repeats the detection once a second, 5 times, for the same reason.
#pragma once
#include <stdint.h>
namespace Display13HPDRetry {
constexpr unsigned Ports=7, Attempts=5, DelayMs=1000;
// From this many attempts left, take the port down first, as an unplug does.
constexpr unsigned ResetFrom=2;
struct State {
 uint8_t left[Ports] {};
 uint32_t mode[Ports] {};
 // The native handler keeps the port mode and leaves the sink state at 0 only when
 // HPD is high but the sink did not answer. State 1 is an empty dongle, 2 a sink.
 static bool unanswered(bool typeC,uint32_t portMode,uint32_t sinkState) {
  return typeC && portMode && !sinkState;
 }
 // A real HPD edge starts a new count, whatever was pending.
 bool edge(unsigned ddi,uint32_t requestedMode,bool failed) {
  if(ddi>=Ports)return false;
  mode[ddi]=requestedMode;left[ddi]=failed ? Attempts : 0;return failed;
 }
 // Takes one attempt. Returns false when this port has nothing to retry.
 bool take(unsigned ddi,bool stillUnanswered,bool &reset) {
  reset=false;
  if(ddi>=Ports || !left[ddi])return false;
  if(!stillUnanswered) {left[ddi]=0;return false;}
  reset=left[ddi]<=ResetFrom;--left[ddi];return true;
 }
 void result(unsigned ddi,bool failed) {if(ddi<Ports && !failed)left[ddi]=0;}
 bool pending() const {
  for(auto n:left)if(n)return true;
  return false;
 }
 void clear() {for(auto &n:left)n=0;}
};
}
