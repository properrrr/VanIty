#pragma once
namespace vanity_picker {
// Local editor state only. No gameplay input or per-frame work.
constexpr int visibleRows=11;
constexpr int rowTop=92,rowHeight=31;
struct List {
 int count=0,index=0,top=0,wheelRemainder=0;
 void reset(int size,int selected){count=size;index=0;top=0;wheelRemainder=0;select(selected);}
 void select(int i){
  if(count<=0){index=top=0;return;}
  index=i<0?0:i>=count?count-1:i;
  if(index<top)top=index;
  if(index>=top+visibleRows)top=index-visibleRows+1;
  int maxTop=count>visibleRows?count-visibleRows:0;
  if(top>maxTop)top=maxTop;
  if(top<0)top=0;
 }
 void move(int delta){select(index+delta);}
 // A standard Windows wheel notch is 120 units. Accumulate partial
 // high-resolution wheel messages; move exactly one option per notch.
 void wheel(int delta){
  wheelRemainder+=delta;
  int steps=wheelRemainder/120;
  wheelRemainder%=120;
  if(steps)move(-steps);
 }
 int row(int y)const{
  if(y<rowTop||y>=rowTop+visibleRows*rowHeight)return -1;
  int i=top+(y-rowTop)/rowHeight;
  return i<count?i:-1;
 }
};
}
