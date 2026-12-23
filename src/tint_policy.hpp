#pragma once
#include <stdint.h>
#include <wchar.h>
#include "style_profile.hpp"
namespace vanity_tint {
enum Mode { original=0, dark=1, white=2, automatic=3 };
// Tested native dark/white layout selection. Keep glyphs and embossing.
// Custom RGB experiments have been removed.
constexpr uint32_t darkBit=0x40000000u;
constexpr bool legacy_word(uint32_t stock){
 const uint32_t high=stock>>24;
 return (stock&0x00ffffffu)==0x00ffffffu&&(high==0x90||high==0xb0||high==0xd0||high==0xf0);
}
// Only extend to the nine additional native values observed in the mod shop.
constexpr bool supported_word(uint32_t w){
 return legacy_word(w)||w==0x00ffffffu||w==0x10ffffffu||w==0x20ffffffu||
 w==0x30ffffffu||w==0x40ffffffu||w==0x60ffffffu||w==0x80ffffffu||
 w==0xa0ffffffu||w==0xc0ffffffu;
}
inline int resolve(int mode,int style){
 if(!style_profile::valid_custom(style))return original;
 return mode==automatic?(style_profile::white_ink(style)?white:dark):
   (mode==dark||mode==white?mode:original);
}
constexpr uint32_t replacement(int mode,uint32_t stock){
 if(!supported_word(stock))return stock;
 if(!legacy_word(stock))return mode==dark?0xd0ffffffu:mode==white?0x90ffffffu:stock;
 if(mode==dark)return stock|darkBit;
 if(mode==white)return stock&~darkBit;
 return stock;
}
constexpr bool can_replace(int mode,bool callerMatched,uint64_t expectedGlyph,uint64_t emittedGlyph,uint32_t expected,uint32_t emitted){
 return (mode==dark||mode==white)&&callerMatched&&expectedGlyph==emittedGlyph&&expected==emitted&&supported_word(expected);
}
inline int parse(const wchar_t* text){
 if(!text||!*text||!wcscmp(text,L"Auto")||!wcscmp(text,L"PaletteTest"))return automatic;
 if(!wcscmp(text,L"Dark")||!wcscmp(text,L"Red"))return dark;
 if(!wcscmp(text,L"White"))return white;
 return original;
}
inline const wchar_t* value(int mode){return mode==dark?L"Dark":mode==white?L"White":mode==automatic?L"Auto":L"Game";}
inline const char* label(int mode){return mode==dark?"dark":mode==white?"white":mode==automatic?"auto":"original";}
}
