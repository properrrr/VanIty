from pathlib import Path
s=Path('src/VanIty.cpp').read_text()
Path('check.cpp').write_text(r'''
#include <string.h>
#include <assert.h>
#include <stdio.h>
using U=unsigned long long;
static char original[10];
'''+s[s.index('static bool valid'):s.index('static bool decode')]+s[s.index('static char entries'):s.index(' static wchar_t wide')]+s[s.index(' char candidate'):s.index('static void tick')]+r'''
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
''')
