#include "../integration/module_api.h"
#include "../skills/win_min.h"
#include "client/BTWAuction.h"
#include "gui80.h"
#ifndef MEM_RELEASE
#define MEM_RELEASE 0x8000u
#endif
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
#include "native_protocol80.h"
#include "sync_gate226.h"
_Static_assert(sizeof(BA80Item)==80,"Native inventory item is80bytes");
_Static_assert(sizeof(BA80Vector)==24,"Native vector is24bytes");
static BYTE*ba80Host,*ba80Relay;static DWORD ba80Thread;static int ba80Active,ba80Retained,ba80Busy;
static void(*ba80RefreshInventory215)(void*);
static BYTE ba80OldCall[5],ba80NewCall[5];static void(*ba80OldChat)(void*,void*,void*);
static BA80Item ba80Shadow[BA80_MAX_ITEMS];
static BA226Gate ba226Gate;
static void *ba226Player;
static int ba80Readable(const void*p,size_t size){uintptr_t a=(uintptr_t)p;if(!a||size>(uintptr_t)-1-a)return 0;uintptr_t end=a+size;
 while(a<end){MEMORY_BASIC_INFORMATION m;if(!VirtualQuery((void*)a,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;
  uintptr_t next=(uintptr_t)m.BaseAddress+m.RegionSize;if(next<=a)return 0;a=next<end?next:end;}return 1;}
#ifndef BA80_NATIVE
#define BA80_NATIVE(T,R) ((T)(ba80Host+(R)))
#endif
static void*ba80Local(void){if(!ba80Host)return 0;void*m=BA80_NATIVE(void*(*)(void),0x46e760u)();if(!ba80Readable(m,24))return 0;
 void*p=BA80_NATIVE(void*(*)(void*),0x2ad480u)(m);return ba80Readable(p,0x17c9)?p:0;}
static void ba226Login(void *player){
 if(player!=ba226Player){ba226Player=player;ba226Reset(&ba226Gate);}
 if(!player)ba226Reset(&ba226Gate);
}
int BTWAuctionNative_Logged80(void){
 void*p=ba80Local();int logged=p&&BA80_NATIVE(BYTE(*)(void*),0x3d0b20u)(p)!=0;
 ba226Login(logged?p:0);return logged;
}
static int ba80Compare(const char*id,const BA80String*key){char b[161];if(!ba80Copy(key,b,160,ba80Readable))return 2;
 for(unsigned i=0;;i++){unsigned char a=id[i],c=b[i];if(a>='A'&&a<='Z')a+=32;if(c>='A'&&c<='Z')c+=32;if(a!=c)return a<c?-1:1;if(!a)return 0;}}
static int ba80Known(const char*id){
 if(!ba80Readable(ba80Host+0x98a010u,8))return 0;void*e=*(void**)(ba80Host+0x98a010u);if(!ba80Readable(e,8))return 0;
 BYTE*w=*(BYTE**)e;if(!ba80Readable(w,0xa28)||*(void**)w!=ba80Host+0x7b7268u)return 0;
 BYTE*store=w+0x28,*head=*(BYTE**)(store+0x9f8u);if(!ba80Readable(head,0x20))return 0;BYTE*node=*(BYTE**)(head+8);
 for(unsigned budget=0;budget<256;budget++){
  if(!ba80Readable(node,0x44)||node==head||node[0x19])return 0;int cmp=ba80Compare(id,(BA80String*)(node+0x20));if(cmp==2)return 0;
  if(!cmp){unsigned type=*(unsigned*)(node+0x40);switch(type){
   case 0x48434c41u:case 0x41505041u:case 0x4f4d5241u:case 0x4b4f4f42u:case 0x544f4c43u:case 0x52474e49u:case 0x4847494cu:
   case 0x4b434f4cu:case 0x4353494du:case 0x424f5250u:case 0x41504552u:case 0x50414557u:return 1;default:return 0;}}
  node=*(BYTE**)(node+(cmp<0?0:0x10));
 }return 0;
}
typedef struct{BYTE*ref;void*cell,*store;}BA125Ptr;
typedef struct{BA125Ptr ptr;int take;}BA125Removal;
static BA125Removal ba125Remove[BA80_MAX_ITEMS];
static BA80Item ba125Add[BA125_MAX_TARGETS];
static BA125Ptr ba125Equipped[32];
static unsigned ba125EquippedCount;
static int ba125Identity(const BA80Item*a,const BA80Item*b){
 char id[161],soul[161],other[161];
 return a->charge==b->charge&&a->enchant==b->enchant
  &&ba80Copy(&a->ref,id,160,ba80Readable)&&!ba80Compare(id,&b->ref)
  &&ba80Copy(&a->soul,soul,160,ba80Readable)&&ba80Copy(&b->soul,other,160,ba80Readable)&&ba80Equal(soul,other);
}
static int ba125Totals(void*inv,const BA80Item*target,int*count,int*freeCount){
 unsigned char it[144] __attribute__((aligned(16)))={0},end[144] __attribute__((aligned(16)))={0};
 BA80_NATIVE(void*(*)(void*,void*,int),0x28eac0u)(inv,it,0xffff);
 BA80_NATIVE(void*(*)(void*,void*),0x28eb20u)(inv,end);
 char id[161],soul[161];
 if(!ba80Copy(&target->ref,id,160,ba80Readable)||!ba80Copy(&target->soul,soul,160,ba80Readable))return 0;
 *count=*freeCount=0;
 for(unsigned scanned=0;BA80_NATIVE(BYTE(*)(void*,void*),0x283160u)(it,end);scanned++){
  if(scanned>=BA80_MAX_ITEMS)return 0;
  BA125Ptr p={0};BA80_NATIVE(void*(*)(void*,BA125Ptr*),0x28baa0u)(it,&p);
  if(!ba80Readable(p.ref,0x1e8))return 0;
  char other[161];
  if(!ba80Compare(id,(BA80String*)(p.ref+0x28))
     &&*(int*)(p.ref+0xd4)==target->charge&&*(float*)(p.ref+0xdc)==target->enchant
     &&ba80Copy((BA80String*)(p.ref+0x90),other,160,ba80Readable)&&ba80Equal(soul,other)){
   int amount=*(int*)(p.ref+0x1e4); /* RefData::getCount(true), as in sendInventory. */
   if(amount<0||amount>2147483647-*count)return 0;
   *count+=amount;
   int equipped=0;for(unsigned j=0;j<ba125EquippedCount;j++)if(ba125Equipped[j].ref==p.ref){equipped=1;break;}
   if(amount&&!equipped){ba125Remove[(*freeCount)++]=(BA125Removal){p,amount};}
  }
  BA80_NATIVE(void(*)(void*),0x28bdc0u)(it);
 }
 return 1;
}
static int ba125Apply(void*self,BA80Vector*v,unsigned n,int *enteredMutation){
 if(!n)return 1;
 void*env=*(void**)(ba80Host+0x98a010u);if(!ba80Readable(env,32))return 0;
 BYTE*wm=*(BYTE**)((BYTE*)env+24);if(!ba80Readable(wm,0x148)||*(void**)wm!=ba80Host+0x7a44a0u)return 0;
 /* Defer rather than cancel the native drag selection as a full SET did. */
 BYTE*drag=*(BYTE**)(wm+0x140);if(!ba80Readable(drag,1)||*drag)return 0;
 BYTE*w=*(BYTE**)env;if(!ba80Readable(w,0xb50)||*(void**)w!=ba80Host+0x7b7268u)return 0;
 BYTE*player=*(BYTE**)(w+0xb48);if(!ba80Readable(player,0x240)||!*(void**)(player+0x238))return 0;
 BA125Ptr actor={0};BA80_NATIVE(void*(*)(void*,BA125Ptr*),0x29ef50u)(player,&actor);
 if(!ba80Readable(actor.ref,16))return 0;void*cls=*(void**)(actor.ref+8);
 if(!ba80Readable(cls,8)||!ba80Readable(*(void***)cls,0xb0))return 0;
 void*inv=((void*(*)(void*,BA125Ptr*))(*(void***)cls)[21])(cls,&actor);
 if(!ba80Readable(inv,0x168)||!ba80Readable(*(void***)inv,0x30))return 0;
 uintptr_t slots=(uintptr_t)*(void**)((BYTE*)inv+0x158),last=(uintptr_t)*(void**)((BYTE*)inv+0x160);
 if(last<slots||(last-slots)%136||!(last-slots)||last-slots>32*136)return 0;
 ba125EquippedCount=0;
 unsigned char end[144] __attribute__((aligned(16)))={0};BA80_NATIVE(void*(*)(void*,void*),0x28eb20u)(inv,end);
 for(unsigned i=0;i<(last-slots)/136;i++){
  unsigned char slot[144] __attribute__((aligned(16)))={0};
  BA80_NATIVE(void*(*)(void*,void*,int),0x2a99e0u)(inv,slot,i);
  if(BA80_NATIVE(BYTE(*)(void*,void*),0x283160u)(slot,end))
   BA80_NATIVE(void*(*)(void*,BA125Ptr*),0x28baa0u)(slot,ba125Equipped+ba125EquippedCount++);
 }
 unsigned adds=0;
 int delta[BA125_MAX_TARGETS]={0};
 for(unsigned i=0;i<n;i++){
  for(unsigned j=0;j<i;j++)if(ba125Identity(ba80Shadow+i,ba80Shadow+j))return 0;
  int have,rows;if(!ba125Totals(inv,ba80Shadow+i,&have,&rows))return 0;
  delta[i]=ba80Shadow[i].count-have;
  if(delta[i]>0){ba125Add[adds]=ba80Shadow[i];ba125Add[adds++].count=delta[i];}
  if(delta[i]<0){int left=-delta[i];for(int j=0;j<rows&&left;j++)left-=ba125Remove[j].take<left?ba125Remove[j].take:left;if(left)return 0;}
 }
 void *inventoryWindow=0;
 if(!adds&&ba80RefreshInventory215){
  void **table=*(void***)wm;
  if(!ba80Readable(table,0xb8))return 0;
  inventoryWindow=((void*(*)(void*))table[0xb0/8])(wm);
  if(!ba80Readable(inventoryWindow,sizeof(void*)))return 0;
 }
 for(unsigned i=0;i<n;i++)if(delta[i]<0){
  int have,rows;if(!ba125Totals(inv,ba80Shadow+i,&have,&rows))return 0;
  int left=have-ba80Shadow[i].count;
  for(int j=0;j<rows&&left>0;j++){
   int take=ba125Remove[j].take<left?ba125Remove[j].take:left;
   *enteredMutation=1;
   int removed=((int(*)(void*,BA125Ptr*,int,BA125Ptr*,BYTE,BYTE))(*(void***)inv)[5])(inv,&ba125Remove[j].ptr,take,&actor,0,0);
   if(removed!=take)return 0;left-=removed;
  }
  if(left)return 0;
 }
 if(adds){
  *enteredMutation=1;
  BA80Vector saved=*v;v->begin=ba125Add;v->end=v->capacity=ba125Add+adds;
#ifdef _WIN32
  __try{BA80_NATIVE(void(*)(void*),0x3cfb90u)(self);}
  __finally{*v=saved;}
#else
  BA80_NATIVE(void(*)(void*),0x3cfb90u)(self);*v=saved;
#endif
 }
 for(unsigned i=0;i<n;i++){int have,rows;if(!ba125Totals(inv,ba80Shadow+i,&have,&rows)||have!=ba80Shadow[i].count)return 0;}
 /* LocalPlayer::addItems already rebuilds the displayed list. A removal-only
    transaction bypasses that path, so refresh before acknowledging counts. */
 if(inventoryWindow)ba80RefreshInventory215(inventoryWindow);
 return 1;
}
static void ba80SetHook(void*self){
 void(*original)(void*)=BA80_NATIVE(void(*)(void*),0x3d6700u);
 if(!ba80Readable(self,0x124)||*(int*)((BYTE*)self+0x120)!=0){original(self);return;}
 BA80Vector*v=(BA80Vector*)((BYTE*)self+0x108);unsigned n=0,token=0;
 if(ba80Busy||GetCurrentThreadId()!=ba80Thread)return;
 int result=ba80Prepare(v,ba80Shadow,&n,&token,ba80Readable,ba80Known);
 if(!result){original(self);return;}
 if(result<0||!ba80Active||GetCurrentThreadId()!=ba80Thread||self!=ba80Local())return;
 if(!ba80Readable(self,0x17cbu)||!((BYTE*)self)[0x17ca])return;
 ba226Login(self);
 enum BA226Decision decision=ba226Begin(&ba226Gate,token);
 if(decision==BA226_APPLY){
  int enteredMutation=0,applied=0;
  ba80Busy=1;
#ifdef _WIN32
  __try{
   __try{applied=ba125Apply(self,v,n,&enteredMutation);}
   __finally{ba80Busy=0;}
  }__except(_exception_code()==0xe06d7363u?1:0){applied=0;}
#else
  applied=ba125Apply(self,v,n,&enteredMutation);ba80Busy=0;
#endif
  decision=ba226Finish(&ba226Gate,applied,enteredMutation);
 }
 if(decision==BA226_ACK)BTWAuction_InventoryApplied(token);
 else if(decision==BA226_FAIL)BTWAuction_InventoryFailed(token);
}
int BTWCraft_ServerMessage186(const char*,size_t);
static void ba80ChatHook(void*self,void*packet,void*player){
 void*local=ba80Active&&GetCurrentThreadId()==ba80Thread?ba80Local():0;
 if(local&&player==(BYTE*)local+8&&ba80Readable((BYTE*)player+0x14c0,sizeof(BA80String))){
  BA80String*s=(BA80String*)((BYTE*)player+0x14c0);if(s->size>=5&&s->size<1800&&s->capacity>=s->size){
   const char*t=s->capacity<16?s->data.small:s->data.heap;
   if(ba80Readable(t,(size_t)s->size+1)&&!t[s->size]){if(!memcmp(t,"@BC1|",5)&&BTWCraft_ServerMessage186(t,(size_t)s->size))return;if(!memcmp(t,"@BA2|",5)&&BTWAuction_ServerMessage(t,(size_t)s->size))return;BTWAuctionGUI_Notice119(t,(size_t)s->size);}
  }
 }
 ba80OldChat(self,packet,player);
}
int BTWAuctionNative_Send80(const char*text){
 if(!ba80Active||GetCurrentThreadId()!=ba80Thread||!text)return 0;
 unsigned n=0;while(n<=512&&text[n])n++;if(!n||n>512)return 0;int channel=ba80Channel(text);if(channel<0)return 0;
 void*m=BA80_NATIVE(void*(*)(void),0x46e760u)();if(!ba80Readable(m,24))return 0;void*p=ba80Local(),*network=*(void**)m;
 if(!p||!ba80Readable(network,8))return 0;BYTE*packet=BA80_NATIVE(void*(*)(void*,BYTE),0x3ca0a0u)(network,0x8a);
 if(!ba80Readable(packet,0x58)||*(void**)packet!=ba80Host+0x7f1110u||*(unsigned*)(packet+0xc)!=3u)return 0;
 BA80_NATIVE(void(*)(void*,const char*,size_t),0x3da10u)((BYTE*)p+0x14c8,text,n);
 BA80_NATIVE(void(*)(void*,void*),0x59c6e0u)(packet,(BYTE*)p+8);
 BYTE old=packet[0x14];packet[0x14]=(BYTE)channel;
 ((void(*)(void*,BYTE))(*(void***)packet)[3])(packet,1);packet[0x14]=old;return 1;
}
static int ba80Write(void*address,const void*bytes,size_t size){DWORD old,tmp;if(!VirtualProtect(address,size,size==5?PAGE_EXECUTE_READWRITE:PAGE_READWRITE,&old))return 0;
 memcpy(address,bytes,size);int flushed=FlushInstructionCache(GetCurrentProcess(),address,size)!=0;int protected=VirtualProtect(address,size,old,&tmp)!=0;return flushed&&protected;}
static int ba80Sig(unsigned r,const char*bytes,unsigned n){return ba80Readable(ba80Host+r,n)&&!memcmp(ba80Host+r,bytes,n);}
int BTWAuctionNative_Shutdown80(void){
 if(!ba80Host)return 1;if(GetCurrentThreadId()!=ba80Thread||ba80Busy)return 0;ba80Active=0;
 BYTE*call=ba80Host+0x428db5u;void**slot=(void**)(ba80Host+0x7c7740u);int safe=1;
 if(!memcmp(call,ba80NewCall,5)){if(!ba80Write(call,ba80OldCall,5))safe=0;}else if(memcmp(call,ba80OldCall,5))safe=0;
 if(*slot==(void*)ba80ChatHook){void*f=ba80OldChat;if(!ba80Write(slot,&f,8))safe=0;}else if(*slot!=(void*)ba80OldChat)safe=0;
 if(!safe){ba80Retained=1;return 0;}
 if(ba80Relay&&!VirtualFree(ba80Relay,0,MEM_RELEASE)){ba80Retained=1;return 0;}
 ba80Relay=ba80Host=0;ba80OldChat=0;ba80Retained=0;return 1;
}
int BTWAuctionNative_Start80(void){
 if(ba80Active)return GetCurrentThreadId()==ba80Thread;if(ba80Retained)return 0;
 ba80Host=GetModuleHandleW(0);ba80Thread=GetCurrentThreadId();if(!ba80Host)return 0;
 ba80RefreshInventory215=ba80Sig(0x13ddb0u,"\x40\x53\x48\x83\xec\x20\x48\x8b\xd9",9)
  ?BA80_NATIVE(void(*)(void*),0x13ddb0u):0;
 if(!ba80Sig(0x428db5u,"\xe8\x46\xd9\xfa\xff",5)||!ba80Sig(0x3d6700u,"\x40\x57\x48\x83\xec\x50",6)
  ||!ba80Sig(0x426cf0u,"\x4d\x85\xc0\x74\x29",5)||!ba80Sig(0x26a200u,"\x48\x8d\x41\x28\xc3",5)
  ||!ba80Sig(0x55bde0u,"\x41\x0f\xb6\x46\x14",5)||*(void**)(ba80Host+0x7c7740u)!=(void*)(ba80Host+0x426cf0u))goto fail_clean;
 memcpy(ba80OldCall,ba80Host+0x428db5u,5);ba80OldChat=(void*)(ba80Host+0x426cf0u);
 uintptr_t target=(uintptr_t)(ba80Host+0x428db5u),aligned=target&~(uintptr_t)65535u;
 for(unsigned i=1;i<32760&&!ba80Relay;i++)for(unsigned side=0;side<2&&!ba80Relay;side++){
  uintptr_t delta=(uintptr_t)i*65536u;if(side&&aligned<delta)continue;uintptr_t at=side?aligned-delta:aligned+delta;
  BYTE*p=VirtualAlloc((void*)at,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
  if(p){LONGLONG rel=(LONGLONG)(uintptr_t)p-(LONGLONG)(target+5);if(rel>=-2147483648ll&&rel<=2147483647ll)ba80Relay=p;else VirtualFree(p,0,MEM_RELEASE);}
 }
 if(!ba80Relay)goto fail_clean;
 ba80Relay[0]=0xff;ba80Relay[1]=0x25;memset(ba80Relay+2,0,4);void*hook=ba80SetHook;memcpy(ba80Relay+6,&hook,8);
 DWORD tmp;if(!VirtualProtect(ba80Relay,4096,PAGE_EXECUTE_READ,&tmp)||!FlushInstructionCache(GetCurrentProcess(),ba80Relay,14))goto fail_clean;
 ba80NewCall[0]=0xe8;int rel=(int)((LONGLONG)(uintptr_t)ba80Relay-(LONGLONG)(target+5));memcpy(ba80NewCall+1,&rel,4);
 if(!ba80Write((void*)target,ba80NewCall,5))goto fail_installed;
 hook=ba80ChatHook;if(!ba80Write(ba80Host+0x7c7740u,&hook,8))goto fail_installed;
 ba80Active=1;return 1;
fail_installed:
 if(!BTWAuctionNative_Shutdown80())return 0;return 0;
fail_clean:
 if(ba80Relay&&!VirtualFree(ba80Relay,0,MEM_RELEASE)){ba80Retained=1;return 0;}ba80Relay=0;ba80Host=0;ba80OldChat=0;return 0;
}
