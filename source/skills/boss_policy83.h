#ifndef BTW_BOSS_POLICY83_H
#define BTW_BOSS_POLICY83_H
/* Strict record-ID grammar, no locale/atof or substring match. Up to three
 * fractional digits; rank1..5 becomes the nearest skill level2..10. */
static unsigned boss_rank83(const char*s,unsigned n){
 if(!s||n<6||n>192)return 0;
 const char p[]="tier_";for(unsigned i=0;i<5;i++){unsigned c=(unsigned char)s[i];if(c>='A'&&c<='Z')c+=32;if(c!=(unsigned char)p[i])return 0;}
 unsigned i=5,whole=0,digits=0,frac=0,scale=1;
 while(i<n&&s[i]>='0'&&s[i]<='9'){if(++digits>1)return 0;whole=whole*10u+(unsigned)(s[i++]-'0');}
 if(!digits||whole<1||whole>5)return 0;
 if(i<n&&s[i]=='.'){
  ++i;digits=0;while(i<n&&s[i]>='0'&&s[i]<='9'){if(++digits>3)return 0;frac=frac*10u+(unsigned)(s[i++]-'0');scale*=10u;}
  if(!digits)return 0;
 }
 if(i<n&&(s[i]!='_'||i+1==n))return 0;
 unsigned rank=whole*1000u+frac*(1000u/scale);return rank>=1000&&rank<=5000?rank:0;
}
static unsigned boss_level83(unsigned rank){return rank<1000||rank>5000?0u:(rank*2u+500u)/1000u;}
/* Event records use RB_tier_* and W_tier_*. Extend the smith ability
 * independently of the original boss auras and projectile bonuses. */
static unsigned boss_ability_rank178(const char *id,unsigned n){
 if(!id||n>192)return 0;
 if(n>3&&(id[0]=='r'||id[0]=='R')&&(id[1]=='b'||id[1]=='B')&&id[2]=='_')return boss_rank83(id+3,n-3);
 if(n>2&&(id[0]=='w'||id[0]=='W')&&id[1]=='_')return boss_rank83(id+2,n-2);
 return boss_rank83(id,n);
}
static unsigned boss_volley83(unsigned level){return level<2||level>10?1u:1u+level/2u;}
static unsigned boss_tier3_83(unsigned level){return level<3?0u:level>=8?3u:level>=5?2u:1u;}
static float boss_red83(unsigned level,unsigned ageMs){
 if(level<2||level>10)return 0.f;
 /* Slow triangle pulse, smoothed; no rapid flash and no accumulated alpha. */
 float t=(float)(ageMs%2400u)/1200.f;if(t>1.f)t=2.f-t;t=t*t*(3.f-2.f*t);
 return(.055f+.008f*(float)level)+(.045f+.003f*(float)level)*t;
}
#endif
