#pragma once
#include "skills_catalog.hpp"
#include "skills_wire.hpp"
#include <array>
#include <string>
#include <functional>
#include <cstdint>
#include <climits>
#include <algorithm>
namespace BTW { namespace Skills { namespace Policy {
inline const char *classes[9]={"Целитель","Волшебник","Колдун","Воин","Защитник","Кузнец","Стрелок","Убийца","Алхимик"};
inline const char *masteryNames[9]={"Исповедь","Объятие элементаля","Отступник из Шарна","Ярость Боя","Неуязвимость","Стальная хватка","Непредсказуемость","Мобильность","Травничество"};
inline const char *masteryStems[9]={"O_healPower","O_mage_baff","O_s_blood_SPEED","O_novice_war","O_novice_Def","O_novice_smith","O_novice_arrow","O_novice_thief","O_Tod"};
inline const int masteryRomanAtOne[9]={1,0,0,1,0,0,1,0,0};
inline const char *roman[10]={"I","II","III","IV","V","VI","VII","VIII","IX","X"};
inline const char *resourceNames[5]={"Дрейков","Обрывков двемеров","Золотых сфер","Кристалл магии","Сфер испытаний"};
inline const char *commonNames[9]={"Дар торговли","Размер дома","Торговля в доме","Знак","Ускользание","Лучший удар","Удача искателя сфер","Удача искателя свитков","Адепт алхимии"};
inline const int commonMax[9]={10,10,1,0,10,3,10,10,3};
inline const char *statusNames[29]={
 "Состояние синхронизировано.","Цена очка подтверждена.","Класс не определён.","Цена устарела — повторите.","Недостаточно ресурсов.","Получено очко навыков.","Достигнут предел покупок.","Некорректный запрос.","Повторный запрос отклонён.","Ошибка сохранения — операция отменена.","Умение уже X уровня.","Недоступно для изучения.","Нет свободных очков навыков.","Умение изучено.","Недостаточно ресурсов для очка навыков.","Навыки сброшены.","Недостаточно ресурсов для сброса.","Нет вложенных очков навыков для сброса.","Мастерство повышено.","Мастерство уже X уровня.","Общий навык повышен.","Этот мировой знак нельзя улучшать из меню.","Выбранный класс не является классом персонажа.","Недостаточно ресурсов для умения.","Недостаточно ресурсов для мастерства.","Недостаточно ресурсов для общего навыка.","Общий навык уже максимального уровня.","Подтвердите действие во всплывающем окне.","Действие отменено."
};
inline constexpr auto& weavingNodes=Catalog::weavingNodes;
inline constexpr auto& dualNodes=Catalog::meleePairNodes;
using Read=std::function<bool(const std::string&,int&)>;
inline bool integer(const Read& r,const std::string& k,int& v,int lo=0,int hi=INT_MAX){int x;if(!r(k,x)||x<lo||x>hi)return false;v=x;return true;}
inline bool utf8(const std::string& s){for(size_t i=0;i<s.size();){unsigned c=(unsigned char)s[i++];if(!c)return false;if(c<128)continue;unsigned n,min,v;if(c>=194&&c<=223){n=1;min=128;v=c&31;}else if(c>=224&&c<=239){n=2;min=2048;v=c&15;}else if(c>=240&&c<=244){n=3;min=65536;v=c&7;}else return false;if(i+n>s.size())return false;while(n--){unsigned d=(unsigned char)s[i++];if((d&192)!=128)return false;v=(v<<6)|(d&63);}if(v<min||v>0x10ffff||(v>=0xd800&&v<=0xdfff))return false;}return true;}
inline bool text(const Read&r,const std::string& prefix,size_t max,std::string&out){int len;if(!integer(r,prefix+"len",len,0,(int)max))return false;std::string s;s.reserve(len);for(int i=1;(int)s.size()<len;++i){int v;if(!integer(r,prefix+std::to_string(i),v,0,16777215))return false;for(int j=0;j<3&&(int)s.size()<len;++j){s.push_back(char(v&255));v>>=8;}}if(!utf8(s))return false;out=std::move(s);return true;}
struct State {bool ready=false;int nonce=0,status=0,revision=0,current=0,points=0,purchases=0,classes=0,quote=0,quotePrice=0,tradePay=0,signRevision=0,signKind=0;std::array<std::array<int,31>,9> levels{};std::array<int,9> mastery{};std::array<uint32_t,9> activeMasks{};std::array<int,5> resources{},pointCost{},resetCost{};std::array<std::array<int,5>,9> masteryCost{};std::array<std::array<int,5>,31> skillCost{};std::array<std::array<int,5>,9> commonCost{};std::array<int,9> common{};std::array<bool,9> commonAvailable{};std::string signId,signDescription;};
inline bool readState(const Read&r,State&out){State s;int protocol,ui;if(!integer(r,"btw_sk_protocol",protocol,6,6)||!integer(r,"btw_sk_ui",ui,11,11)||!integer(r,"btw_sk_nonce",s.nonce)||!integer(r,"btw_sk_status",s.status,0,28)||!integer(r,"btw_sk_revision",s.revision)||!integer(r,"btw_sk_points",s.points)||!integer(r,"btw_sk_purchases",s.purchases)||!integer(r,"btw_sk_classes",s.classes,0,1023)||!integer(r,"btw_sk_current",s.current,0,9))return false;
 for(int c=0;c<9;++c){int lo,hi;std::string k=std::to_string(c+1);if(!integer(r,"btw_sk_m"+k,s.mastery[c],0,10)||!integer(r,"btw_sk_a"+k,lo,0,16777215)||!integer(r,"btw_sk_ah"+k,hi,0,127))return false;s.activeMasks[c]=uint32_t(lo)|(uint32_t(hi)<<24);for(int n=0;n<31;++n)if(!integer(r,"btw_sk_l"+k+"_"+std::to_string(n+1),s.levels[c][n],0,999))return false;}
 for(int i=0;i<5;++i){auto k=std::to_string(i+1);if(!integer(r,"btw_sk_r"+k,s.resources[i])||!integer(r,"btw_sk_pk"+k,s.pointCost[i])||!integer(r,"btw_sk_rr"+k,s.resetCost[i]))return false;for(int c=0;c<9;++c)if(!integer(r,"btw_sk_mk"+std::to_string(c+1)+"_"+k,s.masteryCost[c][i]))return false;for(int n=0;n<31;++n)if(!integer(r,"btw_sk_sk"+std::to_string(n+1)+"_"+k,s.skillCost[n][i]))return false;for(int n=0;n<6;++n)if(!integer(r,"btw_sk_gk"+std::to_string(n+1)+"_"+k,s.commonCost[n][i]))return false;}

 for(int n=0;n<9;++n){
  const auto id=std::to_string(n+1);int value=0;
  if(!r("btw_sk_g"+id,value)){if(n<6)return false;continue;}
  if(value<0||value>(n==3?5:commonMax[n]))return false;
  s.common[n]=value;s.commonAvailable[n]=true;
  if(n>=6)for(int i=0;i<5;++i)if(!integer(r,"btw_sk_gk"+id+"_"+std::to_string(i+1),s.commonCost[n][i]))return false;
 }

 if(!text(r,"btw_sk_si",72,s.signId)||!text(r,"btw_sk_sd",180,s.signDescription))return false;
 integer(r,"btw_sk_quote",s.quote);integer(r,"btw_sk_quoteprice",s.quotePrice);integer(r,"btw_sk_tradepay",s.tradePay);integer(r,"btw_sk_signrev",s.signRevision,0,8388607);integer(r,"btw_sk_signkind",s.signKind,0,3);s.ready=true;out=std::move(s);return true;}
struct ForgeState {Profile profile;int nonce=0,serial=0,status=0,revision=0,handToken=0,handPage=0,handPages=1,spellPage=0,spellPages=1;std::array<std::string,6>handIds{},spellIds{},spellNames{};};
inline bool readForge(const Read&r,ForgeState&out){ForgeState f;Profile&p=f.profile;int protocol=0,enabled=0,size=0,learned=0,spcount=0;if(!integer(r,"btw_sf_protocol",protocol,9,9)||!integer(r,"btw_sf_nonce",f.nonce)||!integer(r,"btw_sf_serial",f.serial)||!integer(r,"btw_sf_status",f.status)||!integer(r,"btw_sf_revision",f.revision)||!integer(r,"btw_sf_enabled",enabled,0,1)||!integer(r,"btw_sf_projectiles",p.projectiles,1,10)||!integer(r,"btw_sf_maxprojectiles",p.maxProjectiles,1,10)||!integer(r,"btw_sf_spread",p.spread,0,40)||!integer(r,"btw_sf_speed",p.speed,100,300)||!integer(r,"btw_sf_size",size,100,100)||!integer(r,"btw_sf_learned",learned,0,10)||!integer(r,"btw_sf_homing",p.homing,0,1)||!integer(r,"btw_sf_ricochet",p.ricochet,0,3)||!integer(r,"btw_sf_split",p.split,0,3)||!integer(r,"btw_sf_chain",p.chain,0,3)||!integer(r,"btw_sf_castspeed",p.castSpeed,100,300)||!integer(r,"btw_sf_droptop",p.dropTop,0,1)||!Wire::speedValid(p.speed)||!(Wire::castSpeedValid(p.castSpeed)||Wire::speedValid(p.castSpeed))||p.projectiles>p.maxProjectiles)return false;
 if(!integer(r,"btw_sf_spellpage",f.spellPage,0,100000)||!integer(r,"btw_sf_spellpages",f.spellPages,1,100000)||!integer(r,"btw_sf_spellcount",spcount,0,100000)||f.spellPage>=f.spellPages||f.spellPages!=(spcount?(spcount+5)/6:1)||!text(r,"btw_sf_sel",180,p.primary)||!text(r,"btw_sf_secondary",180,p.secondary))return false;
 for(int i=0;i<6;++i){auto k=std::to_string(i+1);if(!text(r,"btw_sf_sp"+k,180,f.spellNames[i])||!text(r,"btw_sf_spid"+k,180,f.spellIds[i]))return false;}
 int hp=0,he=0,hcount=0,hr=0,hl=0;bool hands=integer(r,"btw_sf_handprotocol",hp,1,1)&&integer(r,"btw_sf_handenabled",he,0,1)&&integer(r,"btw_sf_handtoken",f.handToken,1,10000000)&&integer(r,"btw_sf_handpage",f.handPage,0,100000)&&integer(r,"btw_sf_handpages",f.handPages,1,100000)&&integer(r,"btw_sf_handcount",hcount,0,100000)&&f.handPage<f.handPages&&f.handPages==(hcount?(hcount+5)/6:1)&&integer(r,"btw_sf_handrightchance",hr,0,100)&&integer(r,"btw_sf_handleftchance",hl,0,100);
 if(hands&&he){if(!text(r,"btw_sf_handright",180,p.right)||!text(r,"btw_sf_handleft",180,p.left))return false;for(int i=0;i<6;++i)if(!text(r,"btw_sf_hpid"+std::to_string(i+1),180,f.handIds[i]))return false;}
 if(!hands){f.handToken=f.handPage=0;f.handPages=1;}p.ready=true;p.enabled=enabled!=0;p.handEnabled=hands&&he;out=std::move(f);return true;}
inline int level(const State&s,int c,int n){return s.ready&&c>=1&&c<=9&&n>=1&&n<=Catalog::skillCounts[c-1]&&!Catalog::skillDisabled[c-1][n-1]?std::clamp(s.levels[c-1][n-1],0,Catalog::skillMaxLevels[c-1][n-1]):0;}
// Use one enumeration for the actual paged UI and host parity tests. Keep
// original server numbering even when a retired node is intentionally hidden.
inline bool visibleNode(int c,int n){return c>=1&&c<=9&&n>=1&&n<=Catalog::skillCounts[c-1]&&!Catalog::skillHidden81[c-1][n-1]&&!Catalog::skillDisabled[c-1][n-1];}
// All 31 ranks are sent even on older servers. The active mask only
// advertises nodes the server actually implements.
inline bool supportedNode(const State& s,int c,int n)
{
 return visibleNode(c,n) && ((c!=4 || n!=28) || (s.activeMasks[3] & (1u<<27)));
}
struct MenuNodes {
 std::array<int,31> ids{};int count=0;
 int pages(int slots)const{slots=std::clamp(slots,1,31);return std::max(1,(count+slots-1)/slots);}
 int pageOf(int id,int slots)const{for(int i=0;i<count;++i)if(ids[i]==id)return i/std::clamp(slots,1,31);return -1;}
 int first(int page,int slots)const{const int i=std::clamp(page,0,pages(slots)-1)*std::clamp(slots,1,31);return i<count?ids[i]:-1;}
};
inline MenuNodes menuNodes(const State&s,int c,bool common){MenuNodes out;if(common){for(int i=0;i<9;++i)if(i!=2&&s.commonAvailable[i])out.ids[out.count++]=i;}else if(c>=1&&c<=9){for(int n=1;n<=Catalog::skillCounts[c-1];++n)if(supportedNode(s,c,n))out.ids[out.count++]=n;}return out;}
inline bool weavingNode(int c,int n){return c>=1&&c<=9&&n>0&&Catalog::weavingNodes[c-1]==n;}
inline int choiceIndex(int page,int pages,int slot){return page>=0&&pages>=1&&page<pages&&page<100000&&slot>=0&&slot<6?page*6+slot+1:0;}
template<class Usable> inline bool choiceAvailable(const std::array<std::string,6>&ids,int page,int pages,int slot,bool unlocked,const Usable&usable){
 return unlocked&&choiceIndex(page,pages,slot)&&!ids[slot].empty()&&usable(ids[slot]);
}
inline bool weaving(const State&s){return s.current>=1&&s.current<=9&&weavingNodes[s.current-1]>0&&level(s,s.current,weavingNodes[s.current-1])>=5;}
inline bool active(const State&s,int c,int n){return c>=1&&c<=9&&n>=1&&n<=31&&(s.activeMasks[c-1]&(1u<<(n-1)));}
inline const char* blocked(const State&s,int c,int n,bool pending){if(!s.ready)return "Синхронизация с сервером…";if(c<1||c>9||n<1||n>Catalog::skillCounts[c-1])return "Пустой слот.";if(!supportedNode(s,c,n))return "Умение отключено.";if(s.status==27)return "Подтвердите предыдущее действие.";if(pending)return "Ожидание сервера…";if(c!=s.current)return "Это другой класс.";if(s.levels[c-1][n-1]>=Catalog::skillMaxLevels[c-1][n-1])return "Максимальный уровень.";if(s.points<Catalog::skillPointCosts[c-1][n-1])return Catalog::skillPointCosts[c-1][n-1]==5?"Нужно 5 свободных очков навыков.":"Нужно свободное очко навыка.";return nullptr;}
inline bool costsEnough(const std::array<int,5>& need,const std::array<int,5>& resources){for(size_t i=0;i<need.size();++i)if(need[i]>resources[i])return false;return true;}
inline const char* masteryBlocked(const State&s,int c,bool pending){if(!s.ready)return "Синхронизация с сервером…";if(c<1||c>9)return "Неизвестный класс.";if(s.status==27||pending)return "Ожидание ответа сервера…";if(s.current&&s.current!=c)return "Это другой класс.";if(!s.current&&s.mastery[c-1]>0)return "Требуется синхронизация класса.";if(s.mastery[c-1]>=10)return "Максимальный уровень.";return s.points<1?"Нужно свободное очко навыка.":nullptr;}
inline const char* commonBlocked(const State&s,int n,bool pending){if(!s.ready||n<0||n>=9||!s.commonAvailable[n])return "Синхронизация с сервером…";if(n==2||n==3)return "Этот навык недоступен для улучшения.";if(n==8&&s.current==9)return "Алхимик изучает Высшую алхимию.";if(s.status==27||pending)return "Ожидание ответа сервера…";if(s.common[n]>=commonMax[n])return "Максимальный уровень.";if(n==0){if(s.tradePay!=135||s.commonCost[0][0]<=0)return "Требуется серверный модуль 216.";return s.resources[0]<s.commonCost[0][0]?"Недостаточно Дрейков.":nullptr;}return s.points<1?"Нужно свободное очко навыка.":nullptr;}
inline bool canActivate(const State&s,int c,int n,bool pending){
 if(!s.ready||pending||s.status==27||s.current!=c||!supportedNode(s,c,n))return false;
 return active(s,c,n)&&Catalog::skillActive[c-1][n-1]&&!Catalog::skillBookOnly[c-1][n-1]&&level(s,c,n)>=Catalog::skillActivationLevel[c-1][n-1];
}
inline bool canSelectBook(const State&s,int c,int n,bool pending){
 // Hand weaving is a chooser, not a normal cast. Its generated carrier must
 // never replace the equipped spell when the server hasn't unlocked both hands.
 if(!s.ready||pending||s.status==27||s.current!=c||!supportedNode(s,c,n)||weavingNode(c,n))return false;
 return Catalog::skillBookCast[c-1][n-1]&&level(s,c,n)>=Catalog::skillActivationLevel[c-1][n-1];
}
inline std::string rankedCastId(int c,int n,int rank){
 if(c<1||c>9||n<1||n>Catalog::skillCounts[c-1]||rank<1||rank>Catalog::skillMaxLevels[c-1][n-1]||Catalog::skillDisabled[c-1][n-1]||!Catalog::skillBookCast[c-1][n-1])return {};
 const char* summon=Catalog::summonIds[c-1][n-1];if(*summon)return summon;
 return std::string(Catalog::castIds[c-1][n-1])+"_"+roman[rank-1];
}
inline std::string masterySpellId(int c,int rank){
 if(c<1||c>9||rank<1||rank>10)return {};
 if(rank==1&&!masteryRomanAtOne[c-1])return masteryStems[c-1];
 return std::string(masteryStems[c-1])+"_"+roman[rank-1];
}
// Authoritative 216 combat word; bit 13 is specific to registered summons.
// Older words (without the new marker) still decode while newer readers also
// recognize the epoch-tagged summoned actor's doubled critical parameters.
inline bool decodeCombatWord(int packed,bool playerKind,CombatLevels& out){
 if(packed<0||packed>16383)return false;
 int chance=packed&15,power=(packed>>4)&15,speed=(packed>>8)&15;
 const bool dual=(packed&4096)!=0,summon=(packed&8192)!=0;
 if(chance>10||power>10||speed>10|| (playerKind&&(speed||dual||summon)))return false;
 out.chance=chance;out.power=power;out.attackSpeed=speed;out.dual=dual;out.summonCritical=!playerKind&&summon;return true;
}
inline bool offenseValid(int packed){
 if(packed<0||packed>43690)return false;
 for(int i=0;i<4;++i)if(((packed>>(4*i))&15)>10)return false;
 return true;
}
inline std::string playerSuffix(const std::string&n){if(n.empty()||n.size()>192||n.find('\0')!=std::string::npos)return {};uint64_t a=1,b=7;for(unsigned char c:n){a=(a*131+c)%2147483647;b=(b*137+c)%2147483647;}return "p"+std::to_string(a)+"_"+std::to_string(b);}
inline uint32_t nameHash(const std::string&s){uint32_t h=2166136261u;for(size_t i=0;i<s.size()&&i<240;++i){unsigned char c=s[i];if(c>='A'&&c<='Z')c+=32;h=(h^c)*16777619u;}return h%8388607u+1;}
inline float trapRadius(int l){return 20.f+40.f*float(std::clamp(l,1,10)-1)/9.f;} inline float trapScale(int l){return 2.f+1.2f*float(std::clamp(l,1,10)-1)/9.f;}
/* Strict record-ID grammar, no locale/atof or substring match. Up to three
 * fractional digits; rank1..5 becomes the nearest skill level2..10. */
inline unsigned boss_rank83(const char*s,unsigned n){
 if(!s||n<6||n>192)return 0;
 const char p[]="tier_";for(unsigned i=0;i<5;i++){unsigned c=(unsigned char)s[i];if(c>='A'&&c<='Z')c+=32;if(c!=(unsigned char)p[i])return 0;}
 unsigned i=5,whole=0,digits=0,frac=0,scale=1;
 while(i<n&&s[i]>='0'&&s[i]<='9'){if(++digits>1)return 0;whole=whole*10u+(unsigned)(s[i++]-'0');}
 if(!digits||whole<1||whole>5)return 0;
 if(i<n&&s[i]=='.'){
  ++i;digits=0;while(i<n&&s[i]>='0'&&s[i]<='9'){if(++digits>3)return 0;frac=frac*10u+(unsigned)(s[i++]-'0');scale*=10u;}
  if(!digits)return 0;
 }
 if(i<n&&s[i]!='_')return 0;
 if(i<n&&i+1==n)return 0;
 unsigned rank=whole*1000u+frac*(1000u/scale);return rank>=1000&&rank<=5000?rank:0;
}
inline unsigned boss_level83(unsigned rank){return rank<1000||rank>5000?0u:(rank*2u+500u)/1000u;}
inline unsigned boss_volley83(unsigned level){return level<2||level>10?1u:1u+level/2u;}
inline unsigned boss_tier3_83(unsigned level){return level<3?0u:level>=8?3u:level>=5?2u:1u;}
inline float boss_red83(unsigned level,unsigned ageMs){
 if(level<2||level>10)return 0.f;
 /* Slow triangle pulse, smoothed; no rapid flash and no accumulated alpha. */
 float t=(float)(ageMs%2400u)/1200.f;if(t>1.f)t=2.f-t;t=t*t*(3.f-2.f*t);
 return(.055f+.008f*(float)level)+(.045f+.003f*(float)level)*t;
}

inline int bossLevel(const std::string&id){return (int)boss_level83(boss_rank83(id.data(),(unsigned)id.size()));}
}}}
