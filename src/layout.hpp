#include "wordmark.hpp"
constexpr int W=536,H=516;
constexpr unsigned bg=0x101421,white=0xf6f6ff,muted=0xa9b1cb,pink=0xff71ac,mint=0x64eed7,ink=0x102640,paper=0xfff6de,maPaper=0xe8e8e7,ma250Paper=0x000d4e;
static unsigned previewPaper(int style){return style_profile::white_ink(style)?ma250Paper:style?maPaper:paper;}
static unsigned previewInk(int style,int mode){
 int resolved=vanity_tint::resolve(mode,style);
 return resolved==vanity_tint::white||(resolved==vanity_tint::original&&style_profile::white_ink(style))?0xf6f6ff:ink;
}
static int editX(int style){return style_profile::right_text(style)?130:79;}
static int editWidth(int style){return style_profile::right_text(style)?327:378;}
static void drawPanel(Canvas& c,const char* stock,int count,int hover,bool invalid,int style,int tint){
 c.box(0,0,W,H,18,0x3e455f);
 c.box(1,1,W-2,H-2,17,bg);
 // Embedded brand wordmark; no extra files or I/O and only painted with F8.
 BITMAPINFO logoInfo{};
 logoInfo.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 logoInfo.bmiHeader.biWidth=wordmarkWidth;
 logoInfo.bmiHeader.biHeight=-wordmarkHeight;
 logoInfo.bmiHeader.biPlanes=1;
 logoInfo.bmiHeader.biBitCount=24;
 logoInfo.bmiHeader.biCompression=BI_RGB;
 StretchDIBits(c.dc,26,8,wordmarkWidth,wordmarkHeight,0,0,wordmarkWidth,wordmarkHeight,wordmarkBgr,&logoInfo,DIB_RGB_COLORS,SRCCOPY);
 c.box(470,19,42,34,9,hover==3?0x613447:0x22293c);
 c.text(470,19,42,32,"x",19,white,1,1);
 c.box(24,68,488,1,0,0x30374d);
 c.text(28,77,360,26,stock,15,muted,1);
 char counter[32];snprintf(counter,sizeof counter,"%d / 8",count);
 c.text(418,77,88,26,counter,15,count>8?pink:mint,1,2);
 c.box(60,116,416,208,18,0x070b15);
 if(style&&vanity_style::available(style)){
  vanity_style::preview(c.dc,60,108,416,208,style);
 }else{
  c.box(60,108,416,208,18,0xb8c9c6);
  c.box(63,111,410,202,16,previewPaper(style));
  c.box(69,117,398,190,12,ink);
  c.box(71,119,394,186,10,previewPaper(style));
  for(int x=92;x<460;x+=340){
   c.box(x,132,13,8,4,ink);c.box(x,289,13,8,4,ink);
  }
  c.box(150,140,52,3,1,0xf59270);c.box(334,140,52,3,1,0xf59270);
  c.text(184,125,168,36,style?style_profile::state(style):"Leonida",26,style?0x17468b:0xc34b54,2,1);
  c.text(117,276,302,26,style?"ARTWORK UNAVAILABLE":"S U N S H I N E   S T A T E",13,style?0x17468b:0x14766f,1,1);
 }
 // Keep the familiar three controls; the last two now open a state
 // and design dropdown rather than being hardwired to Massachusetts.
 c.box(24,330,140,42,9,!style?mint:hover==4?0x353e57:0x22293c);
 c.text(24,330,140,42,"Original (game)",16,!style?0x092d32:white,1,1);
 c.box(172,330,166,42,9,hover==5?0x353e57:0x22293c);
 int styles=style_profile::count_styles(style,vanity_style::available);
 if(styles>1){
  char label[32];snprintf(label,sizeof label,"(%d STYLES)",styles);
  c.text(179,331,142,22,style_profile::state(style),15,white,1,1);
  c.text(179,352,142,17,label,11,mint,1,1);
 }else c.text(179,330,142,42,style_profile::state(style),15,white,1,1);
 c.text(319,330,15,42,"v",14,muted,1,1);
 c.box(346,330,166,42,9,hover==9?0x353e57:0x22293c);
 c.text(353,330,142,42,style_profile::design(style),15,white,1,1);
 c.text(491,330,15,42,"v",14,muted,1,1);
 c.text(12,385,512,22,invalid?"Use 1-8 letters or digits, with spaces inside only.":style&&!vanity_style::available(style)?"Artwork missing. Check VanIty/Plates.":"Type directly on the plate. Spaces are optional.",16,invalid?pink:white,1,1);
 if(style){
  c.box(30,410,18,18,4,hover==6?0x51647c:0x444e66);
  c.box(32,412,14,14,3,tint?mint:0x101421);
  if(tint)c.text(31,409,16,20,"x",14,0x092d32,1,1);
  c.text(54,406,136,26,"Override color",14,white,1);
  const int cx[]={190,298,406},cw[]={100,100,106},cid[]={7,8,10},cm[]={vanity_tint::automatic,vanity_tint::dark,vanity_tint::white};
  const char* cl[]={"Auto","Dark","White"};
  for(int i=0;i<3;i++){
   bool on=tint==cm[i];
   c.box(cx[i],407,cw[i],25,6,on?mint:hover==cid[i]?0x353e57:0x22293c);
   c.text(cx[i],406,cw[i],26,cl[i],14,on?0x092d32:white,1,1);
  }
 }else c.text(12,408,512,21,"If saving fails, try a space.",14,muted,0,1);
 c.box(24,441,163,52,12,hover==1?0x353e57:0x22293c);
 c.text(24,441,163,52,"Cancel   [Esc]",16,white,1,1);
 c.box(199,441,313,52,12,hover==2?0xa1ffed:mint);
 c.text(199,441,313,52,"Apply and save   [Enter]",17,0x092d32,1,1);
 c.text(12,495,512,18,"Home: State   |   End: Design   |   Arrows / Enter",13,muted,0,1);
}
