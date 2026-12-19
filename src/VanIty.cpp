#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "bridge.hpp"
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
 if(interactive&&!InterlockedCompareExchange(&notice,1,0)){
 HANDLE thread=CreateThread(NULL,0,explain,(void*)s,0,NULL);
 if(thread)CloseHandle(thread);else InterlockedExchange(&notice,0);
 }
}
static Car call(U hash, Car c={},unsigned count=0,U third=0){
 Native n{};n.arg_count=count;n.args[0]=c.a;n.args[1]=c.b;n.args[2]=third;
 int rc=invoke(h,hash,n);if(rc){if(interactive){char msg[128];snprintf(msg,sizeof msg,"Native %016llX failed (%d)",hash,rc);trace(msg);}return {};}
 return {n.returns[0],n.returns[1]};
}
static Car current(){
 Car p=call(0x6471F11FF69D8A77ULL);if(!p.valid())return {};
 Car c=call(0xE5D157829F6B52FEULL,p,3);
 if(!c.valid()||!(call(0x8F49AC9944BF22DDULL,c,3,0xffffffffu)==p))return {};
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
static bool plate(Car c,char*out,const char* desired=nullptr){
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
 if(!decode(data,out)){if(interactive)trace("Could not decode existing text");return false;}
 if(!desired||!strcmp(out,desired))return true;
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
 }__except(EXCEPTION_EXECUTE_HANDLER){failed=true;report("VanIty: plate access fault, disabled until restart");return false;}
}
static HWND field;
static HBRUSH paperBrush;
static int hover;
static bool invalid;
static char stock[64];
static int hit(LPARAM pt){
 int x=(short)LOWORD(pt),y=(short)HIWORD(pt);
 if(y>=19&&y<53&&x>=470&&x<512)return 3;
 if(y>=355&&y<407){if(x>=24&&x<187)return 1;if(x>=199&&x<512)return 2;}
 return 0;
}
static LRESULT CALLBACK windowProc(HWND w,UINT m,WPARAM a,LPARAM b){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
 PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);auto mem=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,W,H);auto old=SelectObject(mem,bmp);
 Canvas c{mem};drawPanel(c,stock,field?GetWindowTextLengthA(field):0,hover,invalid);
 BitBlt(dc,0,0,W,H,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);EndPaint(w,&ps);return 0;}
 if(m==WM_CTLCOLOREDIT){SetBkColor((HDC)a,rgb(paper));SetTextColor((HDC)a,rgb(ink));return (LRESULT)paperBrush;}
 if(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE){
 int next=m==WM_MOUSELEAVE?0:hit(b);
 if(next!=hover){hover=next;InvalidateRect(w,NULL,FALSE);}
 if(m==WM_MOUSEMOVE){TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,w,0};TrackMouseEvent(&t);SetCursor(LoadCursorA(NULL,hover?IDC_HAND:IDC_ARROW));}return 0;}
 if(m==WM_LBUTTONDOWN){
 int id=hit(b);if(id)return SendMessageA(w,WM_COMMAND,id==2?IDOK:IDCANCEL,0);
 if(HIWORD(b)<68){ReleaseCapture();return SendMessageA(w,WM_NCLBUTTONDOWN,HTCAPTION,0);}
 SetFocus(field);return 0;}
 if(m==WM_COMMAND&&HIWORD(a)==EN_CHANGE){invalid=false;InvalidateRect(w,NULL,FALSE);return 0;}
 if(m==WM_COMMAND&&LOWORD(a)==IDOK){
 GetWindowTextA(field,input,sizeof input);
 if(!valid(input)){invalid=true;InvalidateRect(w,NULL,FALSE);SetFocus(field);return 0;}
 DestroyWindow(w);return 0;}
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(a)==IDCANCEL)){input[0]=0;DestroyWindow(w);return 0;}
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcA(w,m,a,b);
}
static DWORD WINAPI editor(void*){
 WNDCLASSA wc{};wc.hInstance=self;wc.lpfnWndProc=windowProc;wc.lpszClassName="VanIty.Editor03";wc.hCursor=LoadCursorA(NULL,IDC_ARROW);
 RegisterClassA(&wc);hover=0;invalid=false;field=NULL;snprintf(stock,sizeof stock,"Original plate    %s",original);
 HWND w=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,wc.lpszClassName,title,WS_POPUP|WS_CLIPCHILDREN,0,0,W,H,NULL,NULL,self,NULL);
 if(!w){trace("CreateWindow failed");InterlockedExchange(&state,3);return 0;}
 centerWindow(w,game,W,H);paperBrush=CreateSolidBrush(rgb(paper));
 HFONT f=CreateFontA(-65,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,FIXED_PITCH,"Consolas");
 field=CreateWindowExA(0,"EDIT",input,WS_VISIBLE|WS_CHILD|ES_CENTER|ES_UPPERCASE|ES_AUTOHSCROLL,79,157,378,78,w,(HMENU)10,self,NULL);
 if(!field){input[0]=0;DestroyWindow(w);}
 else{
 SendMessageA(field,WM_SETFONT,(WPARAM)f,TRUE);SendMessageA(field,EM_SETLIMITTEXT,14,0);
 trace("Borderless editor opened");ShowWindow(w,SW_SHOW);SetForegroundWindow(w);SetFocus(field);SendMessageA(field,EM_SETSEL,0,-1);
 MSG msg;
 while(GetMessageA(&msg,NULL,0,0)>0){
 if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_ESCAPE||msg.wParam==VK_RETURN)){
 SendMessageA(w,WM_COMMAND,msg.wParam==VK_RETURN?IDOK:IDCANCEL,0);continue;}
 TranslateMessage(&msg);DispatchMessageA(&msg);}
 }
 DeleteObject(paperBrush);DeleteObject(f);UnregisterClassA(wc.lpszClassName,self);SetForegroundWindow(game);
 InterlockedExchange(&state,input[0]?2:3);return 0;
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
 if(!valid(stock))continue;
 if(!strcmp(stock,currentText))return;
 if(!strcmp(eq+1,currentText)){strcpy(candidate,stock);hits++;}
 }
 if(hits==1)strcpy(original,candidate);
}
static void tick(void*,double){
 static bool held; static char seen[10];static bool haveFile;
 static bool first=true;if(first){first=false;trace("First VISE script tick");}
 LONG phase=InterlockedCompareExchange(&state,0,0);
 if(phase==1)return;
 bool f8=(GetAsyncKeyState(VK_F8)&0x8000)&&!(GetAsyncKeyState(VK_CONTROL)&0x8000);
 bool backup=(GetAsyncKeyState(VK_CONTROL)&GetAsyncKeyState(VK_SHIFT)&GetAsyncKeyState('V')&0x8000)!=0;
 bool down=f8||backup;
 bool open=down&&!held;held=down;
 interactive=open||phase==2;
 if(open)trace(f8?"F8 detected":"Ctrl+Shift+V detected");
 if(phase==3){InterlockedExchange(&state,0);return;}
 if(phase==2)InterlockedExchange(&state,0);
 HWND front=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(front,&pid);
 if(pid!=GetCurrentProcessId()){if(open)trace("Ignored: game window not foreground");if(phase==2)report("VanIty: focus changed, cancelled");return;}
 if(failed){if(open)report("VanIty disabled after a target mismatch or plate access fault. See plugins/VanIty.log.");return;}
 U now=GetTickCount64();
 if(!open&&phase!=2&&now<checkAt)return;
 checkAt=now+750;
 if(!open&&phase!=2&&!haveFile){haveFile=GetFileAttributesW(ini)!=INVALID_FILE_ATTRIBUTES;if(!haveFile)return;}
 if(!capability(h,view("natives"))||!capability(h,view("script_tick"))||!ready()){
 if(open||phase==2)report("VanIty: VISE target not ready");return;}
 Car car=current();
 if(!car.valid()){last={};if(open||phase==2)report("VanIty: sit in the driver seat");return;}
 static U recheck;
 if(!interactive&&car==last&&now<recheck)return;
 recheck=now+4500;
 U model=call(0x6DEF2C9A2589560CULL,car,2).a;
 if(!model){if(interactive)report("VanIty: vehicle model lookup failed");return;}
 char cur[10]={};
 if(phase==2&&(!(car==selected)||model!=selectedModel)){report("VanIty: vehicle changed, cancelled");return;}
 if(interactive)trace("Driver and model OK");
 if(!plate(car,cur)){if(open||phase==2)report("VanIty: could not read plate");return;}
 if(phase==2){
 if(strcmp(cur,seen)){report("VanIty: plate changed, cancelled");return;}
 if(!plate(car,cur,input)){report("Could not confirm plate. Try adding a space. Profile unchanged.");return;}
 wchar_t k[64],val[16];MultiByteToWideChar(CP_UTF8,0,key,-1,k,64);MultiByteToWideChar(CP_UTF8,0,cur,-1,val,16);
 strcpy(seen,cur);
 if(!WritePrivateProfileStringW(L"Plates",k,strcmp(cur,original)?val:nullptr,ini)){report("VanIty: applied but could not save INI");return;}
 wchar_t verify[16]={};GetPrivateProfileStringW(L"Plates",k,L"",verify,16,ini);
 if(wcscmp(verify,strcmp(cur,original)?val:L"")){report("Plate applied but save verification failed.");return;}
 haveFile=true;logmsg("VanIty: plate and profile verified");
 report(!strcmp(cur,original)?"Original plate restored. Saved override removed.":strcmp(cur,input)?"Saved with game spacing. VanIty will restore it on a matching car.":"Plate saved. VanIty will restore it on a matching car.");return;}
 last=car;
 if(!(selected==car)||model!=selectedModel||strcmp(cur,seen)){
 identify(model,cur);snprintf(key,sizeof key,"%016llX_%s",model,original);
 }
 selected=car;selectedModel=model;strcpy(seen,cur);
 if(open){
 game=front;strcpy(input,cur);snprintf(title,sizeof title,"VanIty  |  Original plate  %s",original);
 InterlockedExchange(&state,1);HANDLE th=CreateThread(NULL,0,editor,NULL,0,NULL);
 if(th)CloseHandle(th);else{InterlockedExchange(&state,0);report("VanIty: editor unavailable");}
 return;}
 wchar_t k[64],val[16];MultiByteToWideChar(CP_UTF8,0,key,-1,k,64);
 char saved[16]={};
 if(GetPrivateProfileStringW(L"Plates",k,L"",val,16,ini)&&WideCharToMultiByte(CP_UTF8,0,val,-1,saved,16,NULL,NULL)&&valid(saved)&&!matches(cur,saved)){
 if(plate(car,cur,saved)){strcpy(seen,cur);logmsg("VanIty: restored saved plate");}
 else {trace("VanIty: restore failed");recheck=~0ULL;}}
}
extern "C" __declspec(dllexport) int vise_plugin_init(const Host* host,Info* info){
 
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&vise_plugin_init,&self))return 8;
 DWORD n=GetModuleFileNameW(self,ini,MAX_PATH);if(!n||n>=MAX_PATH-12)return 8;
 while(n&&ini[n-1]!=L'\\')--n;
 if(!n)return 8;wcscpy(ini+n,L"VanIty.ini");
 wcscpy(logfile,ini);wcscpy(logfile+n,L"VanIty.log");
 trace("VanIty 0.3.1 init");
 if(!compatible(host)||!info||h||state){trace("Host ABI mismatch or duplicate init");return 2;}
 *info={sizeof(Info),1,7,view("VanIty"),view("0.3.1-test"),view("Proper")};
 h=host;int result=h->register_tick(h->ctx,tick,nullptr,&token);
 if(result){trace("Tick registration failed");h=nullptr;}else logmsg("VanIty 0.3.1: F8 / Ctrl+Shift+V registered");return result;
}
extern "C" __declspec(dllexport) void vise_plugin_shutdown(const Host*){h=nullptr;}
