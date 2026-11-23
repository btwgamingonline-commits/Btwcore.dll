/* RC95 icon/text metadata only. No native item construction or 3D preview. */
#include "preview80.h"
#include "../skills/win_min.h"
extern void BTWCore_Log(const char*);
#include "exception93.h"
static const char*apFind128(const char*s,int c){for(;*s;s++)if(*s==c)return s;return 0;}
typedef struct{union{char small[16];char*heap;}data;uint64_t size,capacity;}APString80;
typedef struct{void*begin,*end,*capacity;}APVector80;
static BYTE*apHost80;static DWORD apThread80;static int apReady80,apFault95;static unsigned apLogged95;
static int apRead80(const void*p,size_t n){
#ifdef AP_TEST80
 return p&&(uintptr_t)p>4096&&n<0x10000000;
#else
 uintptr_t a=(uintptr_t)p,end=a+n;if(!a||!n||end<a)return 0;
 while(a<end){MEMORY_BASIC_INFORMATION m;if(!VirtualQuery((void*)a,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t e=(uintptr_t)m.BaseAddress+m.RegionSize;if(e<=a)return 0;a=e;}return 1;
#endif
}
static int apCopy80(char*out,size_t cap,const APString80*s){
 if(!cap||!apRead80(s,sizeof(*s))||s->size>s->capacity||s->size>65535)return 0;
 const char*p=s->capacity<16?s->data.small:s->data.heap;if(!apRead80(p,s->size+1)||p[s->size])return 0;
 size_t n=s->size<cap-1?s->size:cap-1;while(n<s->size&&n&&((BYTE)p[n]&0xc0)==0x80)n--;memcpy(out,p,n);out[n]=0;return 1;
}
static void*apWorld80(void){
 if(!apHost80||!apRead80(apHost80+0x98a010,8))return 0;void*env=*(void**)(apHost80+0x98a010);
 if(!apRead80(env,56))return 0;void*w=*(void**)env;
 return apRead80(w,0xb68)&&*(void**)w==apHost80+0x7b7268?w:0;
}

#ifndef AP_WORLD80
#define AP_WORLD80() apWorld80()
#endif


#include "item_records95.h"
static void apEscape95(char*out,size_t cap,const char*s){
 size_t n=0;for(size_t i=0;s[i];){unsigned char c=s[i];unsigned k=c<0x80?1:c<0xe0?2:c<0xf0?3:4;
  if(c=='#'){if(n+2>=cap)break;out[n++]='#';out[n++]='#';i++;continue;}
  if(n+k>=cap)break;unsigned j;for(j=1;j<k&&s[i+j]&&((BYTE)s[i+j]&0xc0)==0x80;j++){ /* skip continuation */ }if(j<k)break;
  memcpy(out+n,s+i,k);n+=k;i+=k;
 }out[n]=0;
}
static void apIcon95(char*out,size_t cap){
 const char*fallback="textures/btwauction/auction_button.png";char path[256];size_t n=strlen(out);int bad=!n||n>249;
 for(size_t i=0;i<n;i++){char c=out[i];path[i]=c=='\\'?'/':c;if((BYTE)c<32||c==':')bad=1;}path[n]=0;
 if(strstr(path,".."))bad=1;
 const char*ext=0;for(size_t i=0;i<n;i++)if(path[i]=='.')ext=path+i;if(!ext||(_stricmp(ext,".tga")&&_stricmp(ext,".dds")&&_stricmp(ext,".png")&&_stricmp(ext,".bmp")))bad=1;
 if(bad){memcpy(out,fallback,strlen(fallback)+1);return;}
 int prefixed=(n>=6&&(path[0]=='i'||path[0]=='I')&&(path[1]=='c'||path[1]=='C')&&(path[2]=='o'||path[2]=='O')&&(path[3]=='n'||path[3]=='N')&&(path[4]=='s'||path[4]=='S')&&path[5]=='/')||(n>=9&&!memcmp(path,"textures/",9));
 if(prefixed){memcpy(out,path,n+1);return;}
 if(n+7>cap){memcpy(out,fallback,strlen(fallback)+1);return;}memcpy(out,"icons/",6);memcpy(out+6,path,n+1);
}
static int apResolveRecords95(BAItem*it,void*world){
 const APSchema95*s=0;const BYTE*r=apItem95(world,it->refId,&s);if(!r)return 0;
 char name[256];if(!apCopy80(name,sizeof(name),(const APString80*)(r+s->name)))return 0;
 if(!name[0])memcpy(name,it->refId,strlen(it->refId)+1);
 if(!apCopy80(it->icon,sizeof(it->icon),(const APString80*)(r+s->icon)))it->icon[0]=0;
 apIcon95(it->icon,sizeof(it->icon));apEscape95(it->name,sizeof(it->name),name);it->model[0]=0;apStats95(it,r,s,world);return 1;
}
unsigned BTWAuctionPreview_Effects126(const BAItem*it,BAEffect126 out[BA_EFFECT_MAX126]){
 if(!it||!out)return 0;
 /* Identify only exact effect GMST tags at the beginning of each stats
  * row. No second record resolution or byte-for-byte formatter match. */
 unsigned count=0;
 for(const char*line=it->stats;*line&&count<BA_EFFECT_MAX126;){
  if(line[0]=='#'&&line[1]=='{'){
   const char*close=apFind128(line,'}');
   if(close&&close-line<96){size_t n=(size_t)(close-line)+1;
    for(unsigned i=0;i<143;i++)if(strlen(apEffectLabels95[i])==n&&!memcmp(line,apEffectLabels95[i],n)){
     out[count++]=(BAEffect126){(unsigned)(line-it->stats),i};break;
    }
   }
  }
  const char*end=line;while(*end&&*end!='\n'&&*end!='\r')end++;if(!*end)break;line=end+1;if(*end=='\r'&&*line=='\n')line++;
 }
 return count;
}
int BTWAuctionPreview_EffectIcon126(unsigned id,char out[256]){
 if(!out||id>=143||!apHost80||apFault95||GetCurrentThreadId()!=apThread80)return 0;
 out[0]=0;BYTE*w=AP_WORLD80();if(!w)return 0;
 /* The same verified MGEF map and mIcon member used by offhand_hud_runtime.h. */
 BYTE*map=w+0x28+0x9b0;if(!apRead80(map,8))return 0;
 BYTE*head=*(BYTE**)map;if(!apRead80(head,0x20))return 0;
 BYTE*node=*(BYTE**)(head+8);
 for(unsigned n=0;n<128&&node!=head;n++){
  if(!apRead80(node,0x28)||node[0x19])return 0;
  int key=*(int*)(node+0x20);
  if((int)id==key){
   char raw[224];if(!apCopy80(raw,sizeof(raw),(APString80*)(node+0x28+0x48))||!raw[0])return 0;
   if(strstr(raw,"..")||strstr(raw,":")||raw[0]=='/'||raw[0]=='\\')return 0;
#ifdef _WIN32
   void*env=*(void**)(apHost80+0x98a010u);if(!apRead80(env,32))return 0;
   void*wm=*(void**)((BYTE*)env+24);
   if(!apRead80(wm,8)||*(void**)wm!=apHost80+0x7a44a0u)return 0;
   /* Use the bordered native icon variant, as the stock spell GUI does. */
   char icon[256];size_t base=0,len=strlen(raw);
   for(size_t i=0;i<len;i++)if(raw[i]=='/'||raw[i]=='\\')base=i+1;
   memcpy(icon,raw,base);
   if(raw[base]=='b'&&raw[base+1]=='_')memcpy(icon+base,raw+base,len-base+1);
   else{icon[base]='b';icon[base+1]='_';memcpy(icon+base+2,raw+base,len-base+1);}
   APString80 input={0},corrected={0};input.size=strlen(icon);input.capacity=input.size<16?15:input.size;
   if(input.capacity<16)memcpy(input.data.small,icon,input.size+1);else input.data.heap=icon;
   corrected.capacity=15;
   ((void*(*)(void*,APString80*,const APString80*))(apHost80+0xdea60u))(wm,&corrected,&input);
   int ok=apCopy80(out,256,&corrected)&&out[0];
   if(ok)for(char*p=out;*p;p++)if(*p=='\\')*p='/';
   ((void(*)(APString80*))(apHost80+0x03d670u))(&corrected);
   return ok;
#else
   memcpy(out,raw,strlen(raw)+1);return 1;
#endif
  }
  node=*(BYTE**)(node+((int)id<key?0:0x10));
 }
 return 0;
}
typedef struct{BAItem item;ULONGLONG until;BYTE valid;}APResolveCache80;
static APResolveCache80 apResolved80[56];static unsigned apResolveNext80;static void*apResolveWorld80;
int BTWAuctionPreview_Resolve80(BAItem*it){
 if(!it||!it->refId[0]||strlen(it->refId)>160||!it->count||apFault95)return 0;it->model[0]=0;
 if(!apReady80&&!BTWAuctionPreview_Start80())return 0;
 if(GetCurrentThreadId()!=apThread80)return 0;void*world=AP_WORLD80();if(!world)return 0;ULONGLONG now=GetTickCount64();
 if(world!=apResolveWorld80){memset(apResolved80,0,sizeof(apResolved80));apResolveWorld80=world;}
 for(unsigned i=0;i<56;i++){APResolveCache80*c=&apResolved80[i];const BAItem*v=&c->item;
  if(c->valid&&now<c->until&&it->count==v->count&&it->charge==v->charge&&it->enchantmentCharge==v->enchantmentCharge&&!strcmp(it->refId,v->refId)&&!strcmp(it->soul,v->soul)){
   memcpy(it->name,v->name,sizeof(it->name));memcpy(it->icon,v->icon,sizeof(it->icon));memcpy(it->stats,v->stats,sizeof(it->stats));return 1;
  }
 }
 int ok=0,logged95=0;
#ifdef _WIN32
 __try {
#endif
 if(apLogged95<16u){apLogged95++;logged95=1;BTWCore_Log("Auction95 metadata: read-only records.begin");}
 ok=apResolveRecords95(it,world);
 if(logged95)BTWCore_Log(ok?"Auction95 metadata: read-only records.ready":"Auction95 metadata: record absent or malformed; safe fallback");
#ifdef _WIN32
 } __except(auction_exception93(_exception_code(),_exception_info(),"read-only ESM item metadata95")){apFault95=1;return 0;}
#endif
 if(!ok)return 0;APResolveCache80*c=&apResolved80[apResolveNext80++%56];c->item=*it;c->until=now+15000;c->valid=1;return 1;
}
typedef struct{char id[161];unsigned category;ULONGLONG until;}APCategory90;
static APCategory90 apCategories90[512];static unsigned apCategoryNext90;static void*apCategoryWorld90;
static unsigned apCategory95(void*world,const char*id){
 unsigned type=apRecord95(world,id),category=0;
 switch(type){case 0x50414557:category=1;break;case 0x4f4d5241:case 0x544f4c43:category=2;break;case 0x48434c41:category=4;break;
 case 0x4b4f4f42:case 0x41505041:case 0x52474e49:case 0x4847494c:case 0x4b434f4c:case 0x4353494d:case 0x424f5250:case 0x41504552:category=8;break;default:break;}
 const APSchema95*s=0;const BYTE*r=apItem95(world,id,&s);char enchant[161];
 if(r&&s->enchant&&apCopy80(enchant,sizeof(enchant),(const APString80*)(r+s->enchant))&&enchant[0])category|=4;return category;
}
unsigned BTWAuctionPreview_Category90(const char*id){
 if(!id||!id[0]||strlen(id)>160||apFault95)return 0;
 if(!apReady80&&!BTWAuctionPreview_Start80())return 0;
 if(GetCurrentThreadId()!=apThread80)return 0;void*world=AP_WORLD80();if(!world)return 0;
 ULONGLONG now=GetTickCount64();if(world!=apCategoryWorld90){memset(apCategories90,0,sizeof(apCategories90));apCategoryWorld90=world;}
 for(unsigned i=0;i<512;i++)if(now<apCategories90[i].until&&!apCmp95(id,apCategories90[i].id))return apCategories90[i].category;
 unsigned category=0;
#ifdef _WIN32
 __try {
#endif
 category=apCategory95(world,id);
#ifdef _WIN32
 } __except(auction_exception93(_exception_code(),_exception_info(),"read-only ESM category95")){apFault95=1;return 0;}
#endif
 APCategory90*c=&apCategories90[apCategoryNext90++%512];memset(c,0,sizeof(*c));memcpy(c->id,id,strlen(id)+1);c->category=category;c->until=now+30000;return category;
}
void BTWAuctionPreview_Frame80(const BAFrame*f,void**images,int hover,float dt){(void)f;(void)images;(void)hover;(void)dt;}
int BTWAuctionPreview_Start80(void){
 if(apReady80)return apThread80==GetCurrentThreadId();apHost80=GetModuleHandleW(0);if(!apHost80)return 0;
 /* Check World::getStore byte pattern only. Never call it or item methods. */
 static const BYTE store[]={0x48,0x8d,0x41,0x28,0xc3};
 if(!apRead80(apHost80+0x26a200u,sizeof(store))||memcmp(apHost80+0x26a200u,store,sizeof(store)))return 0;
 apThread80=GetCurrentThreadId();apReady80=1;BTWCore_Log("Auction95: record-only icons/text; native item construction and 3D disabled");return 1;
}
void BTWAuctionPreview_Shutdown80(void){
 if(!apReady80||GetCurrentThreadId()!=apThread80)return;
 memset(apResolved80,0,sizeof(apResolved80));memset(apCategories90,0,sizeof(apCategories90));apResolveNext80=apCategoryNext90=0;apResolveWorld80=apCategoryWorld90=0;apReady80=0;apThread80=0;apFault95=0;apLogged95=0;
}
