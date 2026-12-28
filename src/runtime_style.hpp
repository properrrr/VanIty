// VanIty guarded runtime plate renderer.
// VISE v0.9.7 native texture creation layout (MIT; see license and README).
#pragma once
#include "vise.h"
#include "relief_policy.hpp"
namespace vanity_style {
static const vise_host_api_v1* full=nullptr;
static vise_handle_t hook{};
constexpr unsigned imageBytes=512*256*4;
struct Art {
 unsigned char* pixels;
 wchar_t filename[MAX_PATH];
 bool ready,attempted;
 U texture;
};
static Art arts[style_profile::maxStyles]{};
// One shared, procedurally flat normal map, loaded only for a validated pair.
static U flatTexture=0;
static unsigned char* flatPixels=nullptr;
static bool flatAttempted=false;
static unsigned char previewPixels[imageBytes]{};
static int previewStyle=0; // editor thread only
static Art* artwork(int style){return style_profile::valid_custom(style)?&arts[style-1]:nullptr;}
static bool available(int style){auto* a=artwork(style);return a&&a->ready;}
static bool stopped=false;
static volatile LONG tintCallerVerified=0;
using Describe=void(*)(void*,void*);
static Describe original=nullptr;
static const unsigned char readySig[]={0x48,0x8b,0x05,0xc1,0xd4,0xa8,0x04,0x48,0x85,0xc0,0x0f,0x94,0xc2,0x81,0xe1};
static const unsigned char lookupSig[]={0x56,0x48,0x83,0xec,0x20,0x48,0x89,0xd6,0xe8,0xc3,0x08,0xd5,0xff,0x8b,0x08};
static const unsigned char callerSig[]={0x8b,0x86,0x38,0x01,0x00,0x00,0x89,0x42,0x0c,0xe8,0x21,0x01,0x00,0x00};
static const unsigned char rendererSig[]={0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x85,0xd2};
// Extracted from the VODKA 0.9.0 renderer: 4 consecutive descriptor writes,
// with the diffuse background from data+0x18 and its companion from +0x28.
static const unsigned char pairSig[]={0x44,0x89,0x76,0x20,0x44,0x89,0x7e,0x24,0x48,0x29,0xd1,0x48,0x29,0xd0,0x48,0xc1,0xe9,0x05,0x48,0xc1,0xe8,0x05,0x89,0x4e,0x28,0x89,0x46,0x2c};
static const unsigned char normalLookupSig[]={0x48,0x8b,0x57,0x28,0x8b,0x4f,0x08,0x48,0x89,0xc3};
static const unsigned char createSig[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x68};
static const unsigned char lockSig[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28,0x8b,0x69,0x1c};
static const unsigned char unlockSig[]={0x48,0x8b,0x01,0xff,0x49,0x10,0x75,0x2a,0x49,0xb8,0,0,0,0,0xff,0xff};
static void line(const char* s){trace(s);}
// Windows x64 aligned sequentially consistent atomic loads compile to
// ordinary loads, unlike locked compare/exchange reads. Keep all existing
// sequence/generation checks and the Interlocked publication writes.
static U atom64(volatile LONG64* a){return (U)__atomic_load_n(a,__ATOMIC_SEQ_CST);}
static LONG atom32(volatile LONG* a){return __atomic_load_n(a,__ATOMIC_SEQ_CST);}
static bool read(U address,void* dst,SIZE_T len){
 if(address<0x10000||!len||address+len<address)return false;
 MEMORY_BASIC_INFORMATION m{};
 if(!VirtualQuery((const void*)address,&m,sizeof m)||m.State!=MEM_COMMIT||
    (m.Protect&(PAGE_GUARD|PAGE_NOACCESS))||address+len>(U)m.BaseAddress+m.RegionSize)return false;
 DWORD access=m.Protect&0xff;
 if(access!=PAGE_READONLY&&access!=PAGE_READWRITE&&access!=PAGE_WRITECOPY&&
    access!=PAGE_EXECUTE_READ&&access!=PAGE_EXECUTE_READWRITE&&access!=PAGE_EXECUTE_WRITECOPY)return false;
 __try {memcpy(dst,(const void*)address,len);return true;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool match(U rva,const unsigned char* bytes,unsigned count){
 unsigned char live[32]{};return count<=sizeof live&&read(base+rva,live,count)&&!memcmp(bytes,live,count);
}
static bool plate_signature(U data){
 U vt=0,slot=0;return read(data,&vt,8)&&vt==base+0x6514800&&read(vt+8,&slot,8)&&slot==base+0x52e5430;
}
static bool get_idx(U object,unsigned* idx){
 U holder=0,descriptor=0,start=0;unsigned char entry[32]{};
 if(!object||!read(object+0x28,&holder,8)||!read(holder+0x18,&descriptor,8)||
 !read(base+0xa943aa8,&start,8)||!start||descriptor<start||!read(descriptor,entry,sizeof entry))return false;
 U delta=descriptor-start;if(delta%32||delta/32>=1048576ULL)return false;
 *idx=(unsigned)(delta/32);return true;
}
// Only game-created texture, no externally written GPU descriptor.
struct TextureDesc {uint16_t width=512,height=256,mips=1;uint8_t u6=1,format=0x1c,u8=0xff,u9=0,u10=1,u11=0,f12=0,f13=0,r14[2]{};};
struct TextureSource {const void* pixels;U size;U reserved[3];};
static_assert(sizeof(TextureDesc)==16&&sizeof(TextureSource)==40,"texture layout");
static bool art_file(const wchar_t* file,unsigned char* out){
 HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 LARGE_INTEGER sz{};DWORD got=0;
 bool ok=GetFileSizeEx(f,&sz)&&sz.QuadPart==imageBytes;
 if(ok&&out)ok=ReadFile(f,out,imageBytes,&got,nullptr)&&got==imageBytes;
 CloseHandle(f);return ok;
}
static bool lock_ui(bool take){
 __try{((void(*)(void*))(base+(take?0x4b40:0x4d9dab0)))((void*)(base+0xaad44e0));return true;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static U create_art(int style){
 auto* a=artwork(style);if(!a||!a->ready)return 0;
 if(a->attempted)return a->texture;
 if(!match(0x34beb0,createSig,sizeof createSig)||!match(0x4b40,lockSig,sizeof lockSig)||!match(0x4d9dab0,unlockSig,sizeof unlockSig)){
  line("Runtime texture / UI lock signature not matched.");return 0;
 }
 U storeVt=0;if(!read(base+0xab42e88,&storeVt,8)||storeVt!=base+0x61cf7c0){line("Game picture store not ready.");return 0;}
 // Load pixel bytes only for designs actually used in the game. Retain
 // them for the lifetime of the native texture (no async upload race).
 if(!a->pixels){
  a->pixels=(unsigned char*)HeapAlloc(GetProcessHeap(),0,imageBytes);
  if(!a->pixels)return 0;
  if(!art_file(a->filename,a->pixels)){HeapFree(GetProcessHeap(),0,a->pixels);a->pixels=nullptr;return 0;}
 }
 a->attempted=true;
 if(!lock_ui(true)){line("UI lock failed.");stopped=true;return 0;}
 TextureDesc d{};TextureSource src{a->pixels,imageBytes,{0,0,0}};alignas(16) unsigned char extra[0x30]{};
 __try{
  using Create=U(*)(U,const void*,unsigned,unsigned,const void*,unsigned,uint8_t,void*,U,void*);
  a->texture=((Create)(base+0x34beb0))(0,&d,0,2,&src,8,0,extra,0,nullptr);
 }__except(EXCEPTION_EXECUTE_HANDLER){stopped=true;line("Texture create fault; disabled for this session.");}
 if(!lock_ui(false)){stopped=true;line("UI unlock fault.");}
 // Keep one native texture reference alive until the process exits. Never
 // release while a renderer command may still use its descriptor.
 return stopped?0:a->texture;
}

// Use the established game texture creation ABI, not a raw GPU descriptor.
// A failed optional background-relief replacement retains the stock relief.
static U create_flat(){
 if(flatAttempted)return flatTexture;
 if(!match(0x34beb0,createSig,sizeof createSig)||!match(0x4b40,lockSig,sizeof lockSig)||!match(0x4d9dab0,unlockSig,sizeof unlockSig))return 0;
 U storeVt=0;if(!read(base+0xab42e88,&storeVt,8)||storeVt!=base+0x61cf7c0)return 0;
 if(!flatPixels){
  flatPixels=(unsigned char*)HeapAlloc(GetProcessHeap(),0,imageBytes);
  if(!flatPixels)return 0;
  for(unsigned i=0;i<imageBytes;i+=4)memcpy(flatPixels+i,vanity_relief::neutral,4);
 }
 flatAttempted=true;
 if(!lock_ui(true)){line("Relief: UI lock failed; disabling renderer override.");stopped=true;return 0;}
 TextureDesc d{};TextureSource src{flatPixels,imageBytes,{0,0,0}};alignas(16) unsigned char extra[0x30]{};
 __try{
  using Create=U(*)(U,const void*,unsigned,unsigned,const void*,unsigned,uint8_t,void*,U,void*);
  flatTexture=((Create)(base+0x34beb0))(0,&d,0,2,&src,8,0,extra,0,nullptr);
 }__except(EXCEPTION_EXECUTE_HANDLER){flatTexture=0;stopped=true;line("Relief texture creation fault; disabling renderer override.");}
 if(!lock_ui(false)){flatTexture=0;stopped=true;line("Relief: UI unlock fault; disabling renderer override.");}
 // Retain pixel storage and game-created texture for process lifetime.
 return stopped?0:flatTexture;
}

struct Identity{U vehicle,visual,owner,data,key,font,normalKey;unsigned id,context;};
static bool snapshot(Car car,Identity* s){
 if(!base||!car.valid())return false;
 __try{
  alignas(16) Car copy=car;
  s->vehicle=((U(*)(Car*))(base+0xd35050))(&copy);
  if(!read(s->vehicle+0x9c,&s->id,4)||!s->id)return false;
  s->visual=((U(*)(unsigned))(base+0x4ec8c40))(s->id);
  if(!read(s->visual+8,&s->owner,8)||!s->owner)return false;
  s->data=((U(*)(U))(base+0x37d880))(s->owner);
  return plate_signature(s->data)&&read(s->data+8,&s->context,4)&&s->context&&
    read(s->data+0x18,&s->key,8)&&s->key&&read(s->data+0x88,&s->font,8)&&read(s->data+0x28,&s->normalKey,8);
 }__except(EXCEPTION_EXECUTE_HANDLER){stopped=true;line("Style snapshot fault; style overrides disabled.");return false;}
}
// Small bounded live registry. All members used by the render thread use
// ordered atomic loads, Interlocked stores and a sequence number to reject partial updates.
// Context and owner generation must still match at each draw. The game
// continues to own the stock data. Slots contain no borrowed texture refs.
struct Slot{
 volatile LONG indent,seq,context,id,stockIndex,customIndex,style,hits,tint,tintHits,tintOriginal,tintApplied,reliefEnabled,stockNormal,flatNormal,reliefHits;
 bool reported,tintReported,reliefReported; // script thread only
 volatile LONG64 data,vehicle,visual,owner,key,font,normalKey;
};
static Slot slots[8]{};
// Publish occupied slots after the writer completes the identity update.
// Readers still verify the live vehicle, descriptor and generation.
static volatile LONG occupied=0;
static LONG slot_bit(Slot& slot){return 1L<<(&slot-slots);}
static unsigned nextSlot=0;
static void reset(Slot& slot){
 InterlockedAnd(&occupied,~slot_bit(slot));
 InterlockedIncrement(&slot.seq);
 InterlockedExchange64(&slot.data,0);slot.reported=false;slot.tintReported=false;slot.reliefReported=false;
 InterlockedIncrement(&slot.seq);
}
static void clear_all(){for(auto& slot:slots)reset(slot);}
static bool same(const Slot* raw,const Identity& s){auto& slot=*const_cast<Slot*>(raw);
 return atom64(&slot.data)==s.data&&atom64(&slot.vehicle)==s.vehicle&&atom32(&slot.id)==(LONG)s.id&&atom64(&slot.visual)==s.visual&&atom64(&slot.owner)==s.owner&&atom64(&slot.key)==s.key&&atom32(&slot.context)==(LONG)s.context&&atom64(&slot.font)==s.font&&atom64(&slot.normalKey)==s.normalKey;
}
static void clear_vehicle(const Identity& s){
 for(auto& slot:slots)if(atom64(&slot.data)==s.data||(atom64(&slot.vehicle)==s.vehicle&&atom32(&slot.id)==(LONG)s.id))reset(slot);
}
static void clear_car(Car car){Identity s{};if(snapshot(car,&s))clear_vehicle(s);}
// Addresses were checked during binding and are revalidated in poll.
// Check the actual live identity every draw, even if two draws share a frame.
__attribute__((noinline)) static bool live_pair(U v,unsigned id,U visual,U owner){
 return *(const volatile unsigned*)(v+0x9c)==id && *(const volatile U*)(visual+8)==owner;
}
__attribute__((noinline)) static bool draw_identity(U v,unsigned id,U visual,U owner){
 if(v<0x10000 || visual<0x10000 || v>0x7fffffffffffULL-0xa0 ||
    visual>0x7fffffffffffULL-16 || !id || !owner)return false;
 __try{
  return live_pair(v,id,visual,owner);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void detour(void* data,void* output){
 U caller=(U)__builtin_return_address(0);
 original(data,output);
 if(!data||!output)return;

 for(unsigned bits=(unsigned)atom32(&occupied);bits;bits&=bits-1){
  auto& slot=slots[__builtin_ctz(bits)];
  if(atom64(&slot.data)!=(U)data)continue;
  LONG seq=atom32(&slot.seq);if(seq&1)continue;
  U v=atom64(&slot.vehicle),visual=atom64(&slot.visual),owner=atom64(&slot.owner),key=atom64(&slot.key),font=atom64(&slot.font);
  unsigned id=(unsigned)atom32(&slot.id),ctx=(unsigned)atom32(&slot.context),old=(unsigned)atom32(&slot.stockIndex),custom=(unsigned)atom32(&slot.customIndex);
  int tint=(int)atom32(&slot.tint);
  U normalKey=atom64(&slot.normalKey);
  bool relief=atom32(&slot.reliefEnabled)!=0;
  unsigned stockNormal=(unsigned)atom32(&slot.stockNormal),flatNormal=(unsigned)atom32(&slot.flatNormal);
  if(seq!=atom32(&slot.seq)||atom64(&slot.data)!=(U)data)continue;

  // Read the generation-counted entity/visual identity only if the current
  // render argument matches a slot. A recycled object cannot use stale art.
  if(!draw_identity(v,id,visual,owner))continue;
  const auto* p=(const unsigned char*)data;auto* out=(unsigned char*)output;
  __try{
   if(*(const unsigned*)(p+8)!=ctx||*(const U*)(p+0x18)!=key||*(const U*)(p+0x88)!=font||
      *(unsigned*)(out+0x28)!=old||seq!=atom32(&slot.seq))continue;
   // Pair guard: stock background still matches, and a validated normal
   // key and exact descriptor must independently match for relief changes.
   *(unsigned*)(out+vanity_relief::colorOffset)=custom;
   if(relief&&vanity_relief::can_replace(true,normalKey,*(const U*)(p+0x28),stockNormal,
         *(const unsigned*)(out+vanity_relief::reliefOffset),flatNormal,custom)&&seq==atom32(&slot.seq)){
    *(unsigned*)(out+vanity_relief::reliefOffset)=flatNormal;
    if(!atom32(&slot.reliefHits))InterlockedExchange(&slot.reliefHits,1);
   }
   // This callsite and field layout were observed in beta 4 live draws.
   // Do NOT change either glyph atlas descriptor (+0x20/+0x24).
   // Custom spacing changes the emitted string only.
   // Only an opted-in vehicle and identical native/emitted values qualify.
   unsigned offset=(unsigned)atom32(&slot.indent);
   if((tint||offset)&&atom32(&tintCallerVerified)&&caller==base+0x52e530f){
    U glyph=0,emittedGlyph=0;unsigned stockValue=0,emittedValue=0;
    memcpy(&glyph,p+0xa0,8);memcpy(&emittedGlyph,out,8);
    memcpy(&stockValue,p+0xa8,4);memcpy(&emittedValue,out+8,4);
    if(offset&&seq==atom32(&slot.seq)){
     U moved=glyph==emittedGlyph?position::shift(glyph,offset):emittedGlyph;
     if(moved!=emittedGlyph)memcpy(out,&moved,8);
    }
    if(vanity_tint::can_replace(tint,true,glyph,emittedGlyph,stockValue,emittedValue)&&seq==atom32(&slot.seq)){
     unsigned replacement=vanity_tint::replacement(tint,stockValue);
     memcpy(out+8,&replacement,4);
     if(!atom32(&slot.tintHits)){
      InterlockedExchange(&slot.tintOriginal,(LONG)stockValue);
      InterlockedExchange(&slot.tintApplied,(LONG)replacement);
      InterlockedExchange(&slot.tintHits,1);
     }
    }
   }
   if(!atom32(&slot.hits))InterlockedExchange(&slot.hits,1);
  }__except(EXCEPTION_EXECUTE_HANDLER){/* fail closed for this draw */}
  return;
 }
}
static bool installedThisBatch=false;
static bool install_hook(){
 if(vise_handle_valid(hook))return true;
 if(!capability(h,view("hooks"))||!match(0x52e5430,rendererSig,sizeof rendererSig))return false;
 vise_hook_desc_v1 desc{};desc.size=sizeof desc;desc.target_rva=0x52e5430;desc.detour=(void*)&detour;
 desc.original=(void**)&original;desc.expected=rendererSig;desc.expected_len=sizeof rendererSig;
 installedThisBatch=true;
 auto rc=full->register_hook(full->ctx,&desc,&hook);
 char b[100];snprintf(b,sizeof b,"Renderer hook status=%d original=%p",int(rc),(void*)original);line(b);
 return rc==VISE_OK&&original&&vise_handle_valid(hook);
}

struct ReliefPair{unsigned stock=0,flat=0;bool enabled=false;};
static ReliefPair validate_relief(const Identity& s,U stock,U fallbackA,U fallbackB,unsigned artIndex,const unsigned char* output){
 ReliefPair pair{};
 if(!s.normalKey||!match(0x52e553c,pairSig,sizeof pairSig)||!match(0x52e5502,normalLookupSig,sizeof normalLookupSig)){
  line("Relief: companion layout/key not verified; retaining stock relief.");return pair;
 }
 __try{
  using Lookup=U(*)(unsigned,U);
  U nativeNormal=((Lookup)(base+0x2e7220))(s.context,s.normalKey);
  unsigned emitted=0;memcpy(&emitted,output+vanity_relief::reliefOffset,4);
  U nativeVt=0,flatVt=0;
  if(!nativeNormal||nativeNormal==stock||nativeNormal==fallbackA||nativeNormal==fallbackB||
       !get_idx(nativeNormal,&pair.stock)||pair.stock!=emitted||!read(nativeNormal,&nativeVt,8)){
   line("Relief: stock companion unavailable or index mismatch; retaining stock relief.");return pair;
  }
  U flat=create_flat();
  if(!flat||!read(flat,&flatVt,8)||flatVt!=nativeVt||!get_idx(flat,&pair.flat)||pair.flat==pair.stock||pair.flat==artIndex){
   line("Relief: flat texture not validated; retaining stock relief.");return pair;
  }
  pair.enabled=true;
  char b[160];snprintf(b,sizeof b,"Relief pair validated: key=%016llX stock=%u flat=%u (glyph indices retained)",s.normalKey,pair.stock,pair.flat);line(b);
 }__except(EXCEPTION_EXECUTE_HANDLER){line("Relief: companion validation fault; retaining stock relief.");pair.enabled=false;}
 return pair;
}
static bool validate(const Identity& s,int style,unsigned* idx,unsigned* customIdx,ReliefPair* relief){
 if(!match(0x4e3ee00,readySig,sizeof readySig)||!match(0x2e7220,lookupSig,sizeof lookupSig))return false;
 U stock=0;alignas(16) unsigned char copy[0xb0]{},output[0x40]{};
 if(!read(s.data,copy,sizeof copy)){line("Style validation: plate data read failed.");return false;}
 __try{
  using Ready=unsigned char(*)(unsigned);using Lookup=U(*)(unsigned,U);
  if(!((Ready)(base+0x4e3ee00))(s.context)){line("Style validation: texture context not ready.");return false;}
  stock=((Lookup)(base+0x2e7220))(s.context,s.key);
  U fallbackA=0,fallbackB=0;
  if(!stock||!read(base+0x9f361d0,&fallbackA,8)||!read(base+0xa958678,&fallbackB,8)||
   stock==fallbackA||stock==fallbackB||!get_idx(stock,idx)){
   char b[170];snprintf(b,sizeof b,"Style validation: stock lookup invalid key=%016llX context=%08X object=%016llX",s.key,s.context,stock);line(b);return false;}

  memset(output,0xff,sizeof output);
  auto fn=original?original:(Describe)(base+0x52e5430);fn(copy,output);
  unsigned background=0;memcpy(&background,output+0x28,4);
  if(background!=*idx){char b[150];snprintf(b,sizeof b,"Style validation: stock descriptor mismatch key=%016llX index=%u output=%u",s.key,*idx,background);line(b);return false;}
  U custom=create_art(style),stockVt=0,customVt=0;
  bool ok=custom&&custom!=stock&&read(stock,&stockVt,8)&&read(custom,&customVt,8)&&stockVt==customVt&&
      get_idx(custom,customIdx)&&*idx!=*customIdx;
  char b[240];snprintf(b,sizeof b,"Style validation: key=%016llX context=%08X stockIndex=%u customIndex=%u stockVT=%016llX customVT=%016llX %s",s.key,s.context,*idx,*customIdx,stockVt,customVt,ok?"PASS":"FAIL");line(b);
  if(ok&&relief)*relief=validate_relief(s,stock,fallbackA,fallbackB,*customIdx,output);
  return ok&&!stopped;
 }__except(EXCEPTION_EXECUTE_HANDLER){stopped=true;line("Style descriptor validation fault; disabled.");return false;}
}
static bool tint_check(int tint){
 if(!tint)return true;
 bool valid=match(0x52e5301,callerSig,sizeof callerSig);
 InterlockedExchange(&tintCallerVerified,(LONG)valid);
 if(!valid)line("Tint unavailable: native caller signature mismatch.");
 return valid;
}
static bool prepare(Car car,int style,int mode){
 int tint=vanity_tint::resolve(mode,style);
 if(stopped||!full||!available(style)||!base||(!original&&!match(0x52e5430,rendererSig,sizeof rendererSig)))return false;
 Identity s{};if(!snapshot(car,&s)||!tint_check(tint))return false;
 for(auto& slot:slots)if(same(&slot,s)&&atom32(&slot.style)==(LONG)style&&atom32(&slot.tint)==(LONG)tint)return true;
 unsigned stockIdx=0,customIdx=0;ReliefPair relief{};
 return validate(s,style,&stockIdx,&customIdx,&relief)&&install_hook();
}
static bool ensure(Car car,int style,int mode,unsigned spaces=0){
 const wchar_t* design=style_profile::value(style);
 if(design&&!wcscmp(design,L"US_FL_EndlessSummer"))spaces=7; // saturate at last available slot
 int tint=vanity_tint::resolve(mode,style);
 if(stopped||!full||!available(style)||!base||(!original&&!match(0x52e5430,rendererSig,sizeof rendererSig)))return false;
 Identity s{};if(!snapshot(car,&s)||!tint_check(tint||spaces))return false;
 for(auto& slot:slots)if(same(&slot,s)&&atom32(&slot.style)==(LONG)style&&atom32(&slot.tint)==(LONG)tint){if((unsigned)atom32(&slot.indent)!=spaces){InterlockedExchange(&slot.indent,spaces);}return true;}
 unsigned stockIdx=0,customIdx=0;ReliefPair relief{};
 if(!validate(s,style,&stockIdx,&customIdx,&relief)||!install_hook())return false;
 Identity fresh{};if(!snapshot(car,&fresh)||fresh.data!=s.data||fresh.vehicle!=s.vehicle||fresh.id!=s.id||
 fresh.visual!=s.visual||fresh.owner!=s.owner||fresh.key!=s.key||fresh.context!=s.context||fresh.font!=s.font||fresh.normalKey!=s.normalKey)return false;
 clear_vehicle(s);
 Slot* dest=nullptr;
 for(auto& slot:slots)if(!atom64(&slot.data)){dest=&slot;break;}
 if(!dest){dest=&slots[nextSlot++%8];reset(*dest);}
 auto& slot=*dest;
 InterlockedIncrement(&slot.seq);
 InterlockedExchange(&slot.indent,spaces);InterlockedExchange64(&slot.vehicle,s.vehicle);InterlockedExchange64(&slot.visual,s.visual);
 InterlockedExchange64(&slot.owner,s.owner);InterlockedExchange64(&slot.key,s.key);
 InterlockedExchange64(&slot.font,s.font);InterlockedExchange(&slot.id,s.id);
 InterlockedExchange(&slot.context,s.context);InterlockedExchange(&slot.stockIndex,stockIdx);
 InterlockedExchange(&slot.customIndex,customIdx);InterlockedExchange(&slot.style,style);InterlockedExchange(&slot.hits,0);slot.reported=false;
 InterlockedExchange(&slot.tint,(LONG)tint);InterlockedExchange(&slot.tintHits,0);slot.tintReported=false;
 InterlockedExchange64(&slot.normalKey,s.normalKey);InterlockedExchange(&slot.reliefEnabled,relief.enabled?1:0);
 InterlockedExchange(&slot.stockNormal,relief.stock);InterlockedExchange(&slot.flatNormal,relief.flat);
 InterlockedExchange(&slot.reliefHits,0);slot.reliefReported=false;
 InterlockedExchange64(&slot.data,s.data);InterlockedIncrement(&slot.seq);
 InterlockedOr(&occupied,slot_bit(slot));
 char b[200];unsigned nativeColor=0;read(s.data+0xa8,&nativeColor,4);
 snprintf(b,sizeof b,"%s bound: ECS=%08X data=%016llX stock=%u custom=%u tint=%s nativeWord=%08X",style_profile::label(style),s.id,s.data,stockIdx,customIdx,vanity_tint::label(tint),nativeColor);line(b);
 return true;
}
static void poll(U now){
 if(!vise_handle_valid(hook))return;
 static U next=0;
 if(now<next)return;next=now+1000;
 if(stopped){clear_all();return;}
 for(auto& slot:slots){
  if(!atom64(&slot.data))continue;
  U v=atom64(&slot.vehicle),visual=atom64(&slot.visual),owner=atom64(&slot.owner),observedOwner=0;
  unsigned id=0;
  if(!read(v+0x9c,&id,4)||id!=(unsigned)atom32(&slot.id)||
      !read(visual+8,&observedOwner,8)||owner!=observedOwner){reset(slot);continue;}
  LONG hits=atom32(&slot.hits);
  if(hits>0&&!slot.reported){char b[100];snprintf(b,sizeof b,"%s live renderer confirmed: ECS=%08X",style_profile::label((int)atom32(&slot.style)),id);line(b);slot.reported=true;}
  LONG reliefHits=atom32(&slot.reliefHits);
  if(reliefHits>0&&!slot.reliefReported){
   char b[160];snprintf(b,sizeof b,"Background relief emitted: ECS=%08X stock=%u flat=%u",id,(unsigned)atom32(&slot.stockNormal),(unsigned)atom32(&slot.flatNormal));line(b);slot.reliefReported=true;
  }
  LONG tintHits=atom32(&slot.tintHits);
  if(tintHits>0&&!slot.tintReported){
   char b[160];snprintf(b,sizeof b,"Native lettering emitted: ECS=%08X mode=%s original=%08X replacement=%08X",id,vanity_tint::label((int)atom32(&slot.tint)),(unsigned)atom32(&slot.tintOriginal),(unsigned)atom32(&slot.tintApplied));line(b);slot.tintReported=true;
  }
 }
}
static void init(const Host* host,const wchar_t* modulePath,unsigned folderLen){
 if(host&&host->size>=offsetof(vise_host_api_v1,unregister_hook)+sizeof(void*)){
  full=(const vise_host_api_v1*)host;
  if(!full->register_hook||!full->unregister_hook)full=nullptr;
 }
 if(folderLen>=MAX_PATH-40)return;
 // One catalog read at startup. Existing two entries are always retained.
 wchar_t catalogFile[MAX_PATH]{};
 memcpy(catalogFile,modulePath,folderLen*sizeof(wchar_t));
 wcscpy(catalogFile+folderLen,L"VanIty\\Plates\\catalog.ini");
 static wchar_t catalogRows[32768]{};
 DWORD used=GetPrivateProfileSectionW(L"Plates",catalogRows,32768,catalogFile);
 if(used>=32766)line("Plate catalog too large; legacy designs retained.");
 else for(const wchar_t* row=catalogRows;*row;row+=wcslen(row)+1){
  if(style_profile::add_row(row)==style_profile::invalid)line("Ignored invalid plate catalog row.");
 }
 unsigned ready=0;
 for(int style=1;style<=style_profile::count;style++){
  Art& a=*artwork(style);const wchar_t* relative=style_profile::path(style);
  if(folderLen+wcslen(relative)>=MAX_PATH)continue;
  memcpy(a.filename,modulePath,folderLen*sizeof(wchar_t));wcscpy(a.filename+folderLen,relative);
  a.ready=art_file(a.filename,nullptr);
  if(!a.ready&&style==style_profile::standard){
   wcscpy(a.filename+folderLen,L"VanIty-Massachusetts.rgba");
   a.ready=art_file(a.filename,nullptr);
  }
  if(a.ready)++ready;
 }
 char b[128];snprintf(b,sizeof b,"Plate collection: %u available of %d configured designs.",ready,style_profile::count);line(b);
}
static void preview(HDC dc,int x,int y,int w,int height,int style){
 auto* a=artwork(style);if(!a||!a->ready)return;
 if(previewStyle!=style){
  if(!art_file(a->filename,previewPixels)){previewStyle=0;return;}
  for(unsigned i=0;i<imageBytes;i+=4){unsigned char r=previewPixels[i];previewPixels[i]=previewPixels[i+2];previewPixels[i+2]=r;}
  previewStyle=style;
 }
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=512;bi.bmiHeader.biHeight=-256;
 bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 SetStretchBltMode(dc,HALFTONE);
 StretchDIBits(dc,x,y,w,height,0,0,512,256,previewPixels,&bi,DIB_RGB_COLORS,SRCCOPY);
}
} // namespace vanity_style
