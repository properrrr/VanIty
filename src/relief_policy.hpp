#pragma once
#include <stdint.h>
namespace vanity_relief {
// Only a confirmed background pair participates. Native glyph texture indices
// at +0x20 and +0x24 are never touched.
constexpr unsigned colorOffset=0x28, reliefOffset=0x2c;
constexpr unsigned char neutral[4]={128,128,255,128}; // flat RG (also neutral AG)
constexpr bool can_replace(bool enabled,uint64_t expectedKey,uint64_t actualKey,
 unsigned expected,unsigned actual,unsigned replacement,unsigned artIndex){
 return enabled&&expectedKey&&expectedKey==actualKey&&actual==expected
        &&replacement!=expected&&replacement!=artIndex;
}
}
