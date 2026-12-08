#pragma once
#include "core_defaults.hpp"
#include <map>
#include <string>
#include <sstream>
#include <utility>
namespace btw_config {
using Values = std::map<std::string,std::map<std::string,std::string>>;
inline std::string trim(std::string s) { const auto a=s.find_first_not_of(" \t\r\n"); if(a==std::string::npos)return {}; const auto b=s.find_last_not_of(" \t\r\n"); return s.substr(a,b-a+1); }
inline std::string fold(std::string s) { for(char& c:s)if(c>='A'&&c<='Z')c+=32; return s; }
inline Values defaults() { Values v;for(const auto& d:Defaults)v[d.section][d.key]=d.value;return v; }
inline const std::map<std::pair<std::string,std::string>,const Default*>& index() { static const auto x=[] {std::map<std::pair<std::string,std::string>,const Default*> r;for(const auto& d:Defaults)r.emplace(std::make_pair(fold(d.section),fold(d.key)),&d);return r;}();return x; }
inline Values parse(const std::string& text,bool allowPrivate=false) {
 Values out; if(text.size()>256*1024)return out;std::istringstream stream(text);std::string line,section;bool first=true;
 while(std::getline(stream,line)) {if(first&&line.compare(0,3,"\xef\xbb\xbf")==0)line.erase(0,3);first=false;if(line.size()>4096)continue;line=trim(line);if(line.empty()||line[0]==';'||line[0]=='#')continue;
  if(line.front()=='['&&line.back()==']'){section=trim(line.substr(1,line.size()-2));continue;}
  const auto eq=line.find('=');if(eq==std::string::npos)continue;auto key=trim(line.substr(0,eq)),value=trim(line.substr(eq+1));if(value.size()>2048||value.find('\0')!=std::string::npos)continue;
  if(value.size()>=2&&((value.front()=='"'&&value.back()=='"')||(value.front()=='\''&&value.back()=='\'')))value=value.substr(1,value.size()-2);
  const auto it=index().find({fold(section),fold(key)});if(it!=index().end())out[it->second->section][it->second->key]=value;
  else if(allowPrivate&&fold(section)=="loginhistory"){const auto f=fold(key);if(f=="logindialogid")out["LoginHistory"]["LoginDialogId"]=value;else if(f=="registerdialogid")out["LoginHistory"]["RegisterDialogId"]=value;}
 }return out;
}
inline void merge(Values& into,const Values& from) {for(const auto& s:from)for(const auto& k:s.second)into[s.first][k.first]=k.second;}
inline std::string value(const Values& values,const std::string& section,const std::string& key,const std::string& fallback) {
 const auto i=index().find({fold(section),fold(key)});if(i==index().end())return fallback;
 const auto s=values.find(i->second->section);if(s==values.end())return fallback;const auto k=s->second.find(i->second->key);return k==s->second.end()?fallback:k->second;
}
}
