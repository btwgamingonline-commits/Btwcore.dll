#ifndef BTW_CURSE_FX101_H
#define BTW_CURSE_FX101_H
#ifndef CURSE101_NATIVE
#define CURSE101_NATIVE(T,R) ((T)(host+(R)))
#endif
typedef struct{unsigned r,m,player,kind;ULONGLONG expires;}Curse101;
static Curse101 curse101[32];static unsigned curseCount101;static int curseRev101,curseEpoch101;
static ULONGLONG cursePoll101;
int BTWSkills_CurseKind101(const void*ptr){
 if(!host||!enabled||!readable(ptr,sizeof(SfPtr)))return 0;
 ULONGLONG now=GetTickCount64();
 if(!cursePoll101||now-cursePoll101>=100){
  cursePoll101=now;int rev=0,n=0,epoch=0;
  if(!global("btw_fx101_epoch",&epoch)||!global("btw_fx101_rev",&rev)||!global("btw_fx101_count",&n)||n<0||n>32){curseCount101=0;curseRev101=-1;return 0;}
  if(rev!=curseRev101||epoch!=curseEpoch101){curseEpoch101=epoch;
   curseRev101=rev;curseCount101=0;
   for(int i=1;i<=n;i++){
    int values[5]={0};const char*fields[]={"r","m","p","k","left"};int ok=1;
    for(unsigned j=0;j<5;j++){char name[48];_snprintf(name,sizeof(name),"btw_fx101_%d%s",i,fields[j]);if(!global(name,values+j))ok=0;}
    if(ok&&values[0]>=0&&values[1]>=0&&(values[2]>=0&&values[2]<=2)&&values[3]>=1&&values[3]<=4&&values[4]>0&&values[4]<=3600000)
     curse101[curseCount101++]=(Curse101){(unsigned)values[0],(unsigned)values[1],(unsigned)values[2],(unsigned)values[3],now+(unsigned)values[4]};
   }
  }
 }
 const SfPtr*a=ptr;if(!a->mRef||a->mContainerStore||!readable(a->mRef,0x28))return 0;
 unsigned r=*(unsigned*)((char*)a->mRef+0x18),m=*(unsigned*)((char*)a->mRef+0x20);int isPlayer=0,isOwn=0;
 SfPtr own={0};void*player=0;
 if(sf_world_player_ptr(&own)&&own.mRef==a->mRef){isPlayer=1;isOwn=1;}
 else if(CURSE101_NATIVE(unsigned char(*)(const SfPtr*),0x3df000)(a)){player=CURSE101_NATIVE(void*(*)(const SfPtr*),0x3deb30)(a);isPlayer=1;}
 if(isPlayer&&!isOwn){
  const NativeString*s=player?(const NativeString*)((char*)player+0x490):0;const char*t=sf_native_string_data(s);
  if(!t||!readable(t,s->size)||s->size>192)return 0;uint64_t x=1,y=7;
  for(unsigned i=0;i<s->size;i++){x=(x*131+(unsigned char)t[i])%2147483647;y=(y*137+(unsigned char)t[i])%2147483647;}r=(unsigned)x;m=(unsigned)y;
 }
 unsigned kind=0,bleeding=0;
 for(unsigned i=0;i<curseCount101;i++){
  const Curse101 *fx=curse101+i;
  if(fx->expires<=now||!((isOwn&&fx->player==2)||(!isOwn&&fx->player==(unsigned)isPlayer&&fx->r==r&&fx->m==m)))continue;
  if(fx->kind==4)bleeding=4;
  else if(fx->kind>kind)kind=fx->kind;
 }
 return (int)(kind|bleeding);
}
#endif
