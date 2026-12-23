#include <cassert>
#include <cstdio>
#include "../src/controls.hpp"
using namespace v59;
using namespace vanity_controls;
static unsigned calls;
static unsigned mapPads, selectPads;
static bool failExit, failSecondary;
static int mock(void*,unsigned long long hash,Native* n) {
 assert(hash==disableAction);assert(n->size==sizeof(Native));assert(n->arg_count==3);
 assert(n->return_count==0);assert(n->flags==0);assert(n->args[2]==1);
 if(calls==0){assert(n->args[0]==0&&n->args[1]==exitAction);}
 if(n->args[1]==mapAction) mapPads|=1u<<n->args[0];
 if(n->args[1]==frontendSelectAction) selectPads|=1u<<n->args[0];
 ++calls;
 if(failExit&&n->args[1]==exitAction)return 1;
 if(failSecondary&&n->args[1]!=exitAction)return 1;
 return 0;
}
int main(){
 Host host{};host.invoke_native=mock;
 assert(!suppressGameplay(nullptr));
 Host missing{};assert(!suppressGameplay(&missing));
 calls=0;assert(suppressGameplay(&host));assert(calls==sizeof(actions)/sizeof(actions[0])+sizeof(frontend)/sizeof(frontend[0]));
 assert(mapPads==5u&&selectPads==5u); // game pad 0 and frontend pad 2
 calls=0;failExit=true;assert(!suppressGameplay(&host));assert(calls==1);
 calls=0;failExit=false;failSecondary=true;assert(suppressGameplay(&host));assert(calls==sizeof(actions)/sizeof(actions[0])+sizeof(frontend)/sizeof(frontend[0]));
 puts("PASS: native hash, ABI slots, priority exit action, map protection on pads 0/2, and error handling");
}
