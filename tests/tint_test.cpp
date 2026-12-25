#include <cassert>
#include <cstdio>
#include "../src/tint_policy.hpp"
int main(){
 using namespace vanity_tint;
 assert(parse(nullptr)==automatic&&parse(L"")==automatic&&parse(L"Unknown")==original);
 assert(parse(L"Red")==dark);
 assert(parse(L"PaletteTest")==automatic);
 for(int i=0;i<=3;i++)assert(parse(value(i))==i);
 assert(resolve(automatic,style_profile::standard)==dark);
 assert(resolve(automatic,style_profile::anniversary)==white);
 assert(resolve(dark,style_profile::anniversary)==dark);
 assert(resolve(white,style_profile::standard)==white);
 assert(resolve(white,style_profile::game)==original);
 assert(resolve(original,style_profile::anniversary)==original);
 constexpr uint32_t light[]={0x90ffffffu,0xb0ffffffu};
 constexpr uint32_t darkWords[]={0xd0ffffffu,0xf0ffffffu};
 for(int i=0;i<2;i++){
  assert(replacement(dark,light[i])==darkWords[0]);
  assert(replacement(dark,darkWords[i])==darkWords[0]);
  assert(replacement(white,darkWords[i])==light[0]);
  assert(replacement(white,light[i])==light[0]);
 }
 assert(replacement(original,0x90ffffffu)==0x90ffffffu);
 assert(replacement(dark,0x902020c8u)==0x902020c8u);
 assert(replacement(white,0xffffffffu)==0xffffffffu);
 assert(!supported_word(0xffffffffu));
 assert(!supported_word(0x90fff000u));
 assert(can_replace(dark,true,1,1,0x90ffffffu,0x90ffffffu));
 assert(can_replace(white,true,1,1,0xd0ffffffu,0xd0ffffffu));
 assert(!can_replace(original,true,1,1,0x90ffffffu,0x90ffffffu));
 assert(!can_replace(dark,false,1,1,0x90ffffffu,0x90ffffffu));
 assert(!can_replace(dark,true,1,2,0x90ffffffu,0x90ffffffu));
 assert(!can_replace(dark,true,1,1,0x90ffffffu,0xd0ffffffu));
 constexpr uint32_t variants[]={0x00ffffffu,0x10ffffffu,0x20ffffffu,0x30ffffffu,
   0x40ffffffu,0x60ffffffu,0x80ffffffu,0xa0ffffffu,0xc0ffffffu};
 for(auto word:variants){
  assert(can_replace(white,true,1,1,word,word));
  assert(can_replace(dark,true,1,1,word,word));
  assert(replacement(dark,word)==0xd0ffffffu);
  assert(replacement(white,word)==0x90ffffffu);
  assert(replacement(original,word)==word);
 }
 assert(!can_replace(white,true,1,1,0x50ffffffu,0x50ffffffu));
 puts("PASS: native dark/white bit policy, automatic colors, legacy Red migration and conservative guards.");
}
