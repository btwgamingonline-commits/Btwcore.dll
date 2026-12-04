#ifndef BTW_COMBAT_PROTOCOL_H
#define BTW_COMBAT_PROTOCOL_H
/* CB5 uses the existing MELEE attackAnimation string. All peers need RC5.
   L/R = single; l/r = paired visual with this packet's actual damage hand.
   The remainder is the exact equipped weapon record ID; never spawn a missing weapon. */
#include "combat_throw_phase.h"
typedef struct {
 int hand,paired;char kind[32],weapon[256];unsigned speedPercent;
 unsigned throwPhase,throwPoint,throwSequence;
 unsigned asyncType,asyncPhase,asyncDamage;
 unsigned smithLevel102;float smithPoint102[3];
} CombatTag;
static int combat_parse_tag(const char *s,CombatTag *o){
 if(!s)return 0;
 for(int i=0;i<4;i++)if(s[i]!="cb5:"[i])return 0;
 memset(o,0,sizeof(*o));char h=s[4];if(!h||s[5]!=':')return -1;
 if(h!='L'&&h!='R'&&h!='l'&&h!='r')return -1;
 o->hand=(h=='L'||h=='l')?2:1;o->paired=(h=='l'||h=='r');
 const char *k=s+6,*id=0;size_t n=0;
 while(k[n]&&k[n]!=':'&&n+1<sizeof(o->kind))n++;
 if(k[n]!=':'||n>=sizeof(o->kind))return -1;
 memcpy(o->kind,k,n);o->kind[n]=0;
 o->speedPercent=100u;
 if(n>4&&!memcmp(o->kind,"sa",2)){
  const char*p=o->kind+2;if(o->hand!=1||o->paired||!combat_throw_uint(&p,10,&o->smithLevel102)||!o->smithLevel102||*p++!='@')return -1;
  for(unsigned i=0;i<3;i++){int negative=*p=='-';if(negative)p++;unsigned v=0;if(!combat_throw_uint(&p,8000000,&v))return -1;o->smithPoint102[i]=negative?-(float)v:(float)v;if(i<2&&*p++!=',')return -1;}
  if(*p)return -1;memcpy(o->kind,"smith102",9);
 }else if(n>4&&!memcmp(o->kind,"ap",2)){
  const char *p=o->kind+2;CombatThrowEvent value={0};
  if(!combat_throw_uint(&p,3,&o->asyncType)||*p++!='.'||!combat_throw_uint(&p,8,&value.phase)||!value.phase||value.phase==6||*p++!='@'||
     !combat_throw_uint(&p,10000,&value.speed)||!value.speed||*p++!='@'||!combat_throw_uint(&p,1000,&value.point)||*p++!='@'||
     !combat_throw_uint(&p,65535,&value.sequence)||!value.sequence||*p)return -1;
  o->asyncPhase=value.phase;o->speedPercent=value.speed;o->throwPoint=value.point;o->throwSequence=value.sequence;memcpy(o->kind,"action",7);
 }else if(n>1&&o->kind[n-1]=='!'){
  o->kind[n-1]=0;o->asyncDamage=1;if(strcmp(o->kind,"chop")&&strcmp(o->kind,"slash")&&strcmp(o->kind,"thrust"))return -1;
 }
 /* RC32 throw cues carry the actual native Animation::play speed. Legacy
    "throw" remains 100%; the bounded optional form is "throw@1..10000". */
 CombatThrowEvent event;int phase=combat_throw_decode(o->kind,&event);
 if(phase<0)return -1;
 if(phase){
  if(o->hand!=2)return -1;
  o->throwPhase=event.phase;o->throwPoint=event.point;o->throwSequence=event.sequence;
  o->speedPercent=event.speed;memcpy(o->kind,"throw",6);
 }else if(n>6&&!memcmp(o->kind,"throw@",6)){
  unsigned speed=0;
  for(size_t i=6;i<n;i++){if(k[i]<'0'||k[i]>'9')return -1;speed=speed*10u+(unsigned)(k[i]-'0');if(speed>10000u)return -1;}
  if(!speed)return -1;
  o->speedPercent=speed;memcpy(o->kind,"throw",6);
 }
 if(strcmp(o->kind,"chop")&&strcmp(o->kind,"slash")&&strcmp(o->kind,"thrust")&&
    strcmp(o->kind,"blockstart")&&strcmp(o->kind,"blockend")&&
    strcmp(o->kind,"fxc")&&strcmp(o->kind,"fxs")&&strcmp(o->kind,"fxt")&&strcmp(o->kind,"fxg")&&strcmp(o->kind,"fxend")&&strcmp(o->kind,"fxi")&&strcmp(o->kind,"fxb")&&strcmp(o->kind,"fxm")&&
    strcmp(o->kind,"smith102")&&strcmp(o->kind,"b83throw")&&strcmp(o->kind,"throw")&&strcmp(o->kind,"ready")&&strcmp(o->kind,"action"))return -1;
 if((!strcmp(o->kind,"fxg")||!strcmp(o->kind,"fxend"))&&(o->hand!=2||o->paired))return -1;
 if((!strcmp(o->kind,"fxc")||!strcmp(o->kind,"fxs")||!strcmp(o->kind,"fxt")||!strcmp(o->kind,"fxi")||!strcmp(o->kind,"fxb")||!strcmp(o->kind,"fxm"))&&o->paired)return -1;
 id=k+n+1;n=0;while(id[n]&&n<sizeof(o->weapon))n++;
 if(!n||n>=sizeof(o->weapon))return -1;
 memcpy(o->weapon,id,n+1);return 1;
}
#endif
