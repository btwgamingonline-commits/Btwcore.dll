#ifndef BTW_NECROMANCER_RUN53_H
#define BTW_NECROMANCER_RUN53_H
/* Only the AiTravel::execute -> AiPackage::pathTo call is redirected.
 * AiTravel clears Flag_Run every frame; a network movement flag is therefore
 * insufficient. Server-issued per-UID leases authorize the actual package.
 * No forced stance, package replacement, teleport or generic AI hook. */
#define BTW_N53_TRAVEL_CALL_RVA 0x383b27u
#define BTW_N53_PATH_TO_RVA 0x3786c0u
#define BTW_N53_RUN_TTL_MS 1600u
#define BTW_N53_RUN_CAP 64u
typedef unsigned char (*BtwN53PathFn)(void *,const SfPtr *,const float *,float,float);
typedef struct {
 unsigned used,refNum,mpNum,token,session,owner,authority;
 void *world,*ref,*cell;float destination[3];unsigned long long stamp;
} BtwN53RunLease;
static BtwN53RunLease sfN53RunLeases[BTW_N53_RUN_CAP];
static int sfN53RunReady;
#ifdef _WIN32
static unsigned char *sfN53RunRelay;
#endif
static void sf_n53_key(char out[80],const char *prefix,unsigned ref,unsigned mp){
 unsigned n=0;while(*prefix&&n<40)out[n++]=*prefix++;
 unsigned values[2]={ref,mp};
 for(unsigned k=0;k<2;k++){
  char reverse[10];unsigned count=0,v=values[k];do{reverse[count++]=(char)('0'+v%10);v/=10;}while(v&&count<10);
  while(count)out[n++]=reverse[--count];if(!k)out[n++]='_';
 }
 out[n]=0;
}
static int sf_n53_value(const char *prefix,unsigned ref,unsigned mp,int *out){
 char key[80];sf_n53_key(key,prefix,ref,mp);return global(key,out);
}
static int sf_n53_run_granted(const SfPtr *actor,const float destination[3]){
 int count=0,self=0,session=0;
 if(!sfN53RunReady||!sfN44Ready||!uiThread||uiThread!=GetCurrentThreadId()||
    !BTWCore_IsReady()||!enabled||!serverReady||!actor||!actor->mRef||!actor->mCell||actor->mContainerStore||
    !sf_n44_finite3(destination)||!global("btw_n_count53",&count)||count<=0||
    !global("btw_n_self53",&self)||self<=0||!global("btw_n_session53",&session)||session<=0)return 0;
 if(!readable(actor->mRef,0x28))return 0;
 /* Ptr::getCellRef -> ref+0x10, CellRef::getRefNum -> +8,
  * CellRef::getMpNum -> +0x10. getTarget(Ptr), RVA40fd10, proves both. */
 unsigned ref=*(unsigned*)((char*)actor->mRef+0x18),mp=*(unsigned*)((char*)actor->mRef+0x20);
 if(!ref&&!mp)return 0;
 int token=0,authority=0,owner=0,grantSession=0,coordinate[3];
 if(!sf_n53_value("btw_nr53_",ref,mp,&token)||token<=0||
    !sf_n53_value("btw_na53_",ref,mp,&authority)||authority!=self||
    !sf_n53_value("btw_ns53_",ref,mp,&grantSession)||grantSession!=session||
    !sf_n53_value("btw_no53_",ref,mp,&owner)||owner<=0||
    !sf_n53_value("btw_nx53_",ref,mp,coordinate)||
    !sf_n53_value("btw_ny53_",ref,mp,coordinate+1)||
    !sf_n53_value("btw_nz53_",ref,mp,coordinate+2))return 0;
 for(unsigned i=0;i<3;i++){
  double d=(double)destination[i]-(double)coordinate[i]/8.;if(d<0)d=-d;
  double magnitude=destination[i];if(magnitude<0)magnitude=-magnitude;
  if(d>.13+magnitude*.00000012)return 0;
 }
 void *world=current_world(),*stats=sf_n44_actor_stats(actor);
 if(!world||!readable(stats,0x1b4)||*((unsigned char*)stats+0x1a0))return 0;
 unsigned long long now=GetTickCount64();BtwN53RunLease *lease=0,*free=0;
 for(unsigned i=0;i<BTW_N53_RUN_CAP;i++){
  BtwN53RunLease *s=sfN53RunLeases+i;
  if(s->used&&s->refNum==ref&&s->mpNum==mp){lease=s;break;}
  if(!s->used||now<s->stamp||now-s->stamp>BTW_N53_RUN_TTL_MS)if(!free)free=s;
 }
 if(!lease)lease=free;if(!lease)return 0;
 if(lease->used&&lease->refNum==ref&&lease->mpNum==mp&&lease->token==(unsigned)token&&lease->session==(unsigned)session){
  /* A pointer/cell/owner edge cannot inherit a still-present old global. */
  if(lease->world!=world||lease->ref!=actor->mRef||lease->cell!=actor->mCell||lease->owner!=(unsigned)owner||
     lease->authority!=(unsigned)authority||now<lease->stamp||now-lease->stamp>BTW_N53_RUN_TTL_MS)return 0;
  for(unsigned i=0;i<3;i++)if(lease->destination[i]!=destination[i])return 0;
 }else{
  memset(lease,0,sizeof(*lease));lease->used=1;lease->refNum=ref;lease->mpNum=mp;
  lease->token=(unsigned)token;lease->session=(unsigned)session;lease->owner=(unsigned)owner;lease->authority=(unsigned)authority;
  lease->world=world;lease->ref=actor->mRef;lease->cell=actor->mCell;lease->stamp=now;
  memcpy(lease->destination,destination,sizeof(lease->destination));
 }
 return 1;
}
static unsigned char sf_n53_path_to(void *package,const SfPtr *actor,const float *destination,float duration,float tolerance){
 void *stats=0;int running=sf_n53_run_granted(actor,destination);
 if(running){stats=sf_n44_actor_stats(actor);if(stats)BTW_N44_NATIVE(void(*)(void*,int,unsigned char),0x368f40u)(stats,4,1);}
 /* All five MSVC arguments, native return and native pathfinding survive. */
 unsigned char result=BTW_N44_NATIVE(BtwN53PathFn,BTW_N53_PATH_TO_RVA)(package,actor,destination,duration,tolerance);
 if(result&&stats)BTW_N44_NATIVE(void(*)(void*,int,unsigned char),0x368f40u)(stats,4,0);
 return result;
}
static int sf_n53_run_abi(void){
 static const unsigned char call[]={0xe8,0x94,0x4b,0xff,0xff};
 static const unsigned char arguments[]={0x0f,0x57,0xc0,0xf3,0x0f,0x11,0x44,0x24,0x20,0xf3,0x0f,0x10,0x5d,0x7f,0x4c,0x8d,0x45,0xcf,0x48,0x8b,0xd3,0x49,0x8b,0xce};
 static const unsigned char path[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char setter[]={0x8b,0x81,0xb0,0x01,0,0,0x45,0x84,0xc0};
 static const unsigned char cellRef[]={0x48,0x8b,0x01,0x48,0x83,0xc0,0x10,0xc3};
 static const unsigned char refNum[]={0x48,0x8d,0x41,0x08,0xc3};
 static const unsigned char mpNum[]={0x8b,0x41,0x10,0xc3};
 return sf_n44_signature(BTW_N53_TRAVEL_CALL_RVA,call,sizeof(call))&&
  sf_n44_signature(0x383b0fu,arguments,sizeof(arguments))&&sf_n44_signature(BTW_N53_PATH_TO_RVA,path,sizeof(path))&&
  sf_n44_signature(0x368f40u,setter,sizeof(setter))&&sf_n44_signature(0x28f4b0u,cellRef,sizeof(cellRef))&&
  sf_n44_signature(0xc35e0u,refNum,sizeof(refNum))&&sf_n44_signature(0x2285a0u,mpNum,sizeof(mpNum));
}
#ifdef _WIN32
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
static int sf_n53_write_call(const unsigned char bytes[5]){
 unsigned char *site=host+BTW_N53_TRAVEL_CALL_RVA;DWORD old=0,tmp=0;
 if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&old))return 0;memcpy(site,bytes,5);
 int ok=VirtualProtect(site,5,old,&tmp)!=0;FlushInstructionCache(GetCurrentProcess(),site,5);return ok;
}
#endif
static int sf_n53_run_install(void){
#ifdef _WIN32
 if(sfN53RunReady)return 1;if(!sf_n53_run_abi())return 0;
 uintptr_t centre=(uintptr_t)(host+BTW_N53_TRAVEL_CALL_RVA)&~(uintptr_t)0xffff;
 for(uintptr_t distance=0x10000;distance<0x70000000&&!sfN53RunRelay;distance+=0x10000)
  for(int sign=-1;sign<=1&&!sfN53RunRelay;sign+=2){
   uintptr_t candidate=sign<0?(centre>distance?centre-distance:0):centre+distance;
   if(candidate>=0x10000)sfN53RunRelay=VirtualAlloc((void*)candidate,0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
  }
 if(!sfN53RunRelay)return 0;
 unsigned char jump[14]={0xff,0x25,0,0,0,0};uintptr_t target=(uintptr_t)(void*)sf_n53_path_to;
 memcpy(jump+6,&target,8);memcpy(sfN53RunRelay,jump,14);DWORD old=0;
 if(!VirtualProtect(sfN53RunRelay,0x1000,PAGE_EXECUTE_READ,&old))goto fail;
 FlushInstructionCache(GetCurrentProcess(),sfN53RunRelay,14);
 intptr_t relative=(intptr_t)(uintptr_t)sfN53RunRelay-(intptr_t)(uintptr_t)(host+BTW_N53_TRAVEL_CALL_RVA+5);
 if(relative<(-2147483647-1LL)||relative>2147483647LL)goto fail;
 unsigned char call[5]={0xe8};int32_t rel=(int32_t)relative;memcpy(call+1,&rel,4);
 if(!sf_n53_write_call(call)){
  static const unsigned char original[5]={0xe8,0x94,0x4b,0xff,0xff};sf_n53_write_call(original);
  /* Never free a relay that an already-written CALL can still reach. A
     protection-restore failure is recoverable while its valid leaf remains. */
  if(memcmp(host+BTW_N53_TRAVEL_CALL_RVA,original,5)){sfN53RunReady=1;return 1;}
  goto fail;
 }
 sfN53RunReady=1;return 1;
fail:
 VirtualFree(sfN53RunRelay,0,0x8000);sfN53RunRelay=0;return 0;
#else
 return 1; /* Host fixtures invoke the actual wrapper through mocked natives. */
#endif
}
static void sf_n53_run_shutdown(void){
#ifdef _WIN32
 if(sfN53RunReady){static const unsigned char original[5]={0xe8,0x94,0x4b,0xff,0xff};
  if(sf_n53_write_call(original)){sfN53RunReady=0;VirtualFree(sfN53RunRelay,0,0x8000);sfN53RunRelay=0;}}
#endif
 memset(sfN53RunLeases,0,sizeof(sfN53RunLeases));
}
#endif
