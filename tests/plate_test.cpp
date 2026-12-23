
#include <string.h>
#include <assert.h>
#include <stdio.h>
using U=unsigned long long;
static char original[10];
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
static char entries[32768];
static void identify(U model,const char* currentText){
 char prefix[24];snprintf(prefix,sizeof prefix,"%016llX_",model);
 strcpy(original,currentText);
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

int main(){
char a[]="ap87", b[]="VAN ITY6",c[]="123456789",d[]=" A",e[]="A ",f[]="A!",g[]="";
assert(valid(a)&&!strcmp(a,"AP87")&&valid(b)&&!valid(c)&&!valid(d)&&!valid(e)&&!valid(f)&&!valid(g));
char buf[9];padded(a,buf);assert(!strcmp(buf,"  AP87  "));
padded(b,buf);assert(!strcmp(buf,b));
assert(matches("AP 87","AP87")&&matches("AP87","AP87")&&!matches("AP 86","AP87")&&!matches("AP87","AP 87"));
const char rows[]="000000000000000A_STOCK=AP87\0""000000000000000B_OLD=AP87\0";
memcpy(entries,rows,sizeof rows);
identify(10,"AP87");assert(!strcmp(original,"STOCK"));
identify(11,"AP87");assert(!strcmp(original,"OLD"));
identify(10,"STOCK");assert(!strcmp(original,"STOCK"));
identify(12,"AP87");assert(!strcmp(original,"AP87"));
strcpy(entries+sizeof(rows)-1,"000000000000000A_OTHER=AP87");
identify(10,"AP87");assert(!strcmp(original,"AP87"));
puts("PASS");
}
