#include "../src/picker.hpp"
#include <cassert>
using namespace vanity_picker;
int main(){
 List p;p.reset(51,0);assert(p.index==0&&p.top==0);
 p.move(visibleRows);assert(p.index==11&&p.top==1);
 p.select(50);assert(p.index==50&&p.top==40);
 p.move(100);assert(p.index==50&&p.top==40);
 p.move(-100);assert(p.index==0&&p.top==0);
 p.reset(51,28);assert(p.index==28&&p.top==18);
 assert(p.row(rowTop)==18&&p.row(rowTop+10*rowHeight)==28);
 assert(p.row(rowTop-1)==-1&&p.row(rowTop+visibleRows*rowHeight)==-1);
 p.reset(2,1);assert(p.index==1&&p.top==0&&p.row(rowTop+2*rowHeight)==-1);
 p.reset(51,10);p.wheel(-120);assert(p.index==11);
 p.wheel(120);assert(p.index==10);
 p.wheel(-30);p.wheel(-30);p.wheel(-30);assert(p.index==10);
 p.wheel(-30);assert(p.index==11);
 p.wheel(-240);assert(p.index==13);
 p.wheel(60);p.wheel(-60);assert(p.index==13);
 p.reset(51,3);p.wheel(60);p.reset(51,3);p.wheel(60);assert(p.index==3);
 p.reset(0,0);p.move(1);assert(p.index==0&&p.top==0&&p.row(rowTop)==-1);
}
