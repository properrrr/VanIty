#pragma once
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include "style_profile.hpp"
#include "position.hpp"
#include "tint_policy.hpp"

// Bounded, allocation-free saved-profile index. Parsing happens only on
// initialization or after F8 writes; model hashes are sorted for cheap
// background membership tests. The original INI remains authoritative.
namespace parked_restore {
using Model=uint64_t;
constexpr unsigned maxProfiles=512,maxNearby=32,batch=8;
constexpr uint64_t refreshMs=4500,visitMs=750;
enum Section { registration,style,lettering,indent };
struct Profile {
 Model model;
 char stock[9],custom[9];
 int design,mode;unsigned spaces;
};
inline bool plate_text(const wchar_t* text,char out[9],size_t n){
 if(!text||!n||n>8||text[0]==L' '||text[n-1]==L' ')return false;
 for(size_t i=0;i<n;i++){
  wchar_t c=text[i];if(c>=L'a'&&c<=L'z')c-=32;
  if(c!=L' '&&!(c>=L'A'&&c<=L'Z')&&!(c>=L'0'&&c<=L'9'))return false;
  out[i]=(char)c;
 }
 out[n]=0;return true;
}
inline bool parse_key(const wchar_t* text,size_t len,Model& model,char stock[9]){
 if(!text||len<18||len>25||text[16]!=L'_')return false;
 Model h=0;
 for(unsigned i=0;i<16;i++){
  unsigned char digit=0;wchar_t c=text[i];
  if(c>=L'0'&&c<=L'9')digit=(unsigned char)(c-L'0');
  else if(c>=L'A'&&c<=L'F')digit=(unsigned char)(c-L'A'+10);
  else if(c>=L'a'&&c<=L'f')digit=(unsigned char)(c-L'a'+10);
  else return false;
  h=(h<<4)|digit;
 }
 if(!h||!plate_text(text+17,stock,len-17))return false;
 model=h;return true;
}
struct Index {
 Profile entries[maxProfiles]{};
 unsigned count=0;
 bool overflow=false;
 void reset(){count=0;overflow=false;}
 bool add(Section section,const wchar_t* row){
  const wchar_t* eq=wcschr(row,L'=');if(!eq)return true;
  Model model=0;char stock[9]{};
  if(!parse_key(row,(size_t)(eq-row),model,stock))return true;
  const wchar_t* val=eq+1;char custom[9]{};
  int design=style_profile::game;
  if(section==registration&&!plate_text(val,custom,wcslen(val)))return true;
  if(section==style){design=style_profile::parse(val);if(!design)return true;}
  Profile* p=nullptr;
  for(unsigned i=0;i<count;i++)if(entries[i].model==model&&!strcmp(entries[i].stock,stock)){p=&entries[i];break;}
  if(!p){
   if(section==lettering||section==indent)return true;
   if(count>=maxProfiles){overflow=true;return false;}
   p=&entries[count++];*p={};p->model=model;strcpy(p->stock,stock);p->mode=vanity_tint::automatic;
  }
  if(section==registration)strcpy(p->custom,custom);
  else if(section==style)p->design=design;
  else if(section==indent){if(val[0]>=L'1'&&val[0]<=L'7'&&!val[1])p->spaces=val[0]-L'0';}
  else p->mode=vanity_tint::parse(val);
  return true;
 }
 void finish(){
  if(overflow){count=0;return;}
  // Insertion sort runs only on profile reload; at most 512 items.
  for(unsigned i=1;i<count;i++){
   Profile p=entries[i];unsigned j=i;
   while(j&&entries[j-1].model>p.model){entries[j]=entries[j-1];--j;}
   entries[j]=p;
  }
 }
 unsigned lower(Model m)const{
  unsigned lo=0,hi=count;
  while(lo<hi){unsigned mid=lo+(hi-lo)/2;if(entries[mid].model<m)lo=mid+1;else hi=mid;}
  return lo;
 }
 bool contains(Model m)const{unsigned i=lower(m);return i<count&&entries[i].model==m;}
 const Profile* match(Model m,const char* text)const{
  const Profile* found=nullptr;
  for(unsigned i=lower(m);i<count&&entries[i].model==m;i++){
   const Profile& p=entries[i];
   // Skip unusable legacy placeholders before testing for ambiguity.
   if(position::placeholder(p.stock)||position::placeholder(p.custom))continue;
   // Never guess on model alone or normalize spaces while identifying
   // a parked vehicle. Ambiguous registrations must wait for F8.
   if(strcmp(text,p.stock)&&(!*p.custom||strcmp(text,p.custom)))continue;
   if(found)return nullptr;
   found=&p;
  }
  return found;
 }
};
// Verified RAGE managed array layout from VISE's entity-lifecycle
// documentation (GTA VI 1.0.2.1): count/capacity in qword +8, element
// size in +0x10, actual 16-byte handles at +0x28.
inline bool array_count(uint64_t countCap,uint64_t elementSize,unsigned& count){
 const unsigned n=(unsigned)countCap,cap=(unsigned)(countCap>>32);
 if((unsigned)elementSize!=16||cap>maxNearby||n>cap)return false;
 count=n;return true;
}
struct Schedule {
 uint64_t next=0;
 unsigned cursor=0,count=0;
 bool due(uint64_t now)const{return now>=next;}
 void begin(uint64_t now,unsigned n){cursor=0;count=n;next=now+refreshMs;}
 void adapt(uint64_t now,uint64_t ready,bool already,bool restored){
  if(restored&&!already)next=now+refreshMs;
  else if(!restored&&now>=ready&&now-ready<15000&&next>now+1500)next=now+1500;
 }
 bool pending()const{return cursor<count;}
 unsigned take(){return cursor++;}
 void discard(){cursor=count=0;}
};
}
