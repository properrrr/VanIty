#include <cassert>
#include "../src/position.hpp"
#include "../src/parked_restore.hpp"
int main(){
 using namespace position;
 assert(shift(0x3F03030D101F083FULL,7)==0x03030D101F083F3FULL);
 assert(shift(0x3F3F03030D101F08ULL,7)==0x03030D101F083F3FULL);
 char in[]="  PROPER",bad[]="   ",over[]="   PROPER",temp[]="BOB  RU",out[10];unsigned n;
 assert(split(in,n)&&n==2&&!strcmp(in,"PROPER"));
 assert(!split(bad,n)&&!split(over,n)&&!split(temp,n));
 assert(!mirror("BOB  RU ",out)&&!mirror("BOB  RU",out));
 assert(mirror(" PROPER ",out)&&!strcmp(out,"PROPER"));
 assert(shift(0x3f08000b0b15073fULL,2)==0x08000b0b15073f3fULL);
 assert(shift(0x0102030405060708ULL,2)==0x0102030405060708ULL);
 assert(shift(0x3f3f3f3f3f3f3f3fULL,2)==0x3f3f3f3f3f3f3f3fULL);
 using namespace parked_restore;Index db{};
 db.add(registration,L"0000000000000002_BOB  RU=TEST");
 db.add(style,L"0000000000000002_BOB  RU=Massachusetts");
 db.add(style,L"0000000000000002_TEST=Massachusetts");
 db.add(indent,L"0000000000000002_TEST=1");db.finish();
 auto exact=db.match(2,"TEST");assert(exact&&exact->spaces==1&&!strcmp(exact->stock,"TEST"));
 assert(!db.match(2,"BOB  RU"));
 db.reset();
 db.add(registration,L"0000000000000001_STOCK=PROPER");
 db.add(indent,L"0000000000000001_STOCK=2");db.finish();
 auto p=db.match(1,"PROPER");assert(p&&p->spaces==2);
 db.add(registration,L"0000000000000001_OTHER=PROPER");db.finish();
 assert(!db.match(1,"PROPER"));
}
