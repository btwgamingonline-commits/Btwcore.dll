#ifndef BTW_AUCTION_NATIVE_PROTOCOL80_H
#define BTW_AUCTION_NATIVE_PROTOCOL80_H
/* Pure protocol checks shared by the native adapter and executable tests. */
typedef struct {union{char small[16];char*heap;}data;uint64_t size,capacity;} BA80String;
typedef struct {BA80String ref;int count,charge;float enchant;int pad;BA80String soul;} BA80Item;
typedef struct {BA80Item*begin,*end,*capacity;} BA80Vector;
#define BA80_MAX_ITEMS 8192u
#define BA125_MAX_TARGETS 128u
static int ba80Copy(const BA80String*s,char*out,unsigned limit,int(*readableFn)(const void*,size_t)){
 if(!readableFn(s,sizeof(*s))||s->size>limit||s->capacity<s->size)return 0;
 if(s->capacity<16&&(s->capacity!=15||s->size>15))return 0;
 const char*p=s->capacity<16?s->data.small:s->data.heap;
 if(!readableFn(p,(size_t)s->size+1)||p[s->size])return 0;
 for(unsigned i=0;i<s->size;i++){unsigned char c=(unsigned char)p[i];if(!c||c<32||c==127)return 0;out[i]=(char)c;}
 out[s->size]=0;return 1;
}
static int ba80Equal(const char*a,const char*b){for(;;){unsigned char x=*a++,y=*b++;if(x!=y)return 0;if(!x)return 1;}}
/* 0: ordinary SET. -1: unsafe Auction SET. 1: checked generation and shadow. */
static int ba80Prepare(const BA80Vector*v,BA80Item*shadow,unsigned*number,unsigned*token,
 int(*readableFn)(const void*,size_t),int(*knownFn)(const char*)){
 uintptr_t a=(uintptr_t)v->begin,b=(uintptr_t)v->end,c=(uintptr_t)v->capacity;
 if(b<a||c<b||(b-a)%sizeof(BA80Item)||(b-a)/sizeof(BA80Item)>BA80_MAX_ITEMS)return -1;
 unsigned n=(unsigned)((b-a)/sizeof(BA80Item));if(n&&!readableFn(v->begin,b-a))return -1;
 unsigned markers=0,idx=0;*token=0;
 for(unsigned i=0;i<n;i++){char id[161];if(!ba80Copy(&v->begin[i].ref,id,160,readableFn))return -1;
  if(ba80Equal(id,"__btwauction_sync_v2"))return -1; /* Legacy full snapshot must never clear inventory. */
  if(ba80Equal(id,"__btwauction_sync_v3")){BA80Item*it=v->begin+i;char soul[161];unsigned bits;memcpy(&bits,&it->enchant,4);
   if(++markers!=1||it->count!=0||it->charge<=0||bits!=0xbf800000u||!ba80Copy(&it->soul,soul,160,readableFn)||soul[0])return -1;
   *token=(unsigned)it->charge;idx=i;
  }
 }
 if(!markers)return 0;
 if(n>BA125_MAX_TARGETS+1)return -1;
 unsigned used=0;
 for(unsigned i=0;i<n;i++)if(i!=idx){char id[161],soul[161];BA80Item*it=v->begin+i;unsigned bits;memcpy(&bits,&it->enchant,4);
  if(!ba80Copy(&it->ref,id,160,readableFn)||!id[0]||it->count<0||!ba80Copy(&it->soul,soul,160,readableFn)
   ||(bits&0x7f800000u)==0x7f800000u||(it->count&&!knownFn(id)))return -1;
  memcpy(shadow+used++,it,sizeof(*it));
 }
 *number=used;return 1;
}
/* Normal auction commands use SYSTEM. ACKs must be strictly parsed so no
 * arbitrary text can select an ordered channel. Channels match TES3MP0.8.1. */
static int ba80Channel(const char*s){
 const char*ack="/btwauctionack ";unsigned i=0;while(ack[i]&&s[i]==ack[i])i++;
 if(!ack[i]){unsigned long long token=0;unsigned digits=0;while(s[i]>='0'&&s[i]<='9'){token=token*10+(s[i++]-'0');if(token>2147483647u)return -1;digits++;}
  if(!digits||!token||s[i++]!=' '||!s[i]||s[i+1])return -1;
  return s[i]=='p'||s[i]=='f'?2:s[i]=='o'?3:s[i]=='w'?5:s[i]=='s'?0:-1;
 }
 const char*craft="/btwcraft ";i=0;while(craft[i]&&s[i]==craft[i])i++;
 if(!craft[i]&&s[i])return 0;
 const char*normal="/btwauction ";i=0;while(normal[i]&&s[i]==normal[i])i++;
 if(!normal[i]&&s[i])return 0;
 return ba80Equal(s,"/btwauctionready 2")||ba80Equal(s,"/btwauctionready 3")?0:-1;
}
#endif
