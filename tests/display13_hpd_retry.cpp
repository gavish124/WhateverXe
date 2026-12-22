// Contract: Linux v6.12 intel_ddi_hotplug() repeats a Type-C detection up to 5 times when the sink
// does not answer. Not covered here: the native handler, the workloop timer and the hardware.
#include "kern_display13_hpd_retry.hpp"
#include <cassert>
#include <cstdio>
using namespace Display13HPDRetry;
int main() {
 // Only a connected Type-C port with a silent sink is retried.
 assert(State::unanswered(true,3,0));
 assert(!State::unanswered(false,1,0) && !State::unanswered(true,0,0));
 assert(!State::unanswered(true,3,1) && !State::unanswered(true,3,2));
 State s;bool reset;
 assert(!s.pending() && !s.take(5,true,reset));
 assert(!s.edge(5,3,false) && !s.pending());
 // Five attempts, the last two with a port reset, then none.
 assert(s.edge(5,3,true) && s.pending() && s.mode[5]==3);
 for(unsigned i=0;i<Attempts;++i) {assert(s.take(5,true,reset));assert(reset==(i>=Attempts-ResetFrom));s.result(5,true);}
 assert(!s.pending() && !s.take(5,true,reset));
 // Success stops the retries.
 s.edge(5,3,true);assert(s.take(5,true,reset));s.result(5,false);assert(!s.pending());
 // An unplug in between stops them too, seen by the edge or by the port state.
 s.edge(5,3,true);s.edge(5,3,false);assert(!s.pending());
 s.edge(5,3,true);assert(!s.take(5,false,reset) && !s.pending());
 // Ports are independent; a new edge gives a full count again.
 s.edge(5,3,true);s.edge(6,3,true);assert(s.take(5,true,reset));s.edge(5,3,true);
 assert(s.left[5]==Attempts && s.left[6]==Attempts);
 s.clear();assert(!s.pending());
 assert(!s.edge(7,3,true) && !s.take(7,true,reset));
 puts("PASS: silent sinks only, five attempts, late reset, unplug, success, independent ports");
}
