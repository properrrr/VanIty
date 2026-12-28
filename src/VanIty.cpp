#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "bridge.hpp"
#include "controls.hpp"
#include "focus_policy.hpp"
#include "picker.hpp"
using namespace v59;
using U=unsigned long long;
struct Car{U a,b;bool operator==(Car x)const{return a==x.a&&b==x.b;}bool valid()const{return a||b;}};
static const Host* h;
static Token token;
static HMODULE self;
static wchar_t ini[MAX_PATH];
static U base;
static bool failed;
static volatile LONG state; // idle, editing, submitted, cancelled
static volatile LONG cancelEditor; // request from the VISE tick or shutdown
static bool submitted; // editor-thread only
static char input[16],title[120],original[10],key[64];
static Car selected,last;
static U selectedModel,checkAt;
static HWND game;
static wchar_t logfile[MAX_PATH];
static void trace(const char* text){
 HANDLE f=CreateFileW(logfile,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE)return;
 char buf[360];DWORD bytes=0;
 int n=snprintf(buf,sizeof buf,"%llu  %.300s\r\n",GetTickCount64(),text);
 if(n>0&&n<(int)sizeof buf)WriteFile(f,buf,n,&bytes,NULL);
 CloseHandle(f);
}
static void logmsg(const char* s){trace(s);if(h&&h->log)h->log(h->ctx,2,{s,strlen(s)});}
static bool interactive;
static int editorStyle;  // UI thread owns this while the editor is open.
static int editorTint;
#include "style_profile.hpp"
#include "tint_policy.hpp"
#include "position.hpp"
static unsigned inputSpaces;
static unsigned saved_spaces(const wchar_t* k){
 unsigned n=GetPrivateProfileIntW(L"LeadingSpaces",k,0,ini);return n<=7?n:0;
}
#include "runtime_style.hpp"
#include "parked_restore.hpp"
static bool parkedDirty=true,parkedDisabled=false;
static int saved_style(const wchar_t* k){
 wchar_t value[32]{};GetPrivateProfileStringW(L"Styles",k,L"",value,32,ini);
 return style_profile::parse(value);
}
static bool persist_style(const wchar_t* k,int style){
 if(!WritePrivateProfileStringW(L"Styles",k,style_profile::value(style),ini))return false;
 return saved_style(k)==style;
}
static int saved_tint(const wchar_t* k){
 wchar_t value[16]{};GetPrivateProfileStringW(L"Lettering",k,L"",value,16,ini);
 return vanity_tint::parse(value);
}
static bool persist_tint(const wchar_t* k,int mode){
 if(!WritePrivateProfileStringW(L"Lettering",k,vanity_tint::value(mode),ini))return false;
 return saved_tint(k)==mode;
}
static volatile LONG notice;
static COLORREF rgb(unsigned x){return RGB(x>>16,(x>>8)&255,x&255);}
static HFONT font(int size,int style){return CreateFontA(-size,0,0,0,style==2?900:style?650:400,style==2,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,style==2?"Arial":"Segoe UI");}
struct Canvas{
 HDC dc;
 void box(int x,int y,int dx,int dy,int r,unsigned color){
 HBRUSH b=CreateSolidBrush(rgb(color));auto ob=SelectObject(dc,b);auto op=SelectObject(dc,GetStockObject(NULL_PEN));
 RoundRect(dc,x,y,x+dx+1,y+dy+1,2*r+1,2*r+1);SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(b);}
 void text(int x,int y,int dx,int dy,const char*s,int size,unsigned color,int style=0,int align=0){
 RECT rc{x,y,x+dx,y+dy};auto f=font(size,style);auto old=SelectObject(dc,f);SetTextColor(dc,rgb(color));SetBkMode(dc,TRANSPARENT);
 DrawTextA(dc,s,-1,&rc,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|(align==1?DT_CENTER:align==2?DT_RIGHT:DT_LEFT));
 SelectObject(dc,old);DeleteObject(f);}
};
#include "layout.hpp"
static void centerWindow(HWND w,HWND anchor,int width,int height){
 RECT r{};GetWindowRect(anchor,&r);MONITORINFO mi{};mi.cbSize=sizeof mi;
 GetMonitorInfoW(MonitorFromWindow(anchor,MONITOR_DEFAULTTONEAREST),&mi);
 int x=(r.left+r.right-width)/2,y=(r.top+r.bottom-height)/2;
 if(x+width>mi.rcWork.right)x=mi.rcWork.right-width;if(x<mi.rcWork.left)x=mi.rcWork.left;
 if(y+height>mi.rcWork.bottom)y=mi.rcWork.bottom-height;if(y<mi.rcWork.top)y=mi.rcWork.top;
 SetWindowPos(w,HWND_TOPMOST,x,y,width,height,SWP_NOACTIVATE);
 auto region=CreateRoundRectRgn(0,0,width+1,height+1,36,36);if(!SetWindowRgn(w,region,FALSE))DeleteObject(region);
}
static LRESULT CALLBACK toastProc(HWND w,UINT m,WPARAM a,LPARAM b){
 if(m==WM_PAINT){PAINTSTRUCT ps{};Canvas c{BeginPaint(w,&ps)};
 const char* s=(const char*)GetWindowLongPtrA(w,GWLP_USERDATA);if(!s)s="";
 bool ok=!strncmp(s,"Plate saved.",12)||!strncmp(s,"Saved with",10)||!strncmp(s,"Original plate restored",23);
 c.box(0,0,W,136,18,bg);c.box(16,21,4,94,2,ok?mint:pink);
 c.text(36,13,466,32,ok?"VanIty   /   SAVED":"VanIty   /   NOTICE",18,ok?mint:pink,1);
 RECT r{36,50,508,128};HFONT f=font(16,0);auto old=SelectObject(c.dc,f);SetTextColor(c.dc,rgb(white));
 DrawTextA(c.dc,s,-1,&r,DT_WORDBREAK|DT_NOPREFIX);SelectObject(c.dc,old);DeleteObject(f);EndPaint(w,&ps);return 0;}
 if(m==WM_TIMER||m==WM_LBUTTONDOWN){DestroyWindow(w);return 0;}
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcA(w,m,a,b);
}
static DWORD WINAPI explain(void* p){
 WNDCLASSA wc{};wc.hInstance=self;wc.lpfnWndProc=toastProc;wc.lpszClassName="VanIty.Toast03";wc.hCursor=LoadCursorA(NULL,IDC_ARROW);
 RegisterClassA(&wc);HWND active=GetForegroundWindow();
 HWND w=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,"VanIty",WS_POPUP,0,0,W,136,NULL,NULL,self,NULL);
 if(w){SetWindowLongPtrA(w,GWLP_USERDATA,(LONG_PTR)p);centerWindow(w,active,W,136);
 if(SetTimer(w,1,3400,NULL)){ShowWindow(w,SW_SHOWNOACTIVATE);MSG msg;while(GetMessageA(&msg,NULL,0,0)>0)DispatchMessageA(&msg);}
 else DestroyWindow(w);}
 UnregisterClassA(wc.lpszClassName,self);InterlockedExchange(&notice,0);return 0;
}
static void report(const char* s){
 logmsg(s);
 DWORD foregroundPid=0;GetWindowThreadProcessId(GetForegroundWindow(),&foregroundPid);
 if(interactive&&foregroundPid==GetCurrentProcessId()&&!InterlockedCompareExchange(&notice,1,0)){
 HANDLE thread=CreateThread(NULL,0,explain,(void*)s,0,NULL);
 if(thread)CloseHandle(thread);else InterlockedExchange(&notice,0);
 }
}
static Car call(U hash, Car c={},unsigned count=0,U third=0){
 Native n{};n.arg_count=count;n.args[0]=c.a;n.args[1]=c.b;n.args[2]=third;
 int rc=invoke(h,hash,n);if(rc){if(interactive){char msg[128];snprintf(msg,sizeof msg,"Native %016llX failed (%d)",hash,rc);trace(msg);}return {};}
 return {n.returns[0],n.returns[1]};
}
static Car current(Car& p,bool& onFoot){
 onFoot=false;p=call(0x6471F11FF69D8A77ULL);if(!p.valid())return {};
 Native n{};n.arg_count=3;n.args[0]=p.a;n.args[1]=p.b;
 if(invoke(h,0xE5D157829F6B52FEULL,n)!=0)return {};
 Car c{n.returns[0],n.returns[1]};
 if(!c.valid()){onFoot=true;return {};}
 if(!(call(0x8F49AC9944BF22DDULL,c,3,0xffffffffu)==p)){
  // Some game states still report a just-used vehicle. Distinguish
  // a pedestrian from a passenger without assuming a failed native
  // means "on foot". The verified ABI is handle + three bool cells.
  Native seat{};seat.arg_count=5;seat.args[0]=p.a;seat.args[1]=p.b;
  onFoot=invoke(h,0xE2DA35F466854298ULL,seat)==0&&seat.return_count>=1&&seat.returns[0]==0;
  return {};
 }
 return c;
}
static bool region(U p,U n,DWORD flags){
 MEMORY_BASIC_INFORMATION m{};
 return p>=65536&&p+n>p&&VirtualQuery((void*)p,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&PAGE_GUARD)&&(m.Protect&flags)&&p+n<=(U)m.BaseAddress+m.RegionSize;
}
static bool ready(){
 Image im{};im.size=sizeof im;
 int rc=h->target_image(h->ctx,&im);
 if(interactive){char msg[150];snprintf(msg,sizeof msg,"target status %d size %llx timestamp %x",rc,im.image_size,im.coff_timestamp);trace(msg);}
 if(rc||!im.base_address)return false;
 if(im.image_size!=0xb06d000||im.coff_timestamp!=0x6af783d4){
 failed=true;report("VanIty: unsupported game image");return false;}
 U offsets[]={0xd35050,0x4ec8c40,0x37d880,0x12941f0,0x38a34c0,0x3d3b2b0,0x4e68150};
 for(U off:offsets)if(!region(im.base_address+off,1,0xf0))return false;
 base=im.base_address;return true;
}
static bool valid(char*s){
 size_t n=strlen(s);if(!n||n>8||*s==' '||s[n-1]==' ')return false;
 for(;*s;s++){if(*s>='a'&&*s<='z')*s-=32;
 if(*s!=' '&&!(*s>='A'&&*s<='Z')&&!(*s>='0'&&*s<='9'))return false;}
 return true;
}
static void padded(const char*s,char out[9]){
 size_t n=strlen(s);memset(out,' ',8);memcpy(out+(8-n)/2,s,n);out[8]=0;
}
static bool matches(const char* actual,const char* requested){
 if(!strcmp(actual,requested))return true;
 if(strchr(requested,' '))return false;
 while(*actual){if(*actual!=' '&&*actual!=*requested++)return false;actual++;}
 return !*requested;
}
static bool decode(U data,char*out){
 const char* p=((const char*(*)(U))(base+0x12941f0))(data);
 if(!region((U)p,8,0xee))return false;
 int i=0,j=0;while(i<8&&p[i]==' ')i++;
 while(i<8&&p[i])out[j++]=p[i++];
 while(j&&out[j-1]==' ')j--;
 out[j]=0;return valid(out);
}
// VISE scarlett_runtime.cpp plate API for Scarlett 1.0.2.1 only.
static bool plate(Car c,char*out,const char* desired=nullptr,bool parked=false,const char* expected=nullptr){
 __try{
 alignas(16) Car copy=c;
 U v=((U(*)(Car*))(base+0xd35050))(&copy);
 if(!region(v+0x9c,4,0xee)){if(interactive)trace("Vehicle unavailable");return false;}
 unsigned id=*(unsigned*)(v+0x9c);if(!id){if(interactive)trace("No ECS ID");return false;}
 U visual=((U(*)(unsigned))(base+0x4ec8c40))(id);
 if(!region(visual+8,8,0xee)){if(interactive)trace("No visual component");return false;}
 U owner=*(U*)(visual+8);if(!owner){if(interactive)trace("No plate owner");return false;}
 U data=((U(*)(U))(base+0x37d880))(owner);
 if(!region(data,0x90,0xee)){if(interactive)trace("Plate data unavailable");return false;}
 if(parked&&!vanity_style::plate_signature(data))return false;
 if(!decode(data,out)){if(interactive)trace("Could not decode existing text");return false;}
 if(expected&&strcmp(out,expected))return false;
 if(!desired)return true;
 if(position::placeholder(desired))return false;
 if(!strcmp(out,desired))return true;
 if(!region(data,0x90,0xcc))return false;
 char centered[9];padded(desired,centered);
 for(int attempt=0;attempt<2;attempt++){
 ((int(*)(U,const char*,int,int))(base+0x38a34c0))(data,attempt?centered:desired,0,8);
 ((void(*)(U,U))(base+0x3d3b2b0))(owner,data);
 if(decode(data,out)&&matches(out,desired))break;
 if(attempt||strlen(desired)==8)return false;
 trace("Retry with centered eight-character field");
 }
 const char* raw=((const char*(*)(U))(base+0x12941f0))(data);
 char mirror[8];if(!region((U)raw,8,0xee))return false;memcpy(mirror,raw,8);
 U mod=((U(*)(unsigned))(base+0x4e68150))(id);
 if(region(mod+0x508,9,0xcc)){memcpy((void*)(mod+0x508),mirror,8);*(unsigned char*)(mod+0x510)|=1;}
 return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){if(parked){parkedDisabled=true;trace("Parked restore access fault; background restore disabled for this session.");}else{failed=true;report("VanIty: plate access fault, disabled until restart");}return false;}
}
static HWND field;
static HBRUSH paperBrush;
static int hover;
static bool invalid;
static char stock[64];
// Use our own list inside the editor: the game can confine the mouse,
// but keyboard messages still go to the foreground editor. No cursor hook.
static vanity_picker::List picker;
static int pickerMode; // 0 editor, 1 state, 2 design
static int pickerOptions[style_profile::maxStyles+1],pickerStyleCounts[style_profile::maxStyles+1];
static const char* pickerLabel(int style){
 return pickerMode==1?(style?style_profile::state(style):"Original (game)"):style_profile::design(style);
}
static void refresh_style(HWND w,int next){
 if(next!=editorStyle){editorStyle=next;editorTint=next?vanity_tint::automatic:vanity_tint::original;}
 DeleteObject(paperBrush);paperBrush=CreateSolidBrush(rgb(previewPaper(editorStyle)));
 SetWindowPos(field,nullptr,editX(editorStyle),177,editWidth(editorStyle),78,SWP_NOZORDER|SWP_NOACTIVATE);
 InvalidateRect(w,NULL,FALSE);InvalidateRect(field,NULL,TRUE);
 SetFocus(field);
}
static void close_picker(HWND w,bool accept){
 if(!pickerMode)return;
 int next=editorStyle;
 if(accept&&picker.count){
  int candidate=pickerOptions[picker.index];
  if(!candidate||vanity_style::available(candidate)){
   // Choosing an already-selected state must not reset its design.
   if(pickerMode!=1||!candidate||!editorStyle||strcmp(style_profile::state(candidate),style_profile::state(editorStyle)))next=candidate;
  }
 }
 pickerMode=0;hover=0;
 if(InterlockedCompareExchange(&cancelEditor,0,0)||!IsWindow(w))return;
 ShowWindow(field,SW_SHOW);refresh_style(w,next);
}
static void open_picker(HWND w,bool byState){
 if(!byState&&!editorStyle)byState=true;
 pickerMode=byState?1:2;
 int n=0;
 if(byState)pickerOptions[n++]=0;
 for(int i=1;i<=style_profile::count;i++){
  if(!vanity_style::available(i))continue;
  if(!byState&&strcmp(style_profile::state(i),style_profile::state(editorStyle)))continue;
  bool dup=false;
  if(byState)for(int j=1;j<n;j++)if(!strcmp(style_profile::state(pickerOptions[j]),style_profile::state(i)))dup=true;
  if(!dup)pickerOptions[n++]=i;
 }
 int first=byState?1:0;
 for(int i=first+1;i<n;i++){
  int e=pickerOptions[i],j=i;
  while(j>first&&strcmp(pickerLabel(pickerOptions[j-1]),pickerLabel(e))>0){pickerOptions[j]=pickerOptions[j-1];--j;}
  pickerOptions[j]=e;
 }
 int selected=0;
 for(int i=0;i<n;i++){
  int e=pickerOptions[i];
  if(e==editorStyle||(byState&&e&&editorStyle&&!strcmp(style_profile::state(e),style_profile::state(editorStyle))))selected=i;
 }
 for(int i=0;i<n;i++)pickerStyleCounts[i]=byState?style_profile::count_styles(pickerOptions[i],vanity_style::available):0;
 picker.reset(n,selected);
 ShowWindow(field,SW_HIDE);SetFocus(w);InvalidateRect(w,NULL,FALSE);
}
static void draw_picker(Canvas& c){
 c.box(0,0,W,H,18,0x3e455f);c.box(1,1,W-2,H-2,17,bg);
 c.text(28,18,W-56,34,pickerMode==1?"Choose state":"Choose design",24,white,1);
 c.text(28,54,W-56,26,"Up / Down   |   Page Up / Down   |   Enter to select",14,muted);
 c.box(24,84,W-48,1,0,0x30374d);
 if(!picker.count)c.text(24,92,W-48,50,"No installed designs",16,muted,0,1);
 for(int row=0;row<vanity_picker::visibleRows&&row+picker.top<picker.count;row++){
  int i=picker.top+row,y=vanity_picker::rowTop+row*vanity_picker::rowHeight;
  bool active=i==picker.index;
  c.box(24,y,W-48,28,6,active?mint:0x22293c);
  c.text(36,y,pickerStyleCounts[i]>1?W-200:W-72,28,pickerLabel(pickerOptions[i]),16,active?0x092d32:white,active?1:0);
  if(pickerStyleCounts[i]>1){
   char label[32];snprintf(label,sizeof label,"(%d STYLES)",pickerStyleCounts[i]);
   c.text(W-170,y,134,28,label,13,active?0x092d32:mint,1,2);
  }
 }
 char status[64];snprintf(status,sizeof status,"%d / %d",picker.count?picker.index+1:0,picker.count);
 c.text(28,441,150,28,status,15,muted);
 c.text(178,441,W-206,28,"Mouse wheel: one row",14,muted,0,2);
 c.box(24,475,W-48,27,7,0x22293c);c.text(24,475,W-48,27,"Esc: back to plate    |    Home: state    |    End: design",14,white,1,1);
}
static int hit(LPARAM pt){
 int x=(short)LOWORD(pt),y=(short)HIWORD(pt);
 if(y>=19&&y<53&&x>=470&&x<512)return 3;
 if(y>=330&&y<372){if(x>=24&&x<164)return 4;if(x>=172&&x<338)return 5;if(x>=346&&x<512)return 9;}
 if(editorStyle&&y>=407&&y<432){
  if(x>=28&&x<186)return 6;
  if(x>=190&&x<290)return 7;
  if(x>=298&&x<398)return 8;
  if(x>=406&&x<512)return 10;
 }
 if(y>=441&&y<493){if(x>=24&&x<187)return 1;if(x>=199&&x<512)return 2;}
 return 0;
}
static LRESULT CALLBACK windowProc(HWND w,UINT m,WPARAM a,LPARAM b){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
 PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);auto mem=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,W,H);auto old=SelectObject(mem,bmp);
 Canvas c{mem};if(pickerMode)draw_picker(c);else drawPanel(c,stock,field?GetWindowTextLengthA(field):0,hover,invalid,editorStyle,editorTint);
 BitBlt(dc,0,0,W,H,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);EndPaint(w,&ps);return 0;}
 if(m==WM_CTLCOLOREDIT){SetBkColor((HDC)a,rgb(previewPaper(editorStyle)));SetTextColor((HDC)a,rgb(previewInk(editorStyle,editorTint)));return (LRESULT)paperBrush;}
 if(pickerMode&&m==WM_MOUSEWHEEL){int before=picker.index;picker.wheel((short)HIWORD(a));if(before!=picker.index)InvalidateRect(w,NULL,FALSE);return 0;}
 if(pickerMode&&m==WM_LBUTTONDOWN){
  int x=(short)LOWORD(b),y=(short)HIWORD(b);int row=picker.row(y);
  if(x>=24&&x<W-24&&row>=0){picker.select(row);close_picker(w,true);}
  else if(y>=475&&y<502)close_picker(w,false);
  return 0;
 }
 if(pickerMode&&(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE))return 0;
 if(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE){
 int next=m==WM_MOUSELEAVE?0:hit(b);
 if(next!=hover){hover=next;InvalidateRect(w,NULL,FALSE);}
 if(m==WM_MOUSEMOVE){TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,w,0};TrackMouseEvent(&t);SetCursor(LoadCursorA(NULL,hover?IDC_HAND:IDC_ARROW));}return 0;}
 if(m==WM_LBUTTONDOWN){
 int id=hit(b);
 if((id==6||id==7||id==8||id==10)&&editorStyle){
  editorTint=id==6?(editorTint?vanity_tint::original:vanity_tint::automatic):id==7?vanity_tint::automatic:id==8?vanity_tint::dark:vanity_tint::white;InvalidateRect(w,NULL,FALSE);InvalidateRect(field,NULL,TRUE);
  SetFocus(field);return 0;
 }
 if(id==4||id==5||id==9){
  if(id==4)refresh_style(w,style_profile::game);
  else open_picker(w,id==5||!editorStyle);
  return 0;
 }
 if(id)return SendMessageA(w,WM_COMMAND,id==2?IDOK:IDCANCEL,0);
 if(HIWORD(b)<68){ReleaseCapture();return SendMessageA(w,WM_NCLBUTTONDOWN,HTCAPTION,0);}
 SetFocus(field);return 0;}
 if(m==WM_COMMAND&&HIWORD(a)==EN_CHANGE){invalid=false;InvalidateRect(w,NULL,FALSE);return 0;}
 if(m==WM_TIMER&&a==1){
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 if(InterlockedCompareExchange(&cancelEditor,0,0)||pid!=GetCurrentProcessId())SendMessageA(w,WM_CLOSE,0,0);
 return 0;}
 if(m==WM_COMMAND&&LOWORD(a)==IDOK){
 // Establish consent while the editor is still focused. Closing a topmost
 // tool window can briefly transfer foreground to the Windows shell.
 if(!vanity_focus::accept_apply(InterlockedCompareExchange(&cancelEditor,0,0)!=0,GetForegroundWindow()==w)){
  trace("Editor apply rejected: no editor focus before submission");SendMessageA(w,WM_CLOSE,0,0);return 0;}

 GetWindowTextA(field,input,sizeof input);
 if(!position::split(input,inputSpaces)||!valid(input)||position::placeholder(input)||(inputSpaces&&!editorStyle)){invalid=true;InvalidateRect(w,NULL,FALSE);SetFocus(field);return 0;}
 trace("Editor apply explicitly confirmed while focused");submitted=true;DestroyWindow(w);return 0;}
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(a)==IDCANCEL)){submitted=false;input[0]=0;DestroyWindow(w);return 0;}
 if(m==WM_DESTROY){KillTimer(w,1);PostQuitMessage(0);return 0;}
 return DefWindowProcA(w,m,a,b);
}
static DWORD WINAPI editor(void*){
 WNDCLASSA wc{};wc.hInstance=self;wc.lpfnWndProc=windowProc;wc.lpszClassName="VanIty.Editor03";wc.hCursor=LoadCursorA(NULL,IDC_ARROW);
 RegisterClassA(&wc);hover=0;pickerMode=0;invalid=false;submitted=false;field=NULL;snprintf(stock,sizeof stock,"Original plate    %s",original);
 HWND w=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,wc.lpszClassName,title,WS_POPUP|WS_CLIPCHILDREN,0,0,W,H,NULL,NULL,self,NULL);
 if(!w){trace("CreateWindow failed");UnregisterClassA(wc.lpszClassName,self);InterlockedExchange(&state,3);return 0;}
 centerWindow(w,game,W,H);paperBrush=CreateSolidBrush(rgb(previewPaper(editorStyle)));
 HFONT f=CreateFontA(-65,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,FIXED_PITCH,"Consolas");
 field=CreateWindowExA(0,"EDIT",input,WS_VISIBLE|WS_CHILD|ES_CENTER|ES_UPPERCASE|ES_AUTOHSCROLL,editX(editorStyle),177,editWidth(editorStyle),78,w,(HMENU)10,self,NULL);
 if(!field||!SetTimer(w,1,100,NULL)||InterlockedCompareExchange(&cancelEditor,0,0)){input[0]=0;DestroyWindow(w);}
 else{
 SendMessageA(field,WM_SETFONT,(WPARAM)f,TRUE);SendMessageA(field,EM_SETLIMITTEXT,8,0);
 trace("Borderless editor opened");ShowWindow(w,SW_SHOW);SetForegroundWindow(w);SetFocus(field);SendMessageA(field,EM_SETSEL,0,-1);
 MSG msg;int messageResult;
 while((messageResult=GetMessageA(&msg,NULL,0,0))>0){
 if(msg.message==WM_KEYDOWN){
  WPARAM key=msg.wParam;
  bool repeat=(msg.lParam&(1L<<30))!=0;
  if(key==VK_HOME||key==VK_END){
   bool byState=key==VK_HOME||!editorStyle;
   int desired=byState?1:2;
   if(!repeat&&pickerMode!=desired)open_picker(w,byState);
   continue;
  }
  if(pickerMode){
   switch(key){
    case VK_ESCAPE: if(!repeat)close_picker(w,false);break;
    case VK_RETURN: if(!repeat)close_picker(w,true);break;
    case VK_UP: picker.move(-1);break;
    case VK_DOWN: picker.move(1);break;
    case VK_PRIOR: picker.move(-vanity_picker::visibleRows);break;
    case VK_NEXT: picker.move(vanity_picker::visibleRows);break;
    default: break;
   }
   InvalidateRect(w,NULL,FALSE);continue;
  }
  if(key==VK_ESCAPE||key==VK_RETURN){
   if(!repeat)SendMessageA(w,WM_COMMAND,key==VK_RETURN?IDOK:IDCANCEL,0);
   continue;
  }
 }
 if(pickerMode&&msg.message==WM_CHAR)continue;
 TranslateMessage(&msg);DispatchMessageA(&msg);}
 if(messageResult<0){submitted=false;if(IsWindow(w))DestroyWindow(w);}
 }
 DeleteObject(paperBrush);DeleteObject(f);UnregisterClassA(wc.lpszClassName,self);
 // Never steal foreground from another application after an Alt+Tab.
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 if(pid==GetCurrentProcessId()&&IsWindow(game))SetForegroundWindow(game);
 const bool commit=submitted&&!InterlockedCompareExchange(&cancelEditor,0,0);
 InterlockedExchange(&state,commit?2:3);return 0;
}
static char entries[32768];
static void identify(U model,const char* currentText){
 char prefix[24];snprintf(prefix,sizeof prefix,"%016llX_",model);
 strcpy(original,currentText);
 static wchar_t wide[32768];
 DWORD count=GetPrivateProfileSectionW(L"Plates",wide,32768,ini);
 if(!count||count>=32766)return;
  wide[count]=wide[count+1]=0;count=WideCharToMultiByte(CP_UTF8,0,wide,count+2,entries,sizeof entries,NULL,NULL);
 if(!count||count>=sizeof entries-2)return;
 char candidate[10]={};unsigned hits=0;
 for(char* row=entries;*row;row+=strlen(row)+1){
 if(strncmp(row,prefix,17))continue;
 const char* start=row+17;const char* eq=strchr(start,'=');
 if(!eq||eq-start>8||eq==start)continue;
 char stock[10]={};memcpy(stock,start,eq-start);
 if(!valid(stock)||position::placeholder(stock))continue;
 if(!strcmp(stock,currentText))return;
 if(!strcmp(eq+1,currentText)){strcpy(candidate,stock);hits++;}
 }
 if(hits==1)strcpy(original,candidate);
}
// VISE GTA VI 1.0.2.1 native documentation confirms these ABIs:
 // PLAYER::GET_PLAYERS_LAST_VEHICLE () -> 16-byte vehicle handle;
 // PED::GET_PED_NEARBY_VEHICLES (16-byte ped, pointer-to-managed-array) -> void.
 // Do NOT use GET_CLOSEST_VEHICLE, which has faulted during game loading.
 static parked_restore::Index parkedProfiles;
 static parked_restore::Schedule parkedSchedule;
 static Car parkedCandidates[parked_restore::maxNearby+1]{};
 static Car parkedPlayer{};
 static U parkedReadyAt=0;
 static bool nearbyUnavailable=false,lastUnavailable=false,parkedEnabled=true;
 static bool query_native(U hash,Car c,unsigned args,unsigned returns,Native& n,U extra=0){
  n={};n.arg_count=args;n.args[0]=c.a;n.args[1]=c.b;n.args[2]=extra;
  return invoke(h,hash,n)==0&&n.return_count>=returns;
 }
 static bool present(Car c){
  Native n{};return c.valid()&&query_native(0xD1F0E9882BD42914ULL,c,2,1,n)&&n.returns[0]!=0;
 }
 static bool load_parked_profiles(){
  parkedProfiles.reset();parkedDirty=false;
  parkedSchedule.discard();parkedSchedule.next=0;
  parkedEnabled=GetPrivateProfileIntW(L"Options",L"ParkedRestore",1,ini)!=0;
  if(!parkedEnabled){trace("Parked restore disabled by INI option.");return false;}
  static wchar_t rows[32768];
  const wchar_t* names[]={L"Plates",L"Styles",L"Lettering",L"LeadingSpaces"};
  for(unsigned i=0;i<4;i++){
   rows[0]=0;DWORD n=GetPrivateProfileSectionW(names[i],rows,32768,ini);
   if(n>=32766){parkedProfiles.reset();trace("Parked restore skipped: oversized INI section.");return false;}
   for(wchar_t* row=rows;*row;row+=wcslen(row)+1)
    if(!parkedProfiles.add((parked_restore::Section)i,row)){parkedProfiles.reset();trace("Parked restore skipped: too many INI profiles.");return false;}
  }
  parkedProfiles.finish();
  char b[128];snprintf(b,sizeof b,"Parked restore profile cache ready: %u saved identities.",parkedProfiles.count);trace(b);
  return parkedProfiles.count!=0;
 }
 static void reset_parked_visit(){
  parkedSchedule.discard();parkedSchedule.next=0;parkedReadyAt=0;parkedPlayer={};
 }
 static void append_candidate(Car c,unsigned& count){
  if(!c.valid()||count>=parked_restore::maxNearby+1)return;
  for(unsigned i=0;i<count;i++)if(parkedCandidates[i]==c)return;
  parkedCandidates[count++]=c;
 }
 static unsigned collect_parked(Car ped){
  unsigned count=0;Native n{};
  if(!lastUnavailable){
   if(query_native(0xF4F4E615D069188DULL,{},0,2,n))append_candidate({n.returns[0],n.returns[1]},count);
   else{lastUnavailable=true;trace("Parked restore: last-vehicle native unavailable; using nearby list.");}
  }
  if(nearbyUnavailable)return count;
  // The managed script array is temporary; copy the handles immediately,
  // never cache its pointer or walk the world vehicle/ped pools.
  alignas(16) U out[8]{};
  if(!query_native(0x05DEF27D30079634ULL,ped,3,0,n,(U)out)){
   nearbyUnavailable=true;trace("Parked restore: nearby-list native unavailable; using last vehicle only.");return count;
  }
  if(!out[0])return count;
  U header[5]{};
  unsigned found=0;
  if(!vanity_style::read(out[0],header,sizeof header)||!parked_restore::array_count(header[1],header[2],found)){
   // Unknown layout is not an excuse to try alternate pointers or pool scans.
   static bool warned=false;if(!warned){warned=true;char b[180];snprintf(b,sizeof b,
    "Parked restore: unrecognized nearby-list header count/cap=%016llX stride=%016llX; using last vehicle for this pass.",header[1],header[2]);trace(b);}
   return count;
  }
  Car copy[parked_restore::maxNearby]{};
  if(found&&!vanity_style::read(out[0]+0x28,copy,found*sizeof(Car)))return count;
  for(unsigned i=0;i<found;i++)append_candidate(copy[i],count);
  return count;
 }
// Read the stored text only for a placeholder. Require a unique known profile.
static const parked_restore::Profile* recover_profile(Car car,U model){
 if(parkedDirty&&!load_parked_profiles())return nullptr;
 if(!parkedProfiles.contains(model))return nullptr;
 vanity_style::Identity id{};if(!vanity_style::snapshot(car,&id))return nullptr;
 U component=0;
 __try{component=((U(*)(unsigned))(base+0x4e68150))(id.id);}
 __except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
 char raw[8],text[10]{};
 if(!component||!vanity_style::read(component+0x508,raw,8)||!position::mirror(raw,text))return nullptr;
 auto p=parkedProfiles.match(model,text);
 if(!p||position::placeholder(p->stock)||position::placeholder(p->custom))return nullptr;
 return p;
}
 static bool parkedRestored=false;
 static bool try_parked(Car car){
  if(!present(car))return false;
  Native n{};

  if(!query_native(0x6DEF2C9A2589560CULL,car,2,1,n))return false;
  U model=n.returns[0];if(!parkedProfiles.contains(model))return false;
  if(!query_native(0xA03313B33C26950BULL,car,2,1,n)||!n.returns[0]){return false;}
  // A parked car must be stationary and have no driver. Errors are
  // distinct from an empty driver handle: fail closed on native failure.
  if(!query_native(0x9C8175D8D69C4A3EULL,car,2,2,n)||n.returns[0]||n.returns[1]){return false;}
  if(!query_native(0x5ACC207E04945AEFULL,car,2,1,n))return false;
  float speed=0;memcpy(&speed,n.returns,sizeof speed);
  if(!(speed>=0.0f&&speed<=0.5f))return false;
  char cur[10]{};
  if(!plate(car,cur,nullptr,true)){
   if(parkedDisabled||failed)return false;
   auto cached=recover_profile(car,model);
   if(!cached||!cached->design){return false;}
   vanity_style::ensure(car,cached->design,cached->mode,cached->spaces);
   return true;
  }
  bool fallback=position::placeholder(cur);
  const auto* profile=fallback?recover_profile(car,model):parkedProfiles.match(model,cur);
  if(!profile||position::placeholder(profile->stock)||position::placeholder(profile->custom)){return false;}
  // Exact unique model + original/saved text only. Do not write the INI,
  // change vehicle persistence/ownership, or perturb the F8 selection.
  bool wrote=false;
  const char* target=*profile->custom?profile->custom:profile->stock;
  if((fallback||*profile->custom)&&!matches(cur,target)){
   if(profile->design&&!vanity_style::prepare(car,profile->design,profile->mode))return true;
   char expected[10];strcpy(expected,cur);
   if(!plate(car,cur,target,true,expected))return true;
   wrote=true;
  }
  bool styled=!profile->design||vanity_style::ensure(car,profile->design,profile->mode,profile->spaces);

  if(wrote)logmsg("VanIty: restored saved registration before entry.");
  if(styled&&profile->design){
   parkedRestored=true;
   // Log the first successful parked restoration per session; regular
   // runtime binding logs identify any later vehicle/style changes.
   static bool logged=false;if(!logged){logged=true;trace("Parked restore: saved style restored before driver entry.");}
  }
  return true;
 }
 static void parked_tick(Car ped,U now){
  if(parkedDisabled)return;
  if(parkedDirty&&!load_parked_profiles())return;
  if(!parkedEnabled||!parkedProfiles.count)return;
  if(!(ped==parkedPlayer)){
   reset_parked_visit();parkedPlayer=ped;parkedRestored=false;
   // Delay briefly until the player exists and the initial streaming
   // tick settles, avoiding new calls during the loading screen.
   parkedReadyAt=now+parked_restore::visitMs;
  }
  if(now<parkedReadyAt||(!parkedSchedule.pending()&&!parkedSchedule.due(now)))return;
  vanity_style::installedThisBatch=false;
  LARGE_INTEGER began{},ended{};QueryPerformanceCounter(&began);
  if(parkedSchedule.due(now)&&!parkedSchedule.pending()){
   if(!present(ped))return;
   static U retryAt=0;
   if(now>=retryAt){lastUnavailable=nearbyUnavailable=false;retryAt=now+15000;}
   unsigned count=collect_parked(ped);
   parkedSchedule.begin(now,count);
  }
  const bool wasRestored=parkedRestored;
  // Called only from the existing 750 ms script check while on foot.
  // Maximum eight candidate inspections, one matching restoration per
  // visit; no per-frame list calls or INI reads, no extra render hooks.
  for(unsigned left=parked_restore::batch;left&&parkedSchedule.pending()&&!parkedDisabled;--left)
   if(try_parked(parkedCandidates[parkedSchedule.take()]))break;
  parkedSchedule.adapt(now,parkedReadyAt,wasRestored,parkedRestored);
  // Measure actual work (not frame rate) for the user's in-game
  // performance check. Aggregate, no per-frame or per-candidate logging.
  if(QueryPerformanceCounter(&ended)&&began.QuadPart&&ended.QuadPart>=began.QuadPart){
   static LARGE_INTEGER frequency{};
   if(!frequency.QuadPart)QueryPerformanceFrequency(&frequency);
   static U nextReport=0;static unsigned samples=0;
   static double sum=0,peak=0;
   if(frequency.QuadPart>0){
    double ms=(ended.QuadPart-began.QuadPart)*1000.0/frequency.QuadPart;
    if(vanity_style::installedThisBatch){char msg[120];snprintf(msg,sizeof msg,"Park5 initial batch including renderer setup: %.3f ms",ms);trace(msg);return;}
    sum+=ms;if(ms>peak)peak=ms;++samples;
    if(samples>=6&&now>=nextReport){
     char b[140];snprintf(b,sizeof b,"Parked restore work: %u batches average %.3f ms, peak %.3f ms.",samples,sum/samples,peak);trace(b);
     nextReport=now+60000;samples=0;sum=peak=0;
    }
   }
  }
 }
 static void tick(void*,double){
 static bool held; static char seen[10];static bool haveFile;
 static bool first=true;if(first){first=false;trace("First VISE script tick");}
 if(!h)return;
 U now=GetTickCount64();
 vanity_style::poll(now);
 LONG phase=InterlockedCompareExchange(&state,0,0);
 // Do not skip ticks while editing: these controls reset every game frame.
 if(phase==1){
   if(!InterlockedCompareExchange(&cancelEditor,0,0)&&!suppressGameplay(h)){
     InterlockedExchange(&cancelEditor,1);
     trace("Gameplay input native failed; cancelling editor");
   }
   return;
 }
 // One final protected frame covers Enter/Escape and mouse-button release.
 // No ENABLE call: frame-scoped suppression expires automatically.
 if((phase==2||phase==3)&&!InterlockedCompareExchange(&cancelEditor,0,0)&&base&&!failed){
   suppressGameplay(h);
   trace("Editor closed; gameplay input suppression released");
 }
 if(phase==2&&InterlockedCompareExchange(&cancelEditor,0,0))phase=3;
 // Two key queries in the normal idle path; inspect modifiers only
 // while a candidate hotkey is held.
 bool f8Down=(GetAsyncKeyState(VK_F8)&0x8000)!=0;
 bool vDown=(GetAsyncKeyState('V')&0x8000)!=0;
 bool ctrl=(f8Down||vDown)&&(GetAsyncKeyState(VK_CONTROL)&0x8000);
 bool f8=f8Down&&!ctrl;
 bool backup=vDown&&ctrl&&(GetAsyncKeyState(VK_SHIFT)&0x8000);
 bool down=f8||backup;
 bool open=down&&!held;held=down;
 interactive=open||phase==2;
 if(open)trace(f8?"F8 detected":"Ctrl+Shift+V detected");
 if(phase==3){InterlockedExchange(&state,0);return;}
 if(phase==2)InterlockedExchange(&state,0);
 // Foreground, capability and vehicle checks only need the 750ms
 // maintenance cadence. Explicit open/apply always bypass the timer.
 if(!open&&phase!=2&&now<checkAt)return;
 checkAt=now+750;
 HWND front=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(front,&pid);
 // A confirmed Apply is authorized on the editor thread before its
 // window closes. Do not discard it because foreground transiently moves
 // to another process during destruction. Vehicle/text identity checks
 // still run below. New opens and automatic restores still need game focus.
 if(!vanity_focus::allow_tick(pid==GetCurrentProcessId(),phase==2)){if(open)trace("Ignored: game window not foreground");return;}
 if(pid!=GetCurrentProcessId()&&phase==2)trace("Confirmed Apply: focus moved during editor close; validating selected car");
 if(failed){if(open)report("VanIty disabled after a target mismatch or plate access fault. See plugins/VanIty.log.");return;}
 if(!open&&phase!=2&&!haveFile){haveFile=GetFileAttributesW(ini)!=INVALID_FILE_ATTRIBUTES;if(!haveFile)return;}
 if(!capability(h,view("natives"))||!capability(h,view("script_tick"))||!ready()){
 if(open||phase==2)report("VanIty: VISE target not ready");return;}
 Car ped{};bool onFoot=false;Car car=current(ped,onFoot);
 if(!car.valid()){last={};if(open||phase==2)report("VanIty: sit in the driver seat");else if(onFoot)parked_tick(ped,now);else reset_parked_visit();return;}
 reset_parked_visit();
 static U recheck;
 if(!interactive&&car==last&&now<recheck)return;
 recheck=now+4500;
 U model=call(0x6DEF2C9A2589560CULL,car,2).a;
 if(!model){if(interactive)report("VanIty: vehicle model lookup failed");return;}
 char cur[10]={};
 if(phase==2&&(!(car==selected)||model!=selectedModel)){report("VanIty: vehicle changed, cancelled");return;}
 if(interactive)trace("Driver and model OK");
 if(!plate(car,cur)){recheck=now+1500;if(open||phase==2)report("VanIty: could not read plate");return;}
 if(position::placeholder(cur)){
  auto p=recover_profile(car,model);
  if(phase==2||!p||!plate(car,cur,*p->custom?p->custom:p->stock,false,"BOB  RU")){
   if(interactive)report("Temporary plate detected. Wait for loading, then reopen.");
   recheck=now+1500;return;
  }
  trace("Recovered placeholder from unique saved profile and vehicle copy.");
 }
 if(phase==2){
 if(InterlockedCompareExchange(&cancelEditor,0,0)){trace("Apply cancelled before vehicle write");return;}
 if(strcmp(cur,seen)){report("VanIty: plate changed, cancelled");return;}
 // Preflight the known runtime texture path before changing text.
 if(editorStyle&&!vanity_style::prepare(car,editorStyle,editorTint)){
   report("Custom style not available for this plate. Original unchanged; choose Original to edit text.");
   return;
 }
 if(!plate(car,cur,input)){report("Could not confirm plate. Try adding a space. Profile unchanged.");return;}
 wchar_t k[64],val[16];MultiByteToWideChar(CP_UTF8,0,key,-1,k,64);MultiByteToWideChar(CP_UTF8,0,cur,-1,val,16);
 strcpy(seen,cur);parkedDirty=true;
 if(!WritePrivateProfileStringW(L"Plates",k,strcmp(cur,original)?val:nullptr,ini)){report("VanIty: applied but could not save INI");return;}
 wchar_t verify[16]={};GetPrivateProfileStringW(L"Plates",k,L"",verify,16,ini);
 if(wcscmp(verify,strcmp(cur,original)?val:L"")){report("Plate applied but save verification failed.");return;}
 haveFile=true;logmsg("VanIty: plate and profile verified");
 if(editorStyle){
  if(!vanity_style::ensure(car,editorStyle,editorTint,inputSpaces)){report("Plate text saved; custom style could not be bound. Style profile unchanged.");return;}
 }else vanity_style::clear_car(car);
 wchar_t pos[2]={(wchar_t)(L'0'+inputSpaces),0};
 if((inputSpaces||saved_spaces(k))&&(!WritePrivateProfileStringW(L"LeadingSpaces",k,inputSpaces?pos:nullptr,ini)||saved_spaces(k)!=inputSpaces)){report("Spacing could not be saved.");return;}
 if(!persist_style(k,editorStyle)){report("Plate applied but style save verification failed.");return;}
 if(!persist_tint(k,editorStyle?editorTint:vanity_tint::original)){report("Plate saved but lettering preference save failed.");return;}
 report(editorStyle?"Plate saved. Custom style will restore on a matching car.":!strcmp(cur,original)?"Original plate restored. Saved override removed.":strcmp(cur,input)?"Saved with game spacing. Original style selected.":"Plate saved. Original game style selected.");return;}
 last=car;
 if(!(selected==car)||model!=selectedModel||strcmp(cur,seen)){
 identify(model,cur);snprintf(key,sizeof key,"%016llX_%s",model,original);
 }
 selected=car;selectedModel=model;strcpy(seen,cur);
 if(open){
 // Probe the known exit-action native before opening, on the script thread.
 if(!suppressGameplay(h)){report("VanIty: input protection unavailable. See VanIty.log.");trace("Vehicle exit suppression failed");return;}
 InterlockedExchange(&cancelEditor,0);
 trace("Gameplay input suppression active");
 wchar_t styleKey[64]{};MultiByteToWideChar(CP_UTF8,0,key,-1,styleKey,64);
 editorStyle=saved_style(styleKey);editorTint=editorStyle?saved_tint(styleKey):vanity_tint::original;
 game=front;unsigned pad=editorStyle?saved_spaces(styleKey):0;
 if(pad+strlen(cur)>8)pad=0;
 memset(input,' ',pad);strcpy(input+pad,cur);snprintf(title,sizeof title,"VanIty  |  Original plate  %s",original);
 InterlockedExchange(&state,1);HANDLE th=CreateThread(NULL,0,editor,NULL,0,NULL);
 if(th)CloseHandle(th);else{InterlockedExchange(&state,0);report("VanIty: editor unavailable");}
 return;}
 wchar_t k[64],val[16];MultiByteToWideChar(CP_UTF8,0,key,-1,k,64);
 char saved[16]={};
 if(GetPrivateProfileStringW(L"Plates",k,L"",val,16,ini)&&WideCharToMultiByte(CP_UTF8,0,val,-1,saved,16,NULL,NULL)&&valid(saved)&&!matches(cur,saved)){
 if(position::placeholder(saved))return;
 if(plate(car,cur,saved)){strcpy(seen,cur);logmsg("VanIty: restored saved plate");}
 else {trace("VanIty: restore failed");recheck=~0ULL;return;}}
 int restoreStyle=saved_style(k);
 if(restoreStyle){
  if(!vanity_style::ensure(car,restoreStyle,saved_tint(k),saved_spaces(k)))trace("Custom style restore deferred; stock rendering retained.");
 }else vanity_style::clear_car(car);
}
extern "C" __declspec(dllexport) int vise_plugin_init(const Host* host,Info* info){

 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&vise_plugin_init,&self))return 8;
 DWORD n=GetModuleFileNameW(self,ini,MAX_PATH);if(!n||n>=MAX_PATH-40)return 8;
 while(n&&ini[n-1]!=L'\\')--n;
 if(!n)return 8;wcscpy(ini+n,L"VanIty.ini");
 wcscpy(logfile,ini);wcscpy(logfile+n,L"VanIty.log");
 trace("VanIty 0.5.0 init");
 if(!compatible(host)||!info||h||state){trace("Host ABI mismatch or duplicate init");return 2;}
 vanity_style::init(host,ini,n);
 *info={sizeof(Info),1,7,view("VanIty"),view("0.5.0"),view("Proper")};
 h=host;int result=h->register_tick(h->ctx,tick,nullptr,&token);
 if(result){trace("Tick registration failed");h=nullptr;}else logmsg("VanIty 0.5.0: F8 / Ctrl+Shift+V registered");return result;
}
extern "C" __declspec(dllexport) void vise_plugin_shutdown(const Host*){InterlockedExchange(&cancelEditor,1);vanity_style::clear_all();if(h){const Host* host=h;host->unregister_tick(host->ctx,token);h=nullptr;}}
