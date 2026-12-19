constexpr int W=536,H=432;
constexpr unsigned bg=0x101421,white=0xf6f6ff,muted=0xa9b1cb,pink=0xff71ac,mint=0x64eed7,ink=0x102640,paper=0xfff6de;
static void drawPanel(Canvas& c,const char* stock,int count,int hover,bool invalid){
 c.box(0,0,W,H,18,0x3e455f);
 c.box(1,1,W-2,H-2,17,bg);
 c.text(26,5,34,46,"V",33,mint,2);
 c.text(48,5,48,46,"an",33,white,2);c.text(87,5,18,46,"I",33,pink,2);c.text(97,5,40,46,"ty",33,white,2);
 c.text(26,43,102,18,"by Proper",13,muted,1,1);
 c.text(156,24,200,24,"PLATE EDITOR",13,muted,1);
 c.box(470,19,42,34,9,hover==3?0x613447:0x22293c);
 c.text(470,19,42,32,"x",19,white,1,1);
 c.box(24,68,488,1,0,0x30374d);
 c.text(28,77,360,26,stock,15,muted,1);
 char counter[32];snprintf(counter,sizeof counter,"%d / 8",count);
 c.text(418,77,88,26,counter,15,count>8?pink:mint,1,2);
 c.box(60,116,416,166,20,0x070b15);
 c.box(60,110,416,166,18,0xb8c9c6);
 c.box(63,113,410,160,16,paper);
 c.box(69,119,398,148,12,ink);
 c.box(71,121,394,144,10,paper);
 for(int x=92;x<460;x+=340){
  c.box(x,132,13,8,4,ink);c.box(x,247,13,8,4,ink);
 }
 c.box(150,140,52,3,1,0xf59270);c.box(334,140,52,3,1,0xf59270);
 c.text(203,122,130,36,"Leonida",26,0xc34b54,2,1);
 c.text(117,235,302,26,"S U N S H I N E   S T A T E",13,0x14766f,1,1);
 c.text(12,290,512,22,invalid?"Use 1-8 letters or digits, with spaces inside only.":"Type directly on the plate. Spaces are optional.",16,invalid?pink:white,1,1);
 c.text(12,314,512,21,"If saving fails, try a space.",14,muted,0,1);
 c.box(24,355,163,52,12,hover==1?0x353e57:0x22293c);
 c.text(24,355,163,52,"Cancel   [Esc]",16,white,1,1);
 c.box(199,355,313,52,12,hover==2?0xa1ffed:mint);
 c.text(199,355,313,52,"Apply and save   [Enter]",17,0x092d32,1,1);
}
