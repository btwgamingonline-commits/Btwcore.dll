#ifndef BTW_AUCTION_ITEM_RECORDS95_H
#define BTW_AUCTION_ITEM_RECORDS95_H
/* Read-only, exact MSVC release ESMStore ABI. All offsets are verified against
 * the shipped EXE and official TES3MP headers. No Class/native item calls. */
typedef struct{unsigned type,store,name,icon,enchant,id,bytes;}APSchema95;
static const APSchema95 apSchemas95[]={
 {0x50414557,0x800,0x40,0x80,0xa0,0x20,0xe0},
 {0x4f4d5241,0x0c0,0x50,0x90,0xd0,0x30,0xf0},
 {0x544f4c43,0x200,0x48,0x88,0xa8,0x28,0xe8},
 {0x48434c41,0x040,0x30,0x70,0,0x10,0xc8},
 {0x41505041,0x080,0x90,0x50,0,0x10,0xb0},
 {0x52474e49,0x400,0x58,0x98,0,0x38,0xd8},
 {0x4353494d,0x540,0x30,0x70,0,0x10,0xb0},
 {0x4b4f4f42,0x140,0x18,0x58,0x98,0xd8,0xf8},
 {0x4847494c,0x4c0,0x98,0x78,0,0xb8,0xd8},
 {0x4b434f4c,0x500,0x30,0x70,0,0x10,0xb0},
 {0x424f5250,0x5c0,0x30,0x70,0,0x10,0xb0},
 {0x41504552,0x680,0x30,0x70,0,0x10,0xb0}
};
static int apCmp95(const char*a,const char*b){
 for(unsigned i=0;i<=160u;i++){unsigned char x=a[i],y=b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y?-1:1;if(!x)return 0;}return 2;
}
static const BYTE*apTree95(const void*map,const char*id){
 if(!apRead80(map,8))return 0;const BYTE*head=*(BYTE*const*)map;
 if(!apRead80(head,0x20))return 0;const BYTE*node=*(BYTE*const*)(head+8);
 for(unsigned budget=0;budget<256;budget++){
  if(node==head||!apRead80(node,0x40)||node[0x19])return 0;
  if(((const APString80*)(node+0x20))->size>160u)return 0;
  char key[161];if(!apCopy80(key,sizeof(key),(const APString80*)(node+0x20)))return 0;
  int cmp=apCmp95(id,key);if(!cmp)return node+0x40;if(cmp==2)return 0;
  node=*(BYTE*const*)(node+(cmp<0?0:0x10));
 }return 0;
}
static const BYTE*apStore95(void*world,unsigned offset,const char*id){
 const BYTE*store=(const BYTE*)world+0x28+offset;
 const BYTE*r=apTree95(store+0x30,id);return r?r:apTree95(store+8,id);
}
static unsigned apRecord95(void*world,const char*id){
 const BYTE*p=apTree95((const BYTE*)world+0x28+0x9f8,id);unsigned type=0;
 if(p&&apRead80(p,4))memcpy(&type,p,4);return type;
}
static const APSchema95*apSchema95(unsigned type){for(unsigned i=0;i<sizeof(apSchemas95)/sizeof(*apSchemas95);i++)if(apSchemas95[i].type==type)return apSchemas95+i;return 0;}
static const BYTE*apItem95(void*world,const char*id,const APSchema95**out){
 const APSchema95*s=apSchema95(apRecord95(world,id));if(!s)return 0;
 const BYTE*r=apStore95(world,s->store,id);char actual[161];
 if(!apRead80(r,s->bytes)||!apCopy80(actual,sizeof(actual),(const APString80*)(r+s->id))||apCmp95(id,actual))return 0;
 *out=s;return r;
}
static int apInt95(const BYTE*r,unsigned off){int v;memcpy(&v,r+off,4);return v;}
static unsigned apShort95(const BYTE*r,unsigned off){unsigned short v;memcpy(&v,r+off,2);return v;}
static float apFloat95(const BYTE*r,unsigned off){float v;memcpy(&v,r+off,4);return v==v&&v>=0.f&&v<1.e8f?v:0.f;}
static void apAppend95(char*out,size_t cap,const char*text){
 size_t used=strlen(out),n=strlen(text);if(used>=cap-1)return;if(n>cap-used-1)n=cap-used-1;
 while(text[n]&&n&&((BYTE)text[n]&0xc0)==0x80)n--;memcpy(out+used,text,n);out[used+n]=0;
}
static void apLine95(BAItem*it,const char*text){
 size_t used=strlen(it->stats),n=strlen(text),gap=used?1u:0u;
 /* Append complete lines only: never truncate a GMST tag at the buffer end. */
 if(used+gap+n>=sizeof(it->stats))return;
 if(gap)it->stats[used++]='\n';memcpy(it->stats+used,text,n+1u);
}
static void apNumber95(BAItem*it,const char*label,int value){char s[160];_snprintf(s,sizeof(s),"%s: %d",label,value);s[sizeof(s)-1]=0;apLine95(it,s);}
static void apDecimal95(BAItem*it,const char*label,float value){char s[160];_snprintf(s,sizeof(s),"%s: %.3g",label,(double)value);s[sizeof(s)-1]=0;apLine95(it,s);}
static void apCondition95(BAItem*it,int max){if(max<=0||max>100000000)return;int v=it->charge<0?max:it->charge;if(v>max)v=max;char s[100];_snprintf(s,sizeof(s),"#{sCondition}: %d/%d",v,max);s[sizeof(s)-1]=0;apLine95(it,s);}
typedef struct{short effect;signed char skill,attribute;int range,area,duration,min,max;}APEffect95;
_Static_assert(sizeof(APEffect95)==24,"TES3 ENAM is24 bytes");
#include "effect_labels95.h"
static void apEffectsDetailed126(BAItem*it,const APVector80*v,int constant,int potion,BAEffect126*rows,unsigned*count){
 if(!apRead80(v,sizeof(*v)))return;uintptr_t b=(uintptr_t)v->begin,e=(uintptr_t)v->end,c=(uintptr_t)v->capacity;
 if(!b||e<b||c<e||e-b>64u*sizeof(APEffect95)||(e-b)%sizeof(APEffect95)||!apRead80((void*)b,e-b?e-b:1))return;
 const APEffect95*list=(const APEffect95*)b;
 static const char*attributes[]={"Сила","Интеллект","Сила воли","Ловкость","Скорость","Выносливость","Привлекательность","Удача"};
 static const char*skills[]={"Блокирование","Кузнец","Средние доспехи","Тяжёлые доспехи","Дробящее оружие","Длинные клинки","Секиры","Копья","Атлетика","Зачарование","Разрушение","Изменение","Иллюзия","Колдовство","Мистицизм","Восстановление","Алхимия","Бездоспешный бой","Взлом","Скрытность","Акробатика","Лёгкие доспехи","Короткие клинки","Меткость","Торговля","Красноречие","Рукопашный бой"};
 for(unsigned i=0;i<(e-b)/sizeof(*list);i++){
  APEffect95 f;memcpy(&f,list+i,sizeof(f));if(f.effect<0||f.effect>=143){apLine95(it,"Неизвестный эффект");continue;}
  unsigned flags=apEffectFlags95[f.effect];char line[256],part[100];line[0]=0;apAppend95(line,sizeof(line),apEffectLabels95[f.effect]);
  if((flags&2)&&f.attribute>=0&&f.attribute<8){apAppend95(line,sizeof(line)," (");apAppend95(line,sizeof(line),attributes[f.attribute]);apAppend95(line,sizeof(line),")");}
  if((flags&1)&&f.skill>=0&&f.skill<27){apAppend95(line,sizeof(line)," (");apAppend95(line,sizeof(line),skills[f.skill]);apAppend95(line,sizeof(line),")");}
  if(!(flags&8)&&f.min>=0&&f.max>=f.min&&f.max<=100000000){
   const char*unit=f.effect==84?" × INT":f.effect==59||(f.effect>=64&&f.effect<=66)?" фт":f.effect==118||f.effect==119?" ур.":(f.effect>=28&&f.effect<=36)||(f.effect>=90&&f.effect<=99)||f.effect==40||f.effect==47||f.effect==57||f.effect==68?"%":" пт";
   _snprintf(part,sizeof(part)," %d–%d%s",f.min,f.max,unit);part[sizeof(part)-1]=0;apAppend95(line,sizeof(line),part);
  }
  if(!constant&&!(flags&4)&&f.duration>0&&f.duration<=100000000){_snprintf(part,sizeof(part)," на %d с",f.duration);part[sizeof(part)-1]=0;apAppend95(line,sizeof(line),part);}
  if(!constant&&f.area>0&&f.area<=100000000){_snprintf(part,sizeof(part),"; область %d фт",f.area);part[sizeof(part)-1]=0;apAppend95(line,sizeof(line),part);}
  if(!constant&&!potion)apAppend95(line,sizeof(line),f.range==0?"; на себя":f.range==1?"; касанием":f.range==2?"; на цель":"");
  unsigned at=(unsigned)strlen(it->stats);
  apLine95(it,line);
  if(rows&&*count<BA_EFFECT_MAX126&&it->stats[at])
   rows[(*count)++]=(BAEffect126){at+(at!=0),(unsigned)f.effect};
 }
}
static void apEffects95(BAItem*it,const APVector80*v,int constant,int potion){apEffectsDetailed126(it,v,constant,potion,0,0);}
static void apEnchant95(BAItem*it,const BYTE*record,const APSchema95*s,void*world,BAEffect126*rows,unsigned*count){
 if(!s->enchant)return;char id[161];if(!apCopy80(id,sizeof(id),(const APString80*)(record+s->enchant))||!id[0])return;
 const BYTE*e=apStore95(world,0x340,id);if(!apRead80(e,72))return;int type=apInt95(e,0x20),charge=apInt95(e,0x28);if(type<0||type>3)return;
 const char*labels[]={"#{sItemCastOnce}","#{sItemCastWhenStrikes}","#{sItemCastWhenUsed}","#{sItemCastConstant}"};apLine95(it,labels[type]);
 apEffectsDetailed126(it,(const APVector80*)(e+0x30),type==3,0,rows,count);
 if((type==1||type==2)&&charge>=0){double remaining=it->enchantmentCharge;int current=remaining<0?charge:remaining==remaining&&remaining<=charge&&remaining>=0?(int)remaining:charge;char text[96];_snprintf(text,sizeof(text),"#{sCharges}: %d/%d",current,charge);text[sizeof(text)-1]=0;apLine95(it,text);}
}
static void apStatsDetailed126(BAItem*it,const BYTE*r,const APSchema95*s,void*world,BAEffect126*rows,unsigned*count){
 unsigned weight=0,value=4;it->stats[0]=0;char text[200];
 switch(s->type){
 case 0x50414557:{unsigned type=apShort95(r,8);const char*types[]={"Короткий клинок","Длинный клинок, одноручный","Длинный клинок, двуручный","Дробящее, одноручное","Дробящее, двуручное","Дробящее, двуручное","Копьё","Секира, одноручная","Секира, двуручная","Лук","Арбалет","Метательное","Стрела","Болт"};
  if(type<14)apLine95(it,types[type]);
  if(type<9){const char*labels[]={"#{sChop}","#{sSlash}","#{sThrust}"};for(unsigned i=0;i<3;i++){_snprintf(text,sizeof(text),"%s: %u–%u",labels[i],r[22+2*i],r[23+2*i]);text[sizeof(text)-1]=0;apLine95(it,text);}}
  else{unsigned mult=type==11?2:1;_snprintf(text,sizeof(text),"#{sAttack}: %u–%u",r[22]*mult,r[23]*mult);text[sizeof(text)-1]=0;apLine95(it,text);}
  if(type<11)apCondition95(it,(int)apShort95(r,10));
  if(type<12){apDecimal95(it,"Скорость атаки",apFloat95(r,12));apDecimal95(it,"Досягаемость",apFloat95(r,16));}break;}
 case 0x4f4d5241:weight=4;value=8;apNumber95(it,"Базовая защита",apInt95(r,20));apCondition95(it,apInt95(r,12));break;
 case 0x544f4c43:weight=4;value=8;apNumber95(it,"#{sValue}",(int)apShort95(r,8));break;
 case 0x41505041:weight=8;value=12;apDecimal95(it,"Качество",apFloat95(r,4));break;
 case 0x4b434f4c:case 0x424f5250:apDecimal95(it,"Качество",apFloat95(r,8));apCondition95(it,apInt95(r,12));break;
 case 0x41504552:apDecimal95(it,"Качество",apFloat95(r,12));apCondition95(it,apInt95(r,8));break;
 case 0x4847494c:apNumber95(it,"Длительность горения, с",apInt95(r,8));break;
 case 0x52474e49:apLine95(it,"Эффекты ингредиента зависят от навыка Алхимия");break;
 default:break;
 }
 apDecimal95(it,"#{sWeight}",apFloat95(r,weight));if(s->type!=0x544f4c43)apNumber95(it,"#{sValue}",apInt95(r,value));
 if(s->type==0x48434c41)apEffectsDetailed126(it,(const APVector80*)(r+0xb0),0,1,rows,count);
 apEnchant95(it,r,s,world,rows,count);
 if(it->soul[0]){apLine95(it,"Душа:");apLine95(it,it->soul);}
}
static void apStats95(BAItem*it,const BYTE*r,const APSchema95*s,void*world){apStatsDetailed126(it,r,s,world,0,0);}
#endif
