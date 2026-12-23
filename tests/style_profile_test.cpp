#include <cassert>
#include <cstdio>
#include "../src/style_profile.hpp"
int main(){
 using namespace style_profile;
 assert(parse(nullptr)==0&&parse(L"")==0&&parse(L"Original")==0&&parse(L"Unknown")==0);
 assert(parse(L"Massachusetts")==standard);
 assert(parse(L"Massachusetts250")==anniversary);
 assert(value(0)==nullptr&&value(-1)==nullptr&&value(9)==nullptr);
 assert(!valid_custom(0)&&!valid_custom(3));
 for(int i=1;i<=count;i++){assert(valid_custom(i)&&parse(value(i))==i&&path(i)!=nullptr);}
 assert(wcscmp(path(standard),path(anniversary))!=0);
assert(add_row(L"Connecticut=Connecticut|Standard|CT/Standard.rgba|Dark|Center")==added);
 assert(parse(L"Connecticut")==3&&count==3);
 assert(!wcscmp(path(3),L"VanIty\\Plates\\CT\\Standard.rgba"));
 assert(add_row(L"Connecticut=Connecticut|Other|CT/Other.rgba|Dark|Center")==duplicate);
 assert(add_row(L"Another=Connecticut|Standard|CT/New.rgba|Dark|Center")==duplicate);
 assert(add_row(L"Escape=New York|Standard|../evil.rgba|Dark|Center")==invalid);
 assert(add_row(L"Escape=New York|Standard|C:/evil.rgba|Dark|Center")==invalid);
 assert(add_row(L"Broken=New York|Standard|NY/Standard.rgba|Red|Center")==invalid);
 assert(add_row(L"Vermont=Vermont|Standard|VT/Standard.rgba|White|Right")==added);
 assert(white_ink(4)&&right_text(4)&&!white_ink(3));
 auto all=[](int){return true;};
 assert(count_styles(standard,all)==2&&count_styles(anniversary,all)==2);
 assert(count_styles(3,all)==1&&count_styles(0,all)==0);
 assert(count_styles(standard,[](int n){return n!=anniversary;})==1);
 puts("PASS: legacy standard and distinct anniversary profiles and artwork paths round-trip");
}
