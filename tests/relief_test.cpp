#include <cassert>
#include <cstdint>
#include <cstdio>
#include "../src/relief_policy.hpp"
int main(){
 using namespace vanity_relief;
 static_assert(colorOffset==0x28&&reliefOffset==0x2c);
 static_assert(neutral[0]==128&&neutral[1]==128&&neutral[2]==255&&neutral[3]==128);
 constexpr uint64_t key=0x12345678;
 assert(can_replace(true,key,key,19,19,40,30));
 assert(!can_replace(false,key,key,19,19,40,30));
 assert(!can_replace(true,0,0,19,19,40,30));
 assert(!can_replace(true,key,key+1,19,19,40,30));
 assert(!can_replace(true,key,key,19,20,40,30));
 assert(!can_replace(true,key,key,19,19,19,30));
 assert(!can_replace(true,key,key,19,19,30,30));
 unsigned output[12]{};
 output[8]=11;output[9]=12;output[10]=18;output[11]=19;
 output[colorOffset/4]=30;
 if(can_replace(true,key,key,19,output[reliefOffset/4],40,30))output[reliefOffset/4]=40;
 assert(output[8]==11&&output[9]==12&&output[10]==30&&output[11]==40);
 puts("PASS: guarded background relief index substitution leaves both native glyph descriptors unchanged.");
}
