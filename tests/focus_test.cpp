#include <cassert>
#include <cstdio>
#include "../src/focus_policy.hpp"
int main(){
 using namespace vanity_focus;
 assert(accept_apply(false,true));
 assert(!accept_apply(false,false));
 assert(!accept_apply(true,true));
 assert(!accept_apply(true,false));
 assert(allow_tick(true,false));
 assert(!allow_tick(false,false));
 assert(allow_tick(true,true));
 assert(allow_tick(false,true));
 puts("PASS: explicitly confirmed Apply survives foreground change after close; unfocused/cancelled editor cannot submit.");
}
