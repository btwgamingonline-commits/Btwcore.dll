#ifndef BTW_POTION_RUNTIME120_H
#define BTW_POTION_RUNTIME120_H
/* Local capacity / finite duration, pinned TES3MP0.8.1 / MSVC x64.
 * Four engine boundaries, no custom packets or server counters:
 * LocalPlayer::sendItemUse (before normal ItemUse), Action::execute
 * (before Drink/executeImp/debit), ActiveSpells::addSpell
 * (owned by-value vector, before native copy+send), ActiveSpells::update
 * (changed/restored entries before native effect rebuilding).
 * Source provenance: source/vendor/potions120/PROVENANCE.json.
 */
extern int BTWSkills_PotionLimit120(void);
#ifndef P120_NATIVE
#define P120_NATIVE(T,R) ((T)(gHost+(R)))
#endif
#define P120_MAX_SPELLS 4096u
#define P120_MAX_EFFECTS 64u
typedef struct{int id;float magnitude;int arg;float duration,left;int index;}P120Effect;
typedef struct{P120Effect*begin,*end,*capacity;}P120Vector;
typedef struct{float hour;int day;}P120Time;
_Static_assert(sizeof(P120Effect)==24,"ESM::ActiveEffect24");
_Static_assert(sizeof(P120Vector)==24,"MSVC vector24");
_Static_assert(sizeof(P120Time)==8,"MWWorld::TimeStamp8");
typedef void(*P120ActionFn)(void*,const PtrABI*,unsigned char);
typedef void(*P120AddFn)(void*,const NativeString*,unsigned char,P120Vector*,const NativeString*,int,P120Time,unsigned char);
typedef void(*P120UpdateFn)(void*,float);
typedef void(*P120SendFn)(void*,const PtrABI*,unsigned char,char);
static P120SendFn p120SendOriginal;static P120ActionFn p120ActionOriginal;static P120AddFn p120AddOriginal;static P120UpdateFn p120UpdateOriginal;
static DWORD p120Thread;static unsigned p120Ready,p120Retained;static ULONGLONG p120NoticeAt;
static int p120_owner(void){return p120Ready&&p120Thread==GetCurrentThreadId();}
static int p120_string(const NativeString*n,const char**out){
 const char*t=ns_data(n);if(!t||!n->size||n->size>192)return 0;*out=t;return 1;
}
/* Read-only ESMStore::mIds type map. Same exact layout independently pinned
 * by Auction95; no game item construction, no guessed p_ prefix or IDcache. */
static int p120_compare(const char*a,const char*b){
 for(unsigned i=0;i<=192;i++){unsigned char x=a[i],y=b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y?-1:1;if(!x)return 0;}return 2;
}
#ifndef P120_WORLD
static void*p120_world(void){
 if(!gHost||!readable(gHost+0x98a010u,8))return 0;void*e=*(void**)(gHost+0x98a010u);
 if(!readable(e,8))return 0;void*w=*(void**)e;
 return readable(w,0xb68)&&*(void**)w==gHost+0x7b7268u?w:0;
}
#define P120_WORLD() p120_world()
#endif
#ifndef P120_POTION_ID
static int p120_potion_id(const NativeString*id){
 const char*t;if(!p120_string(id,&t))return 0;void*w=P120_WORLD();if(!w)return 0;
 void*map=(char*)w+0x28u+0x9f8u;if(!readable(map,16))return 0;
 unsigned char*head=*(unsigned char**)map;if(!readable(head,0x20))return 0;
 unsigned char*node=*(unsigned char**)(head+8);
 for(unsigned budget=0;budget<256;budget++){
  if(node==head||!readable(node,0x44)||node[0x19])return 0;
  const NativeString*key=(const NativeString*)(node+0x20);const char*text;if(!p120_string(key,&text))return 0;
  int c=p120_compare(t,text);if(!c)return *(unsigned*)(node+0x40)==0x48434c41u;
  if(c==2)return 0;node=*(unsigned char**)(node+(c<0?0:0x10));
 }return 0;
}
#define P120_POTION_ID(id) p120_potion_id(id)
#endif
static int p120_vector(P120Vector*v,unsigned*n){
 if(!readable(v,sizeof(*v)))return 0;uintptr_t b=(uintptr_t)v->begin,e=(uintptr_t)v->end,c=(uintptr_t)v->capacity;
 if(!b){if(e||c)return 0;*n=0;return 1;}
 if(e<b||c<e||e-b>P120_MAX_EFFECTS*sizeof(P120Effect)||(e-b)%sizeof(P120Effect))return 0;
 *n=(unsigned)((e-b)/sizeof(P120Effect));return !*n||readable(v->begin,e-b);
}
static int p120_finite(float n){return n==n&&n>=-3.402823466e38f&&n<=3.402823466e38f;}
static void p120_clamp(P120Vector*v){
 unsigned n;if(!p120_vector(v,&n))return;
 for(unsigned i=0;i<n;i++){
  P120Effect*f=v->begin+i;
  /* Invalid nonfinite lifetime is finite600 as well. Never increase a valid
   * remaining duration; negative/zero (expired/instant) remains native. */
  if(!p120_finite(f->duration)||f->duration>600.f)f->duration=600.f;
  if(!p120_finite(f->left)||f->left>600.f)f->left=600.f;
  if(f->duration>=0.f&&f->left>f->duration)f->left=f->duration;
 }
}
static int p120_alive(P120Vector*v){unsigned n;if(!p120_vector(v,&n))return -1;for(unsigned i=0;i<n;i++)if(v->begin[i].left>0.f)return 1;return 0;}
/* Validate release-MSVC multimap traversal. Every entry is one distinct
 * potion instance regardless of same refId or number of active effects. */
static int p120_scan(void*self,int normalize,int limit){
 if(!readable(self,0x28))return -1;
 unsigned char*head=*(unsigned char**)self;size_t size=*(size_t*)((char*)self+8);
 if(!readable(head,0x20)||!head[0x19]||size>P120_MAX_SPELLS)return -1;
 unsigned char*node=*(unsigned char**)head;unsigned seen=0,active=0;
 while(node!=head){
  if(seen++>=size||!readable(node,0x88)||node[0x19])return -1;
  if(P120_POTION_ID((const NativeString*)(node+0x20))){
   P120Vector*v=(P120Vector*)(node+0x40);if(normalize)p120_clamp(v);
   int alive=p120_alive(v);if(alive<0)return -1;if(alive&&++active>=(unsigned)limit&&limit>0)return (int)active;
  }
  unsigned char*right=*(unsigned char**)(node+0x10);
  if(!readable(right,0x20))return -1;
  if(right!=head){node=right;unsigned walk=0;
   while(1){if(++walk>P120_MAX_SPELLS||!readable(node,0x20)||node[0x19])return -1;unsigned char*left=*(unsigned char**)node;if(left==head)break;node=left;}
  }else{
   unsigned char*parent=*(unsigned char**)(node+8);unsigned walk=0;
   while(parent!=head){if(++walk>P120_MAX_SPELLS||!readable(parent,0x20)||parent[0x19])return -1;if(node!=*(unsigned char**)(parent+0x10))break;node=parent;parent=*(unsigned char**)(parent+8);}
   node=parent;
  }
 }
 return seen==size?(int)active:-1;
}
#ifndef P120_ACTIVE
static void*p120_active(const PtrABI*a){void*s=forge_stats49(a);return s&&readable((char*)s+0x110,0x28)?(char*)s+0x110:0;}
#define P120_ACTIVE(a) p120_active(a)
#endif
#ifndef P120_LOCAL
#define P120_LOCAL(a) ((a)&&readable((a),sizeof(PtrABI))&&live_ref_is_player((a)->mRef))
#endif
#ifndef P120_ITEM_POTION
static int p120_item_potion(const PtrABI*item){
 if(!readable(item,sizeof(*item))||!item->mRef||!readable(item->mRef,16))return 0;
 void*cl=*(void**)((char*)item->mRef+8);return readable(cl,8)&&*(void**)cl==gHost+0x7be2f8u;
}
#define P120_ITEM_POTION(a) p120_item_potion(a)
#endif
#ifndef P120_ACTION_POTION
static int p120_action_potion(void*action){return readable(action,0x48)&&*(void**)action==gHost+0x7ba0e8u&&P120_ITEM_POTION((const PtrABI*)((char*)action+0x30));}
#define P120_ACTION_POTION(a) p120_action_potion(a)
#endif
#ifndef P120_PLAYER
static int p120_player(PtrABI*out){
 memset(out,0,sizeof(*out));unsigned char*w=P120_WORLD();
 if(!readable(w,0xb50))return 0;
 void*player=*(void**)(w+0xb48u);
 if(!readable(player,0x240)||!*(void**)((char*)player+0x238u))return 0;
 /* The global getter dereferences World/Player internally before returning.
  * Use the already checked world player, on the established GUI owner. */
 P120_NATIVE(void*(*)(void*,PtrABI*),0x29ef50u)(player,out);return P120_LOCAL(out);
}
#define P120_PLAYER(a) p120_player(a)
#endif
/* Stock ItemUse is server-echoed. Reserve only locally while that echo is in
 * flight so rapid clicks cannot bypass an as-yet-unmodified active map. No
 * new ACK/counter packet is sent. A denied/lost echo expires after5seconds. */
typedef struct{char id[193];ULONGLONG until;}P120Pending;
static P120Pending p120Pending[12];static void*p120PendingWorld,*p120PendingActor;
static void p120_pending_cleanup(const PtrABI*owner){
 void*w=P120_WORLD();ULONGLONG now=GetTickCount64();
 void*ref=owner?owner->mRef:0;
 if(w!=p120PendingWorld||ref!=p120PendingActor){memset(p120Pending,0,sizeof(p120Pending));p120PendingWorld=w;p120PendingActor=ref;}
 for(unsigned i=0;i<12;i++)if(p120Pending[i].until&&p120Pending[i].until<=now)memset(p120Pending+i,0,sizeof(*p120Pending));
}
static const char*p120_item_id(const PtrABI*item){
 if(!readable(item,sizeof(*item))||!item->mRef||!readable((char*)item->mRef+0x28,sizeof(NativeString)))return 0;
 const char*s=0;return p120_string((const NativeString*)((char*)item->mRef+0x28),&s)?s:0;
}
static int p120_pending_count(void){unsigned n=0;for(unsigned i=0;i<12;i++)if(p120Pending[i].until)n++;return (int)n;}
static int p120_pending_reserve(const PtrABI*item){
 const char*id=p120_item_id(item);if(!id)return 0;
 for(unsigned i=0;i<12;i++)if(!p120Pending[i].until){memcpy(p120Pending[i].id,id,strlen(id)+1);p120Pending[i].until=GetTickCount64()+5000;return 1;}return 0;
}
static void p120_pending_consume(const PtrABI*item){
 const char*id=p120_item_id(item);if(!id)return;int oldest=-1;
 for(unsigned i=0;i<12;i++)if(p120Pending[i].until&&!p120_compare(p120Pending[i].id,id)&&(oldest<0||p120Pending[i].until<p120Pending[oldest].until))oldest=(int)i;
 if(oldest>=0)memset(p120Pending+oldest,0,sizeof(*p120Pending));
}
#ifndef P120_NOTICE
static void p120_notice(int limit){
 ULONGLONG now=GetTickCount64();if(p120NoticeAt&&now-p120NoticeAt<750)return;p120NoticeAt=now;
 void*env=readable(gHost+0x98a010,8)?*(void**)(gHost+0x98a010):0;
 void*wm=readable(env,32)?*(void**)((char*)env+24):0;if(!readable(wm,8)||!readable(*(void**)wm,0x2c8))return;
 char text[192];_snprintf(text,sizeof(text),"Достигнут лимит одновременно действующих зелий: %d.",limit);
 NativeString s;ns_borrow_c(&s,text);((void(*)(void*,const NativeString*,int))(*(void***)wm)[0x2c0/8])(wm,&s,0);
}
#define P120_NOTICE(n) p120_notice(n)
#endif
static void p120_action(void*self,const PtrABI*actor,unsigned char noSound){
 if(p120_owner()&&P120_LOCAL(actor)&&P120_ACTION_POTION(self)){
  p120_pending_cleanup(actor);p120_pending_consume((const PtrABI*)((char*)self+0x30));
  int limit=BTWSkills_PotionLimit120();if(limit<1||limit>12)limit=1;
  void*active=P120_ACTIVE(actor);int count=active?p120_scan(active,1,limit):-1;
  if(count<0||count>=limit){P120_NOTICE(limit);return;}
 }
 p120ActionOriginal(self,actor,noSound);
}
static void p120_send(void*self,const PtrABI*item,unsigned char magic,char draw){
 if(p120_owner()&&P120_ITEM_POTION(item)){
  PtrABI player={0};int havePlayer=P120_PLAYER(&player);p120_pending_cleanup(&player);int limit=BTWSkills_PotionLimit120();if(limit<1||limit>12)limit=1;
  void*map=havePlayer?P120_ACTIVE(&player):0;int count=map?p120_scan(map,1,limit):-1;
  if(count<0||count+p120_pending_count()>=limit||!p120_pending_reserve(item)){P120_NOTICE(limit);return;}
 }
 p120SendOriginal(self,item,magic,draw);
}
static void p120_add(void*self,const NativeString*id,unsigned char stack,P120Vector*effects,const NativeString*display,int caster,P120Time time,unsigned char send){
 if(p120_owner()&&P120_POTION_ID(id))p120_clamp(effects);
 p120AddOriginal(self,id,stack,effects,display,caster,time,send);
}
static void p120_update(void*self,float duration){
 /* readState and all add/remove operations set this exact flag. No extra
  * frame timer, no repeated per-frame scan while the active set is unchanged. */
 if(p120_owner()&&readable(self,0x28)&&*((unsigned char*)self+0x20))p120_scan(self,1,0);
 p120UpdateOriginal(self,duration);
}

/* Private call from the existing GUI bridge after its main-thread check.
 * Do not capture a random first ItemUse/network caller as the owner. */
int BTWCombat_PotionsBindGUI124(void){
 if(!p120Ready)return 0;DWORD thread=GetCurrentThreadId();
 if(!p120Thread)p120Thread=thread;
 return p120Thread==thread;
}
#ifndef P120_TEST_POLICY
/* Each trampoline/relay has explicit ownership. Only proven-restored own
 * patches permit freeing it; failures quarantine at most these5 blocks. */
typedef struct{unsigned rva,len;unsigned char before[16],after[16];void*trampoline;}P120Patch;
static P120Patch p120Patches[4];static unsigned char*p120Relay;
static const unsigned char p120ActionSig[]={0x40,0x56,0x57,0x41,0x57};
static const unsigned char p120AddSig[]={0x4c,0x89,0x4c,0x24,0x20,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
static const unsigned char p120SendSig[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x57,0x41,0x56};
static const unsigned char p120UpdateSig[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48,0x89,0x70,0x20};
static int p120_write(void*at,const void*bytes,unsigned n){
 DWORD old,tmp;if(!VirtualProtect(at,n,PAGE_EXECUTE_READWRITE,&old))return 0;
 memcpy(at,bytes,n);int flushed=FlushInstructionCache(GetCurrentProcess(),at,n)!=0;
 int protected=VirtualProtect(at,n,old,&tmp)!=0;return flushed&&protected;
}
static void*p120_alloc_trampoline(unsigned char*t,unsigned n){
 unsigned char*p=VirtualAlloc(0,n+14,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!p)return 0;
 memcpy(p,t,n);p[n]=0xff;p[n+1]=0x25;memset(p+n+2,0,4);uintptr_t jump=(uintptr_t)(t+n);memcpy(p+n+6,&jump,8);
 if(!FlushInstructionCache(GetCurrentProcess(),p,n+14)){VirtualFree(p,0,0x8000u);return 0;}return p;
}
static unsigned char*p120_alloc_relay(unsigned char*t,void*hook){
 uintptr_t base=(uintptr_t)t&~(uintptr_t)0xffff;
 for(uintptr_t d=0x10000;d<0x10000000;d+=0x10000)for(unsigned dir=0;dir<2;dir++){
  if(dir&&base<d)continue;uintptr_t at=dir?base-d:base+d;
  unsigned char*p=VirtualAlloc((void*)at,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!p)continue;
  intptr_t delta=(intptr_t)p-(intptr_t)(t+5);
  if(delta<(-2147483647LL-1LL)||delta>2147483647LL){VirtualFree(p,0,0x8000u);continue;}
  p[0]=0xff;p[1]=0x25;memset(p+2,0,4);uintptr_t target=(uintptr_t)hook;memcpy(p+6,&target,8);
  if(!FlushInstructionCache(GetCurrentProcess(),p,14)){VirtualFree(p,0,0x8000u);return 0;}return p;
 }return 0;
}
static int p120_release(void){
 int safe=1;
 for(unsigned i=4;i>0;i--){P120Patch*p=p120Patches+i-1;if(!p->trampoline)continue;unsigned char*t=gHost+p->rva;
  if(!memcmp(t,p->after,p->len)){if(!p120_write(t,p->before,p->len))safe=0;}
  else if(memcmp(t,p->before,p->len))safe=0;
 }
 if(!safe){p120Retained=1;return 0;}
 p120Ready=0;
 for(unsigned i=0;i<4;i++)if(p120Patches[i].trampoline){if(!VirtualFree(p120Patches[i].trampoline,0,0x8000u)){p120Retained=1;return 0;}p120Patches[i].trampoline=0;}
 if(p120Relay){if(!VirtualFree(p120Relay,0,0x8000u)){p120Retained=1;return 0;}p120Relay=0;}
 memset(p120Patches,0,sizeof(p120Patches));p120Retained=0;p120ActionOriginal=0;p120AddOriginal=0;p120UpdateOriginal=0;p120SendOriginal=0;memset(p120Pending,0,sizeof(p120Pending));p120PendingActor=p120PendingWorld=0;return 1;
}
static int p120_abi(void){
 static const unsigned char active[]={0x48,0x8d,0x81,0x10,0x01,0,0,0xc3},store[]={0x48,0x8d,0x41,0x28,0xc3};
 static const unsigned char changed[]={0x41,0x80,0x7f,0x20,0,0x74};
 static const unsigned char player[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9};
 return readable(gHost+0x36a6a0u,sizeof(player))&&!memcmp(gHost+0x36a6a0u,player,sizeof(player))&&readable(gHost+0x371c48u,sizeof(changed))&&!memcmp(gHost+0x371c48u,changed,sizeof(changed))&&
  readable(gHost+0x367760u,sizeof(active))&&!memcmp(gHost+0x367760u,active,sizeof(active))&&readable(gHost+0x26a200u,sizeof(store))&&!memcmp(gHost+0x26a200u,store,sizeof(store))&&
  readable(gHost+0x7ba0e8u,8)&&
  *(uintptr_t*)(gHost+0x7ba0e8u)==(uintptr_t)(gHost+0x2c7a00u);
}
static int potion_install120(void){
 if(p120Retained)return 0;if(p120Ready)return !p120Thread||p120Thread==GetCurrentThreadId();
 const unsigned rvas[]={0x281b80u,0x36ff00u,0x371860u,0x3d30b0u},lens[]={5,15,15,14};
 const unsigned char*sigs[]={p120ActionSig,p120AddSig,p120UpdateSig,p120SendSig};void*hooks[]={(void*)p120_action,(void*)p120_add,(void*)p120_update,(void*)p120_send};
 if(!p120_abi())return 0;
 for(unsigned i=0;i<4;i++)if(!readable(gHost+rvas[i],lens[i])||memcmp(gHost+rvas[i],sigs[i],lens[i]))return 0;
 /* Core installs hooks on its bootstrap worker. That worker is NOT the
  * engine/GUI owner; retaining it silently bypassed every runtime guard. */
 p120Thread=0;
 for(unsigned i=0;i<4;i++){
  P120Patch*p=p120Patches+i;p->rva=rvas[i];p->len=lens[i];memcpy(p->before,sigs[i],lens[i]);
  p->trampoline=p120_alloc_trampoline(gHost+p->rva,p->len);if(!p->trampoline){p120_release();return 0;}
  memset(p->after,0x90,p->len);
  if(i){p->after[0]=0xff;p->after[1]=0x25;memset(p->after+2,0,4);uintptr_t fn=(uintptr_t)hooks[i];memcpy(p->after+6,&fn,8);}
  else{p120Relay=p120_alloc_relay(gHost+p->rva,hooks[i]);if(!p120Relay){p120_release();return 0;}p->after[0]=0xe9;int32_t d=(int32_t)((intptr_t)p120Relay-(intptr_t)(gHost+p->rva+5));memcpy(p->after+1,&d,4);}
 }
 memcpy(&p120ActionOriginal,&p120Patches[0].trampoline,sizeof(p120ActionOriginal));memcpy(&p120AddOriginal,&p120Patches[1].trampoline,sizeof(p120AddOriginal));memcpy(&p120UpdateOriginal,&p120Patches[2].trampoline,sizeof(p120UpdateOriginal));memcpy(&p120SendOriginal,&p120Patches[3].trampoline,sizeof(p120SendOriginal));
 for(unsigned i=0;i<4;i++)if(!p120_write(gHost+p120Patches[i].rva,p120Patches[i].after,p120Patches[i].len)){p120_release();return 0;}
 p120Ready=1;return 1;
}
int BTWCombat_PotionsShutdown120(void){if(!p120Ready&&!p120Thread&&!p120Retained)return 1;if(p120Thread&&p120Thread!=GetCurrentThreadId())return 0;return p120_release();}
#endif
#endif
