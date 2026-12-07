#pragma once
#include "skills_types.hpp"
#include <cstdint>
#include <algorithm>
#include <cstdlib>
namespace BTW { namespace Skills { namespace Wire {
inline constexpr uint32_t Parent=0x53465037,Extra=0x53465837,Config=0x53464337,Archer=0x53464137,ArcherChild=0x53414337;
inline bool speedValid(int n) { return n>=100&&n<=300&&(n-100)%20==0; }
inline bool castSpeedValid(int n) { return n>=100&&n<=180&&(n-100)%8==0; }
inline uint32_t pack(const Profile& p) { return 0xa6000000u|(std::clamp((p.speed-100)/20,0,10)&15)|((p.projectiles&15)<<4)|((p.homing&1)<<8)|((p.ricochet&3)<<9)|((p.split&3)<<11)|((p.chain&3)<<13)|((std::clamp((p.castSpeed-100)/8,0,10)&15)<<15); }
inline bool unpack(uint32_t v,Profile& out) { if((v&0xff000000u)!=0xa6000000u||(v&0x00f80000u))return false; Profile p; p.speed=100+(v&15)*20;p.projectiles=(v>>4)&15;p.homing=(v>>8)&1;p.ricochet=(v>>9)&3;p.split=(v>>11)&3;p.chain=(v>>13)&3;p.castSpeed=100+((v>>15)&15)*8;if(!speedValid(p.speed)||!castSpeedValid(p.castSpeed)||p.projectiles<1||p.projectiles>10)return false;p.ready=p.enabled=true;p.maxProjectiles=p.projectiles;out=p;return true; }
inline std::string text(const Profile& p,bool arrow=false) { return std::to_string(p.spread)+"|"+(arrow?std::to_string(p.dropTop)+"|":"")+p.secondary; }
inline bool parseText(const std::string& s,Profile& p,bool arrow=false) { if(s.size()>256||s.find_first_of("\r\n\0",0,3)!=std::string::npos)return false; auto bar=s.find('|');if(bar==std::string::npos||bar==0||bar>2)return false;int n=0;for(size_t i=0;i<bar;++i){if(s[i]<'0'||s[i]>'9')return false;n=n*10+s[i]-'0';}if(n>40)return false;size_t start=bar+1;int drop=0;if(arrow){if(start+1>=s.size()||(s[start]!='0'&&s[start]!='1')||s[start+1]!='|')return false;drop=s[start]-'0';start+=2;}if(s.size()-start>180||s.find('|',start)!=std::string::npos)return false;p.spread=n;p.dropTop=drop;p.secondary=s.substr(start);return true; }
}}}
