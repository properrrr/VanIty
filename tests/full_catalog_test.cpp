#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <set>
#include "../src/style_profile.hpp"
int main(int argc,char** argv){
 using namespace style_profile;
 assert(argc==2);
 std::ifstream in(argv[1]); assert(in);
 std::string line; int addedCount=0, legacyCount=0;
 while(std::getline(in,line)){
   if(!line.empty()&&line.back()=='\r')line.pop_back();
   if(line.empty()||line.front()==';'||line.front()=='[')continue;
   std::wstring w(line.begin(),line.end());
   auto result=add_row(w.c_str());
   if(result==added)++addedCount;
   else if(result==duplicate&&(line.rfind("Massachusetts=",0)==0||line.rfind("Massachusetts250=",0)==0))++legacyCount;
   else assert(false);
 }
 assert(addedCount==49&&legacyCount==2&&count==51);
 std::set<std::string> states;std::set<std::wstring> paths,ids;
 for(int i=1;i<=count;i++){
   assert(parse(value(i))==i);
   states.insert(state(i));assert(paths.insert(path(i)).second);assert(ids.insert(value(i)).second);
 }
 assert(states.size()==50);
 assert(parse(L"Massachusetts")==standard&&parse(L"Massachusetts250")==anniversary);
 assert(!white_ink(standard)&&white_ink(anniversary)&&right_text(anniversary));
 const char* codes[]={"AL","AK","AZ","AR","CA","CO","CT","DE","FL","GA","HI","ID","IL","IN","IA","KS","KY","LA","ME","MD","MI","MN","MS","MO","MT","NE","NV","NH","NJ","NM","NY","NC","ND","OH","OK","OR","PA","RI","SC","SD","TN","TX","UT","VT","VA","WA","WV","WI","WY"};
 for(auto code:codes){std::string key=std::string("US_")+code;std::wstring wk(key.begin(),key.end());assert(parse(wk.c_str())>=3);}
 puts("PASS: 49 added designs, 2 unchanged legacy IDs, 51 independent entries across 50 distinct states.");
}
