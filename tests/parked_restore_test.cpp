#include <cassert>
#include <cstdio>
#include "../src/parked_restore.hpp"
int main(){
 using namespace parked_restore;
 Index db;
 assert(db.add(registration,L"0123456789ABCDEF_STOCK81=IDFWM2"));
 assert(db.add(style,L"0123456789ABCDEF_STOCK81=Massachusetts250"));
 assert(db.add(lettering,L"0123456789ABCDEF_STOCK81=White"));
 assert(db.add(style,L"00000000000000AA_AB123=Massachusetts")); // style-only
 assert(db.add(style,L"00000000000000BB_NULL=Unknown"));
 assert(db.add(registration,L"00000000000000CC_AA=VAN ITY"));
 assert(db.add(lettering,L"00000000000000DD_UNUSED=Dark")); // orphan ignored
 assert(db.add(style,L"BAD_KEY=Massachusetts"));
 db.finish();
 assert(db.count==3);
 assert(db.contains(0x0123456789abcdefULL)&&db.contains(0xaa)&&db.contains(0xcc));
 assert(!db.contains(0xbb)&&!db.contains(0xdd)&&!db.contains(0));
 const Profile* p=db.match(0x0123456789abcdefULL,"IDFWM2");
 assert(p&&p->design==style_profile::anniversary&&p->mode==vanity_tint::white);
 assert(db.match(0x0123456789abcdefULL,"STOCK81")==p);
 assert(!db.match(0x0123456789abcdefULL,"IDFW M2")&&!db.match(0xaa,"IDFWM2"));
 p=db.match(0xaa,"AB123");
 assert(p&&!*p->custom&&p->design==style_profile::standard&&p->mode==vanity_tint::automatic);
 assert(db.match(0xcc,"VAN ITY")&&!db.match(0xcc,"VANITY"));
 // Duplicate saved registrations on the same model are ambiguous.
 assert(db.add(registration,L"0123456789ABCDEF_OTHER=IDFWM2"));db.finish();
 assert(!db.match(0x0123456789abcdefULL,"IDFWM2"));
 assert(db.match(0x0123456789abcdefULL,"STOCK81"));
 Model model{};char stock[9]{};
 assert(!parse_key(L"0000000000000000_X",18,model,stock));
 assert(!parse_key(L"0123456789ABCDEZ_X",18,model,stock));
 unsigned count=99;
 assert(array_count((uint64_t(32)<<32)|14,16,count)&&count==14);
 assert(array_count((uint64_t(32)<<32)|0,16,count)&&count==0);
 assert(!array_count((uint64_t(32)<<32)|33,16,count));
 assert(!array_count((uint64_t(64)<<32)|10,16,count));
 assert(!array_count((uint64_t(32)<<32)|1,8,count));
 assert(!array_count(0x1234567890abcdefULL,16,count));
 Schedule s;assert(s.due(100));s.begin(100,33);assert(!s.due(101)&&s.pending());
 unsigned visited=0,visits=0;
 while(s.pending()){
  unsigned budget=batch;while(budget--&&s.pending()){assert(s.take()==visited);++visited;}++visits;
 }
 assert(visited==33&&visits==5&&batch==8);
 assert(!s.due(4599)&&s.due(4600));
 Schedule early;
 early.begin(1000,3);early.adapt(1000,1000,false,false);
 assert(early.next==2500&&early.take()==0);
 early.adapt(1750,1000,false,true);assert(early.next==6250&&early.take()==1);
 early.adapt(2500,1000,true,true);assert(early.next==6250&&early.take()==2);
 early.begin(16000,0);early.adapt(16000,1000,false,false);assert(early.next==20500);
 puts("PASS: cached legacy/style-only profiles, exact unique identity, capped managed array, 8-item/750ms processing budget.");
}
