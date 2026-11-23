#ifndef BTW_TRAP_SOUND131_H
#define BTW_TRAP_SOUND131_H
typedef struct{unsigned token,pulse;int seen;ULONGLONG last;}TrapSound131;
static TrapSound131 tvSoundHistory131[96];
static void tvSoundReset131(void){memset(tvSoundHistory131,0,sizeof(tvSoundHistory131));}
/* Native World::feetToGameUnits rounds UnitsPerFoot to 22. */
static unsigned tvAudible132(const float*p,const float*listener){
 if(!listener)return 0;
 float x=p[0]-listener[0],y=p[1]-listener[1],z=p[2]-listener[2];
 const float radius2=6600.f*6600.f;float d2=x*x+y*y+z*z;
 if(!(d2<radius2))return 0;
 return (unsigned)(65535.f*(1.f-d2/radius2)+.5f);
}
static void tvSoundUpdate131(const TrapView96*t,const float*listener,unsigned flags,int currentSnapshot,unsigned probe,ULONGLONG now){
 TrapSound131*entry=0,*oldest=tvSoundHistory131;
 for(unsigned j=0;j<96;j++){
  TrapSound131*q=tvSoundHistory131+j;
  if(q->token==t->token){entry=q;break;}
  if(!q->token||q->last<oldest->last)oldest=q;
 }
 if(!entry){entry=oldest;*entry=(TrapSound131){t->token,0,0,now};}
 unsigned gain=tvAudible132(t->pos,listener);
 unsigned life=30000u+(15000u*(t->level-1u)+8u)/9u;
 unsigned left=(unsigned)(t->expires-now);
 int fresh=left<=life+1&&left+1500u>=life;
 int own=t->token==probe;
 /* Server flags are only hints for newly observed events. The established
  * token and pulse sequence also works if flags are lost/coalesced. */
 if(gain&&(!entry->seen)&&(own||(currentSnapshot&&(fresh||(flags&1)))))BTWAudio119_TrapAt132(gain);
 if(gain&&t->pulse>entry->pulse&&((entry->seen&&currentSnapshot)||
     ((currentSnapshot||own)&&((flags&2)||(fresh&&t->pulse==1)))))BTWAudio119_TrapTriggerAt132(t->kind,gain);
 entry->seen=1;if(t->pulse>entry->pulse)entry->pulse=t->pulse;entry->last=now;
}
#endif
