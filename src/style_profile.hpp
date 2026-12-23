#pragma once
#include <wchar.h>
#include <string.h>
namespace style_profile {
enum Style { game=0, standard=1, anniversary=2 };
constexpr int maxStyles=128;
struct Entry {
 wchar_t id[32],relative[136];
 char state[32],design[40],name[74];
 bool whiteInk,rightText;
};
// Keep legacy identifiers and paths intact even if the catalog is absent.
inline Entry entries[maxStyles]={
 {L"Massachusetts",L"VanIty\\Plates\\Massachusetts.rgba","Massachusetts","Standard","Massachusetts",false,false},
 {L"Massachusetts250",L"VanIty\\Plates\\Massachusetts-250th.rgba","Massachusetts","250th Anniversary","Massachusetts 250th",true,true}
};
inline int count=2;
inline bool valid_custom(int style){return style>=1&&style<=count;}
inline const Entry* get(int style){return valid_custom(style)?&entries[style-1]:nullptr;}
inline int parse(const wchar_t* text){
 if(!text||!*text)return game;
 for(int i=1;i<=count;i++)if(!wcscmp(text,entries[i-1].id))return i;
 return game;
}
inline const wchar_t* value(int style){auto e=get(style);return e?e->id:nullptr;}
inline const wchar_t* path(int style){auto e=get(style);return e?e->relative:nullptr;}
inline const char* label(int style){auto e=get(style);return e?e->name:"Original";}
inline const char* state(int style){auto e=get(style);return e?e->state:"Choose state";}
inline const char* design(int style){auto e=get(style);return e?e->design:"Choose design";}
inline bool white_ink(int style){auto e=get(style);return e&&e->whiteInk;}
inline bool right_text(int style){auto e=get(style);return e&&e->rightText;}
// Count installed designs, not simply catalog rows; missing assets do
// not contribute to the UI's style count.
template<class Available> inline int count_styles(int style,Available available){
 if(!valid_custom(style))return 0;
 int total=0;
 for(int i=1;i<=count;i++)if(available(i)&&!strcmp(state(i),state(style)))++total;
 return total;
}
inline bool alnum(wchar_t c){return (c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9');}
inline bool safe_id(const wchar_t* s){
 size_t n=wcslen(s);if(!n||n>=32)return false;
 for(size_t i=0;i<n;i++)if(!alnum(s[i])&&s[i]!=L'_'&&s[i]!=L'-')return false;
 return true;
}
inline bool ascii_label(const wchar_t* s,char* out,size_t cap){
 size_t n=wcslen(s);if(!n||n>=cap)return false;
 for(size_t i=0;i<n;i++){if(s[i]<32||s[i]>126||s[i]==L'|'||s[i]==L'=')return false;out[i]=(char)s[i];}
 out[n]=0;return true;
}
// Permit only paths under VanIty/Plates. No drive letters, absolute paths,
// dot segments, or alternate stream syntax. Subdirectories are allowed.
inline bool safe_file(const wchar_t* s){
 size_t n=wcslen(s);if(n<6||n>112||wcscmp(s+n-5,L".rgba"))return false;
 bool component=false;
 for(size_t i=0;i<n-5;i++){
  wchar_t c=s[i];
  if(c==L'\\'||c==L'/'){if(!component)return false;component=false;}
  else{if(!alnum(c)&&c!=L'_'&&c!=L'-')return false;component=true;}
 }
 return component;
}
enum RowResult { invalid, duplicate, added };
inline RowResult add_row(const wchar_t* row){
 if(!row||wcslen(row)>=300)return invalid;
 wchar_t work[300];wcscpy(work,row);
 wchar_t* sep=wcschr(work,L'=');if(!sep)return invalid;*sep++=0;
 if(!safe_id(work))return invalid;
 if(parse(work))return duplicate;
 wchar_t* fields[5]={sep};
 for(int i=1;i<5;i++){
  wchar_t* p=wcschr(fields[i-1],L'|');if(!p)return invalid;*p++=0;fields[i]=p;
 }
 if(wcschr(fields[4],L'|')||!safe_file(fields[2])||count>=maxStyles)return invalid;
 Entry e{};if(!ascii_label(fields[0],e.state,sizeof e.state)||!ascii_label(fields[1],e.design,sizeof e.design))return invalid;
 if(wcscmp(fields[3],L"Dark")&&wcscmp(fields[3],L"White"))return invalid;
 if(wcscmp(fields[4],L"Center")&&wcscmp(fields[4],L"Right"))return invalid;
 // IDs and exact state/design pairs are unique.
 for(int i=0;i<count;i++)if(!strcmp(entries[i].state,e.state)&&!strcmp(entries[i].design,e.design))return duplicate;
 wcscpy(e.id,work);wcscpy(e.relative,L"VanIty\\Plates\\");wcscat(e.relative,fields[2]);
 for(wchar_t* p=e.relative;*p;p++)if(*p==L'/')*p=L'\\';
 strcpy(e.name,e.state);strcat(e.name," - ");strcat(e.name,e.design);
 e.whiteInk=!wcscmp(fields[3],L"White");e.rightText=!wcscmp(fields[4],L"Right");
 entries[count++]=e;return added;
}
}
