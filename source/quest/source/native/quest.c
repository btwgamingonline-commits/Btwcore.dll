#include "win_min.h"
#define BTW_QUEST_BUILD
#include "BTWQuest.h"
#include "host_guard.h"
#include "quest_catalog.h"
#include "adventure_catalog.h"
#include "failure_catalog.h"
#define Q_MAX 4096u
#define Q_WINDOW 8u
#define Q_SEQ_MAX 16000000u
#define MEM_RELEASE 0x8000u
BOOL VirtualFree(void*,SIZE_T,DWORD);
typedef struct {union{char small[16];char*ptr;}data;uint64_t length,capacity;} QStr;
typedef struct {unsigned seq,qid;int index;char kind;char payload[201];ULONGLONG sent;} QEvent;
typedef struct {DWORD BeginAddress,EndAddress,UnwindInfoAddress;} QUnwind;
typedef BYTE(WINAPI*QAddUnwind)(QUnwind*,DWORD,ULONG_PTR);
typedef BYTE(WINAPI*QDeleteUnwind)(QUnwind*);
static BYTE *host,*page;
static HMODULE self;
static DWORD mainThread;
static unsigned state,nonce,nextSeq,first,count;
static QEvent events[Q_MAX];
static ULONGLONG lastPoll,lastHello;
static int serverReady;
static int(__cdecl*sendCommand)(const char*);
static void(*entryOriginal)(void*,const QStr*,int,const void*);
static void(*indexOriginal)(void*,const QStr*,int);
static void(*topicOriginal)(void*,const QStr*);
static QUnwind unwindTable[12];
static QDeleteUnwind deleteUnwind;
static int unwindRegistered;
static void qmInvalidate(void);
#include "quest_recovery.h"
static const unsigned sites[6]={0x3d3290u,0x3d3590u,0x3d4d50u,0x1418e0u,0x1e24c0u,0x1e3bd0u};
static const BYTE signatures[6][15]={
 {0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d},
 {0x40,0x55,0x53,0x56,0x57,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24},
 {0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x57,0x41,0x56,0x48},
 {0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x68,0x18,0x48,0x89,0x70,0x20},
 {0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d},
 {0x40,0x53,0x48,0x83,0xec,0x20,0x41,0x8b,0xd8,0xe8,0x22,0xf2,0xff,0xff,0x8b}};
static BYTE patches[6][5],installed[6],originalBytes[6][15];

static int readable(const void*p,size_t n){
 uintptr_t a=(uintptr_t)p,end=a+n;if(!a||!n||end<a)return 0;
 while(a<end){MEMORY_BASIC_INFORMATION m;if(!VirtualQuery((void*)a,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;
  uintptr_t e=(uintptr_t)m.BaseAddress+m.RegionSize;if(e<=a)return 0;a=e;}return 1;
}
static int copyString(const QStr*s,char*out,unsigned max){
 if(!readable(s,32)||s->length>max||s->capacity<s->length)return 0;
 if(s->capacity<16&&(s->capacity!=15||s->length>15))return 0;
 const char*p=s->capacity<16?s->data.small:s->data.ptr;
 if(!readable(p,s->length+1)||p[s->length])return 0;
 for(unsigned i=0;i<s->length;i++)if((BYTE)p[i]<32||(BYTE)p[i]==127)return 0;
 memcpy(out,p,s->length);out[s->length]=0;return 1;
}
static QStr borrowed(const char*p){QStr s;memset(&s,0,32);s.length=strlen(p);
 if(s.length<16){s.capacity=15;memcpy(s.data.small,p,s.length+1);}else{s.capacity=s.length;s.data.ptr=(char*)p;}return s;}
static unsigned questId(const QStr*s){
 char id[201];if(!copyString(s,id,200))return 0;
 for(unsigned i=0;id[i];i++)if(id[i]>='A'&&id[i]<='Z')id[i]+=32;
 unsigned l=0,r=Q_CATALOG_COUNT;
 while(l<r){unsigned m=l+(r-l)/2;int c=strcmp(id,qCatalog[m]);if(!c)return m+1;if(c<0)r=m;else l=m+1;}return 0;
}
static int knownIndex(unsigned qid,int index){
 if(!qid||qid>Q_CATALOG_COUNT||!qManaged[qid-1])return 0;
 unsigned l=qIndexOffsets[qid-1],r=qIndexOffsets[qid];
 while(l<r){unsigned m=l+(r-l)/2;if(qEntryIndices[m]==index)return 1;if(index<qEntryIndices[m])r=m;else l=m+1;}return 0;
}
static int global(const char*name,int*out){
 void*e=*(void**)(host+0x98a010);if(!readable(e,8))return 0;
 void*w=*(void**)e;if(!readable(w,8)||*(void**)w!=host+0x7b7268||!readable(*(void**)w,0x120))return 0;
 QStr s=borrowed(name);void**v=*(void***)w;
 if(!((BYTE(*)(void*,const QStr*))v[0xf8/8])(w,&s))return 0;
 *out=((int(*)(void*,const QStr*))v[0x118/8])(w,&s);return 1;
}
static int logged(void){
 void*m=((void*(*)(void))(host+0x46e760))();if(!readable(m,24))return 0;
 void*p=((void*(*)(void*))(host+0x2ad480))(m);if(!readable(p,0x17c9))return 0;
 return ((BYTE(*)(void*))(host+0x3d0b20))(p)!=0;
}
static int sendNative(const char*text){
 void*m=((void*(*)(void))(host+0x46e760))();if(!readable(m,24))return 0;
 void*p=((void*(*)(void*))(host+0x2ad480))(m),*network=*(void**)m;
 if(!readable(p,0x17c9)||!readable(network,8))return 0;
 void*packet=((void*(*)(void*,BYTE))(host+0x3ca0a0))(network,0x8a);
 if(!readable(packet,8)||!readable(*(void**)packet,32))return 0;
 ((void(*)(void*,const char*,size_t))(host+0x3da10))((BYTE*)p+0x14c8,text,strlen(text));
 ((void(*)(void*,void*))(host+0x59c6e0))(packet,(BYTE*)p+8);
 ((void(*)(void*,BYTE))(*(void***)packet)[3])(packet,1);return 1;
}
static int actorId(const void*p,char*out){
 if(!readable(p,8)||!readable(*(void**)p,0x10))return 0;
 void*cell=((void*(*)(const void*))(host+0x28f4b0))(p);
 if(!readable(cell,0x38))return 0;
 const QStr*id=((const QStr*(*)(const void*))(host+0x300bf0))(cell);
 return copyString(id,out,160)&&out[0];
}
static void encodeHex(const char*in,char*out){static const char h[]="0123456789abcdef";unsigned n=0;
 for(unsigned i=0;in[i];i++){BYTE c=in[i];out[n++]=h[c>>4];out[n++]=h[c&15];}out[n]=0;}
static int sendEvent(QEvent*e){
 char line[512],hex[401];encodeHex(e->payload,hex);
 if(e->kind=='T')_snprintf(line,sizeof(line),"/btwquest event %u %u T %s %s",nonce,e->seq,hex,Q_PROFILE_DIGEST);
 else _snprintf(line,sizeof(line),"/btwquest event %u %u %c %u %d %s %s",nonce,e->seq,e->kind,e->qid,e->index,hex[0]?hex:"-",Q_PROFILE_DIGEST);
 line[511]=0;if(sendCommand(line)){e->sent=GetTickCount64();return 1;}return 0;
}
static void pump(void){
 ULONGLONG now=GetTickCount64();unsigned n=count<Q_WINDOW?count:Q_WINDOW;
 for(unsigned i=0;i<n;i++){QEvent*e=&events[(first+i)%Q_MAX];if(!e->sent||now-e->sent>=1500)sendEvent(e);}
}
static int acceptAck(unsigned ack){
 if(ack>nextSeq){
  if(count){serverReady=0;state&=~64u;state|=4;return 0;}
  nextSeq=ack; /* empty local log: server has the authoritative watermark */
  walAck=ack;if(!walSnapshot())return walFail();
 }
 if(ack<walAck){serverReady=0;state&=~64u;state|=4;return 0;}
 if(!walAccept(ack))return 0;
 while(count&&events[first].seq<=ack){first=(first+1)%Q_MAX;count--;}
 if(!count&&walBytes>65536u&&!walSnapshot())return walFail();return 1;
}
static int append(char kind,unsigned qid,int index,const char*payload){
 if(!serverReady||(state&8)||!nonce||GetCurrentThreadId()!=mainThread)return 0;
 if(kind=='I'&&count){QEvent*last=&events[(first+count-1)%Q_MAX];if(last->kind=='I'&&last->qid==qid&&last->index==index)return 1;}
 if(count==Q_MAX||nextSeq>=Q_SEQ_MAX){state|=8;serverReady=0;state&=~64u;return 0;}
 QEvent*e=&events[(first+count)%Q_MAX];memset(e,0,sizeof(*e));e->seq=nextSeq+1;e->qid=qid;e->index=index;e->kind=kind;
 memcpy(e->payload,payload,strlen(payload)+1);
 /* Rare quest metadata only: flush before suppressing the vanilla send. */
 if(!walAppend(e))return 0;nextSeq++;count++;
 if(count<=Q_WINDOW)sendEvent(e);return 1;
}
static void onEntry(void*p,const QStr*q,int index,const void*actor){
 qmInvalidate();
 unsigned id=questId(q);char actorName[161];
 if(qfFailure(id,index))return;
 if(serverReady&&id&&knownIndex(id,index)&&actorId(actor,actorName)&&append('E',id,index,actorName))return;
 if(serverReady&&(!id||!knownIndex(id,index)))state|=16;
 entryOriginal(p,q,index,actor);
}
static void onIndex(void*p,const QStr*q,int index){
 qmInvalidate();
 unsigned id=questId(q);if(qfFailure(id,index))return;if(id&&qManaged[id-1]&&append('I',id,index,""))return;
 if(serverReady&&(!id||!qManaged[id-1]))state|=16;indexOriginal(p,q,index);
}
static void onTopic(void*p,const QStr*topic){
 topicOriginal(p,topic); /* Keep the native localization->English mapping. */
 if(!serverReady||!readable((BYTE*)p+0x1d0,24))return;
 QStr*begin=*(QStr**)((BYTE*)p+0x1d0),*end=*(QStr**)((BYTE*)p+0x1d8);
 if((uintptr_t)end!=(uintptr_t)begin+32)return;
 char text[201];if(copyString(begin,text,200)&&text[0])append('T',0,0,text);else state|=16;
}
#include "map_runtime.h"
#include "head_policy.h"
#include "head_markers.h"
#include "target_requests100.h"
#include "items_runtime.h"
#include "target_runtime100.h"
#include "nif_markers.h"
#include "world_boss97.h"
#include "party_map126.h"
#include "topics_runtime.h"
#include "item_drop.h"
/* Actual local Journal hooks: stop a failed stage BEFORE index/finished state
 * mutates, including native/script/server paths. Network-only filtering is not
 * enough. Win64 ABI has three optional timestamp integers after actor. */
static void(*qfEntryOriginal)(void*,const QStr*,int,const void*,int,int,int);
static void(*qfIndexOriginal)(void*,const QStr*,int);
static void qfLocalEntry(void*p,const QStr*q,int index,const void*actor,int days,int month,int day){
 if(qfFailure(questId(q),index))return;qmInvalidate();qfEntryOriginal(p,q,index,actor,days,month,day);
}
static void qfLocalIndex(void*p,const QStr*q,int index){
 if(qfFailure(questId(q),index))return;qmInvalidate();qfIndexOriginal(p,q,index);
}
static HMODULE qtGuiAttempt;static int qtGuiReady;
static int qtNativeSend(const char*text){return sendCommand&&sendCommand(text);}
static int qtNativeDialogue(void){
 if(qmReady)return BtwUiFind("TopicsList")?1:0;
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui)return-1;
 if(gui!=qtGuiAttempt){qtGuiAttempt=gui;qtGuiReady=quest_check_module(gui,qmGuiSHA)&&BtwUiInit(gui);}
 if(!qtGuiReady)return-1;return BtwUiFind("TopicsList")?1:0;
}
static void absoluteJump(BYTE*out,void*target){out[0]=0xff;out[1]=0x25;memset(out+2,0,4);memcpy(out+6,&target,8);}
static int writeCode(BYTE*where,const void*bytes,unsigned n){DWORD old,unused;
 if(!VirtualProtect(where,n,PAGE_EXECUTE_READWRITE,&old))return 0;memcpy(where,bytes,n);
 int ok=VirtualProtect(where,n,old,&unused)!=0;if(!FlushInstructionCache(GetCurrentProcess(),where,n))ok=0;return ok;
}
static int restore(void){int ok=1;for(unsigned i=0;i<6;i++)if(installed[i]){
 if(memcmp(host+sites[i],patches[i],5)||!writeCode(host+sites[i],originalBytes[i],5)){state|=4;ok=0;}else installed[i]=0;
 }return ok;}
QAPI unsigned __cdecl BTWQuest_GetABI(void){return 1;}
QAPI unsigned __cdecl BTWQuest_GetVersion(void){return 0x00000704u;}
QAPI unsigned __cdecl BTWQuest_GetAdventureCount(void){return Q_ADV_COUNT;}
QAPI const char* __cdecl BTWQuest_GetAdventureDigest(void){return Q_ADV_DIGEST;}
QAPI const char* __cdecl BTWQuest_GetAdventureTitle(unsigned index){return index<Q_ADV_COUNT?qaTitles[index]:0;}
QAPI unsigned __cdecl BTWQuest_GetGiverCount(void){return Q_GIVER_COUNT;}
QAPI const char* __cdecl BTWQuest_GetGiverRefId(unsigned index){return index<Q_GIVER_COUNT?qaGiverIds[index]:0;}
QAPI const char* __cdecl BTWQuest_GetGiverName(unsigned index){return index<Q_GIVER_COUNT?qaGiverNames[index]:0;}
QAPI const char* __cdecl BTWQuest_GetAdventureGiver(unsigned index){return index<Q_ADV_COUNT?qaQuestGivers[index]:0;}
QAPI int __cdecl BTWQuest_OpenAdventureBoard(unsigned activeOnly){
 if(activeOnly>1||!(state&2)||!serverReady||GetCurrentThreadId()!=mainThread)return 0;
 return sendCommand(activeOnly?"/btwquests active":"/btwquests");
}
QAPI unsigned __cdecl BTWQuest_GetStatus(void){return state;}
QAPI unsigned __cdecl BTWQuest_GetPending(void){return count;}
QAPI unsigned __cdecl BTWQuest_GetMapStatus(void){return qmStatus;}
QAPI unsigned __cdecl BTWQuest_GetMapMarkerCount(void){return qmDrawn;}
QAPI unsigned __cdecl BTWQuest_GetNifStatus(void){return qnStatus;}
QAPI unsigned __cdecl BTWQuest_GetNifMarkerCount(void){return qnDrawn;}
QAPI unsigned __cdecl BTWQuest_GetHeadStatus(void){return(qhStatus&~8u)|((qhDrawn+qnHeads111)?8u:0u);}
QAPI unsigned __cdecl BTWQuest_GetHeadMarkerCount(void){return qhDrawn+qnHeads111;}
QAPI unsigned __cdecl BTWQuest_GetQuestItemCount(void){return QI_ITEM_COUNT;}
QAPI unsigned __cdecl BTWQuest_GetItemStatus(void){return(qiStatus&~8u)|((qiDrawn+qnItems111)?8u:0u);}
QAPI unsigned __cdecl BTWQuest_GetItemMarkerCount(void){return qiDrawn+qnItems111;}
QAPI unsigned __cdecl BTWQuest_GetDropStatus(void){return qdStatus|(qdPending&&walAck<qdPending?16u:0);}
QAPI unsigned __cdecl BTWQuest_GetTopicCount(void){return Q_TOPIC_COUNT;}
QAPI unsigned __cdecl BTWQuest_GetTopicStatus(void){return qtStatus;}
QAPI unsigned __cdecl BTWQuest_GetTopicsLoaded(void){return qtLoaded;}
QAPI int __cdecl BTWQuest_Initialize(void){
 if(state&1)return mainThread==GetCurrentThreadId();if(state&4)return 0;
 host=GetModuleHandleW(0);if(!quest_check_module(0,quest_host_sha256))return 0;
 sendCommand=sendNative;
 mainThread=GetCurrentThreadId();state=1;qmInitialize();qhInitialize();qiInitialize();qnInitialize();qmGetOrigin=qnMapOrigin;qmGetLiveXY=qnMapLiveXY;
 QTCallbacks callbacks={global,qtNativeSend,logged,qtNativeDialogue};qtInitialize(callbacks);return 1;
}
QAPI int __cdecl BTWQuest_Activate(void){
 if(!(state&1)||(state&4)||mainThread!=GetCurrentThreadId())return 0;if(state&2)return 1;
 for(unsigned i=0;i<3;i++){if(memcmp(host+sites[i],signatures[i],15))return 0;memcpy(originalBytes[i],signatures[i],15);}
 void*chain=0;
#ifndef BTW_QUEST_EMBEDDED72
 if(!qdPrevious(originalBytes[3],&chain))return 0;
#else
 /* Oblivion owns the only HUD drop interception and its count-gated GUI.
    Quest copies are destroyed by the server AFTER that same confirmation. */
 memcpy(originalBytes[3],signatures[3],15);
#endif
 for(unsigned i=4;i<6;i++){if(memcmp(host+sites[i],signatures[i],15))return 0;memcpy(originalBytes[i],signatures[i],15);}
 /* Pinned MWBase::Journal slots (clear, destructor, hasEntry, add, set, get). */
 if(*(void**)(host+0x7b1328+3*8)!=host+0x1e24c0||*(void**)(host+0x7b1328+4*8)!=host+0x1e3bd0||*(void**)(host+0x7b1328+5*8)!=host+0x1e2d80)return 0;
 HMODULE kernel=GetModuleHandleW(L"kernel32.dll");QAddUnwind add=(QAddUnwind)GetProcAddress(kernel,"RtlAddFunctionTable");
 deleteUnwind=(QDeleteUnwind)GetProcAddress(kernel,"RtlDeleteFunctionTable");if(!add||!deleteUnwind)return 0;
 for(uintptr_t delta=0x1000000;delta<=0x40000000;delta+=0x10000){page=VirtualAlloc(host+delta,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(page)break;}
 if(!page)return 0;
 void*targets[6]={(void*)onEntry,(void*)onIndex,(void*)onTopic,(void*)qdHud,(void*)qfLocalEntry,(void*)qfLocalIndex};
 static const BYTE pushUnwind[12]={1,5,4,0,5,0x70,4,0x60,3,0x30,2,0x50};
 static const BYTE saveUnwind[8]={1,5,2,0,5,0x34,3,0};
 for(unsigned i=0;i<6;i++){
  unsigned off=i*80,stolen=i==3?7:i==5?6:5;BYTE*r=page+off;absoluteJump(r,targets[i]);
  memcpy(r+16,originalBytes[i],stolen);absoluteJump(r+16+stolen,host+sites[i]+stolen);
  if(i==3&&chain)absoluteJump(r+16,chain);
  int64_t distance=(int64_t)(uintptr_t)r-(int64_t)(uintptr_t)(host+sites[i]+5);
  if(distance<(-2147483647ll-1)||distance>2147483647ll)goto fail;
  patches[i][0]=0xe9;int d=(int)distance;memcpy(patches[i]+1,&d,4);
  r[48]=1;memset(r+49,0,3);memcpy(r+56,i==2?saveUnwind:pushUnwind,i==2?8:12);
  if(i==5){static const BYTE setUnwind[8]={1,6,2,0,6,0x32,2,0x30};memcpy(r+56,setUnwind,8);}
  if(i==3){static const BYTE hudUnwind[8]={1,7,2,0,7,0x34,2,0};memcpy(r+56,hudUnwind,8);if(chain){r[56]=1;memset(r+57,0,7);}}
  unwindTable[i*2]=(QUnwind){off,off+14,off+48};unwindTable[i*2+1]=(QUnwind){off+16,off+16+stolen+14,off+56};
 }
 DWORD old;if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),page,4096)||!add(unwindTable,12,(ULONG_PTR)page))goto fail;
 unwindRegistered=1;entryOriginal=(void(*)(void*,const QStr*,int,const void*))(page+16);
 indexOriginal=(void(*)(void*,const QStr*,int))(page+96);topicOriginal=(void(*)(void*,const QStr*))(page+176);
 qdHudOriginal=(void(*)(void*,void*))(page+256);
#ifdef BTW_QUEST_EMBEDDED72
 qdStatus=32u; /* existing Core GUI + server confirmed destruction */
#else
 qdStatus=1;
#endif
 qfEntryOriginal=(void(*)(void*,const QStr*,int,const void*,int,int,int))(page+336);qfIndexOriginal=(void(*)(void*,const QStr*,int))(page+416);
 state|=2;for(unsigned i=0;i<6;i++){
#ifdef BTW_QUEST_EMBEDDED72
  if(i==3)continue;
#endif
  installed[i]=1;if(!writeCode(host+sites[i],patches[i],5)){
   if(!memcmp(host+sites[i],originalBytes[i],5))installed[i]=0;restore();state|=4;return 0;}}
 return 1;
fail:VirtualFree(page,0,MEM_RELEASE);page=0;return 0;
}
QAPI void __cdecl BTWQuest_Tick(void){
 if(!(state&2)||GetCurrentThreadId()!=mainThread)return;
 qwbTickFrame97();qiTick();qmTrackTransit();qmTick();qnHeadTick111();qeTick100();qtTick(GetTickCount64(),serverReady&&!(state&(4u|8u)),nonce);if(state&4)return;
 ULONGLONG now=GetTickCount64();if(now-lastPoll<(count?100:1000))return;lastPoll=now;
 if(!logged()){serverReady=0;state&=~64u;return;}
 int n=0,a=0,r=0;if(!global("btw_q_nonce",&n)||n<1||n>Q_SEQ_MAX){serverReady=0;state&=~64u;return;}
 unsigned key[4];
 for(unsigned i=0;i<4;i++){char name[32];int value;_snprintf(name,sizeof(name),"btw_q_key%u",i);
  if(!global(name,&value)||value<1||value>1048575){serverReady=0;state&=~64u;return;}key[i]=(unsigned)value;}
 int changedNonce=(unsigned)n!=nonce;
 if(changedNonce){
  qwbClear97();qnClear();qmNewSession();qtNewSession();qdPending=0;
  qiKnown=0;qiLiveCount=qiDrawn=0;qiLast=0;qhActorCount=0;qhLastScan=0;
  nonce=(unsigned)n;lastHello=0;serverReady=0;state&=~64u;
  if(!walReady||memcmp(walKey,key,16)){
   if(count)state|=32u; /* previous account log remains on disk */
   if(!walOpen(key))return;
  }
 }
 if(!walReady)return;
 if(changedNonce)for(unsigned i=0;i<count;i++){QEvent*e=&events[(first+i)%Q_MAX];if(e->kind=='D')qdPending=e->seq;}
 if(!global("btw_q_ack",&a)||a<0||a>Q_SEQ_MAX||!global("btw_q_ready",&r))return;
 if((unsigned)r!=Q_PROFILE_TOKEN){serverReady=0;state&=~64u;if(!lastHello||now-lastHello>=2000){char line[192];_snprintf(line,sizeof(line),"/btwquest hello %u %s %s",nonce,Q_PROFILE_DIGEST,walStream);if(sendCommand(line))lastHello=now;}return;}
 if(state&8)return;serverReady=1;state|=64;
 /* A forged/stray ACK must never skip unsent local events. */
 if(!acceptAck((unsigned)a))return;
 pump();
}
QAPI int __cdecl BTWQuest_Shutdown(unsigned flags){
 if(mainThread&&mainThread!=GetCurrentThreadId())return 0;if(count&&!(flags&1))return 0;
 if(!restore())return 0;
 if(unwindRegistered){if(!deleteUnwind||!deleteUnwind(unwindTable))return 0;unwindRegistered=0;}
 if(walReady&&!count)walSnapshot();walClose();
 pmDispose126();qwbDispose97();qnDispose();qtDispose();qtGuiAttempt=0;qtGuiReady=0;qiDispose();qhDispose();qmDispose();
 if(page&&!VirtualFree(page,0,MEM_RELEASE))return 0;page=0;state=0;nonce=nextSeq=first=count=0;
 serverReady=0;mainThread=0;lastPoll=lastHello=0;qdStatus=qdPending=0;return 1;
}
#ifndef BTW_QUEST_EMBEDDED72
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved){(void)reserved;if(reason==DLL_PROCESS_ATTACH){self=h;DisableThreadLibraryCalls(h);}return TRUE;}
#endif
