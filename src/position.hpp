#pragma once
#include <stdint.h>
#include <string.h>
namespace position {
inline bool placeholder(const char* s){return !strcmp(s,"BOB  RU");}
inline bool split(char*s,unsigned& n){
 size_t len=strlen(s);n=0;if(!len||len>8||s[len-1]==' ')return false;
 while(s[n]==' ')++n;
 memmove(s,s+n,len-n+1);return !placeholder(s);
}
inline uint64_t shift(uint64_t word,unsigned n){
 if(!n||n>7)return word;
 unsigned char a[8];memcpy(a,&word,8);
 for(auto c:a)if(c!=63&&c>35)return word;
 unsigned end=8;while(end&&a[end-1]==63)--end;
 if(!end||end==8)return word;
 if(n>8-end)n=8-end;
 memmove(a+n,a,end);memset(a,63,n);memcpy(&word,a,8);return word;
}
inline bool mirror(const char raw[8],char out[10]){
 unsigned i=0,j=0;while(i<8&&raw[i]==' ')i++;
 while(i<8&&raw[i]){char c=raw[i++];if(c!=' '&&!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9'))return false;out[j++]=c;}
 while(j&&out[j-1]==' ')--j;
 out[j]=0;return j&&!placeholder(out);
}
}
