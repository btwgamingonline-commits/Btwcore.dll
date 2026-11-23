// Standalone syntax/ID check using unmodified TES3MP 0.8.1 compiler sources.
// No game interpreter or live multiplayer environment is mocked by this tool.
#include <components/compiler/context.hpp>
#include <components/compiler/extensions.hpp>
#include <components/compiler/extensions0.hpp>
#include <components/compiler/fileparser.hpp>
#include <components/compiler/scanner.hpp>
#include <components/compiler/errorhandler.hpp>
#include <components/compiler/tokenloc.hpp>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <vector>
class Context : public Compiler::Context {
public:
 static std::string lower(std::string s){for(char&c:s)if(c>='A'&&c<='Z')c+='a'-'A';return s;}
 std::map<std::string,char> globals;
 std::map<std::pair<std::string,std::string>,std::pair<char,bool>> members;
 std::set<std::string> ids,journals;
 bool canDeclareLocals()const override{return true;}
 char getGlobalType(const std::string& n)const override {auto i=globals.find(lower(n));return i==globals.end()?' ':i->second;}
 std::pair<char,bool> getMemberType(const std::string& n,const std::string& id)const override {
  auto i=members.find({lower(id),lower(n)});return i==members.end()?std::make_pair(' ',false):i->second;
 }
 bool isId(const std::string& n)const override{return ids.count(lower(n));}
 bool isJournalId(const std::string& n)const override{return journals.count(lower(n));}
};
class Errors : public Compiler::ErrorHandler {
 void report(const std::string& m,const Compiler::TokenLoc& l,Type t)override {
  std::cerr<<(t==ErrorMessage?"ERROR ":"WARN ")<<l.mLine<<":"<<l.mColumn<<" "<<m<<"\n";
 }
 void report(const std::string& m,Type t)override{std::cerr<<(t==ErrorMessage?"ERROR ":"WARN ")<<m<<"\n";}
};
int main(int argc,char**argv){
 if(argc<3)return 2;
 Context c;std::ifstream data(argv[1]);std::string line;
 while(std::getline(data,line)){
  std::vector<std::string> f;std::stringstream ss(line);std::string x;
  while(std::getline(ss,x,'\t'))f.push_back(x);
  if(f.size()==2&&f[0]=="I")c.ids.insert(f[1]);
  if(f.size()==2&&f[0]=="J")c.journals.insert(f[1]);
  if(f.size()==3&&f[0]=="G")c.globals[f[1]]=f[2][0];
  if(f.size()==5&&f[0]=="M")c.members[{f[1],f[2]}]={f[3][0],f[4]=="1"};
 }
 Compiler::Extensions e;Compiler::registerExtensions(e);c.setExtensions(&e);
 int failed=0;
 for(int i=2;i<argc;i++){
  Errors errors;errors.setWarningsMode(1);Compiler::FileParser parser(errors,c);
  std::ifstream input(argv[i]);std::cerr<<"SCRIPT "<<argv[i]<<"\n";
  if(!input)return 3;
  try{Compiler::Scanner scanner(errors,input,&e);scanner.scan(parser);}
  catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";failed++;continue;}
  if(!errors.isGood())failed++;
 }
 std::cout<<"TES3MP 0.8.1 compiler: "<<(argc-2)<<" scripts; "<<failed<<" failed\n";
 return failed?1:0;
}
