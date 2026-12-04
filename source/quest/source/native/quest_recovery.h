/* Durable metadata and server-authoritative drop-intent log. Called only on the engine thread. No file I/O in an
 * idle frame. Event records are flushed before vanilla sending is intercepted.
 * Quest result scripts and rewards are never replayed. D records carry only bounded drop selectors; server receipts make their replay idempotent. */
#define Q_WAL_LIMIT (16u*1024u*1024u)
#define Q_INVALID ((HANDLE)(intptr_t)-1)
BOOL CreateDirectoryW(const wchar_t*,void*);
DWORD GetEnvironmentVariableW(const wchar_t*,wchar_t*,DWORD);
BOOL FlushFileBuffers(HANDLE);
BOOL MoveFileExW(const wchar_t*,const wchar_t*,DWORD);
LONG BCryptGenRandom(void*,BYTE*,ULONG,ULONG);
#pragma pack(push,1)
typedef struct {char magic[8];unsigned version,key[4],baseline;char profile[65],stream[33];unsigned crc;} QWalHeader;
typedef struct {unsigned tag,seq,qid;int index;char kind,payload[201];unsigned crc;} QWalRecord;
#pragma pack(pop)
static HANDLE walFile;
static unsigned walKey[4],walBytes,walAck;
static int walReady;
static char walStream[33];
static wchar_t walPath[1024];
static unsigned walCRC(const void*p,unsigned n){
 const BYTE*b=p;unsigned c=0xffffffffu;
 for(unsigned i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^(0xedb88320u&-(c&1u));}
 return ~c;
}
static int walWrite(HANDLE file,const void*p,unsigned n){DWORD written=0;
 return WriteFile(file,p,n,&written,0)&&written==n;
}
static void walClose(void){if(walFile&&walFile!=Q_INVALID)CloseHandle(walFile);walFile=0;walReady=0;}
static int walFail(void){state|=128u;serverReady=0;state&=~64u;walClose();return 0;}
static void walRecord(QWalRecord*r,const QEvent*e){
 memset(r,0,sizeof(*r));r->tag=1;r->seq=e->seq;r->qid=e->qid;r->index=e->index;r->kind=e->kind;
 memcpy(r->payload,e->payload,sizeof(r->payload));r->crc=walCRC(r,offsetof(QWalRecord,crc));
}
static int walSnapshot(void){
 wchar_t temp[1050];wcscpy(temp,walPath);wcscat(temp,L".tmp");
 HANDLE file=CreateFileW(temp,0x40000000u,0,0,2,FILE_ATTRIBUTE_NORMAL,0);
 if(file==Q_INVALID)return 0;
 QWalHeader h;memset(&h,0,sizeof(h));memcpy(h.magic,"BTWQWAL2",8);h.version=2;
 memcpy(h.key,walKey,sizeof(h.key));h.baseline=walAck;memcpy(h.profile,Q_PROFILE_DIGEST,65);
 memcpy(h.stream,walStream,33);h.crc=walCRC(&h,offsetof(QWalHeader,crc));
 int ok=walWrite(file,&h,sizeof(h));
 for(unsigned i=0;ok&&i<count;i++){QWalRecord r;walRecord(&r,&events[(first+i)%Q_MAX]);ok=walWrite(file,&r,sizeof(r));}
 if(ok)ok=FlushFileBuffers(file)!=0;CloseHandle(file);
 if(!ok)return 0;
 if(walFile&&walFile!=Q_INVALID){CloseHandle(walFile);walFile=0;}
 if(!MoveFileExW(temp,walPath,1u|8u))return 0;
 walBytes=sizeof(h)+count*sizeof(QWalRecord);
 walFile=CreateFileW(walPath,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 return walFile!=Q_INVALID;
}
static int walOpen(const unsigned key[4]){
 walClose();first=count=nextSeq=walAck=0;memcpy(walKey,key,sizeof(walKey));
 wchar_t folder[1024];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",folder,800);
 if(!n||n>=800)return walFail();wcscat(folder,L"\\MorrowindBTW");CreateDirectoryW(folder,0);
 wcscat(folder,L"\\QuestRecovery");CreateDirectoryW(folder,0);
 _snwprintf(walPath,1024,L"%ls\\%05x%05x%05x%05x-%hs.wal",folder,key[0],key[1],key[2],key[3],Q_PROFILE_DIGEST);
 walPath[1023]=0;
 HANDLE file=CreateFileW(walPath,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(file==Q_INVALID){
  /* Only FILE_NOT_FOUND is a new stream; access errors must not overwrite a log. */
  if(GetLastError()!=2)return walFail();BYTE random[16];static const char hex[]="0123456789abcdef";
  if(BCryptGenRandom(0,random,16,2)<0)return walFail();
  for(unsigned i=0;i<16;i++){walStream[i*2]=hex[random[i]>>4];walStream[i*2+1]=hex[random[i]&15];}walStream[32]=0;
  if(!walSnapshot())return walFail();walReady=1;return 1;
 }
 LARGE_INTEGER size;QWalHeader h;DWORD got=0;
 int ok=GetFileSizeEx(file,&size)&&size.QuadPart>=(LONGLONG)sizeof(h)&&size.QuadPart<=Q_WAL_LIMIT;
 if(ok)ok=ReadFile(file,&h,sizeof(h),&got,0)&&got==sizeof(h)&&!memcmp(h.magic,"BTWQWAL2",8)&&h.version==2
  &&!memcmp(h.key,key,16)&&!memcmp(h.profile,Q_PROFILE_DIGEST,65)&&h.stream[32]==0
  &&h.crc==walCRC(&h,offsetof(QWalHeader,crc))&&h.baseline<=Q_SEQ_MAX;
 if(ok){for(unsigned i=0;i<32;i++)if(!((h.stream[i]>='0'&&h.stream[i]<='9')||(h.stream[i]>='a'&&h.stream[i]<='f')))ok=0;}
 unsigned offset=sizeof(h);
 if(ok){memcpy(walStream,h.stream,33);walAck=nextSeq=h.baseline;
  while(offset+sizeof(QWalRecord)<=(unsigned)size.QuadPart){
   QWalRecord r;if(!ReadFile(file,&r,sizeof(r),&got,0)||got!=sizeof(r)||r.crc!=walCRC(&r,offsetof(QWalRecord,crc))){ok=0;break;}
   offset+=sizeof(r);
   if(r.tag==2){
    if(r.seq<walAck||r.seq>nextSeq){ok=0;break;}walAck=r.seq;
    while(count&&events[first].seq<=walAck){first=(first+1)%Q_MAX;count--;}
   }else if(r.tag==1){
    if(r.seq!=nextSeq+1||r.seq>Q_SEQ_MAX||count==Q_MAX||r.payload[200]!=0
      ||(r.kind!='E'&&r.kind!='I'&&r.kind!='T'&&r.kind!='D')
      ||((r.kind=='E'||r.kind=='I')&&(!r.qid||r.qid>Q_CATALOG_COUNT))
      ||(r.kind=='D'&&(!r.qid||r.qid>QF_ITEM_COUNT||r.index<=0))){ok=0;break;}
    QEvent*e=&events[(first+count)%Q_MAX];memset(e,0,sizeof(*e));e->seq=r.seq;e->qid=r.qid;e->index=r.index;e->kind=r.kind;
    memcpy(e->payload,r.payload,201);count++;nextSeq=r.seq;
   }else{ok=0;break;}
  }
 }
 CloseHandle(file);if(!ok)return walFail();
 /* A partial last record was never acknowledged as a committed enqueue.
  * Rebuild atomically rather than appending behind an incomplete record. */
 if(!walSnapshot())return walFail();walReady=1;return 1;
}
static int walAppend(const QEvent*e){
 if(!walReady||walBytes+sizeof(QWalRecord)>Q_WAL_LIMIT)return walFail();
 QWalRecord r;walRecord(&r,e);
 if(!walWrite(walFile,&r,sizeof(r))||!FlushFileBuffers(walFile))return walFail();walBytes+=sizeof(r);return 1;
}
static int walAccept(unsigned ack){
 if(ack==walAck)return 1;
 if(ack<walAck)return 0;
 QWalRecord r;memset(&r,0,sizeof(r));r.tag=2;r.seq=ack;r.crc=walCRC(&r,offsetof(QWalRecord,crc));
 if(!walReady||walBytes+sizeof(r)>Q_WAL_LIMIT||!walWrite(walFile,&r,sizeof(r))||!FlushFileBuffers(walFile))return walFail();
 walBytes+=sizeof(r);walAck=ack;return 1;
}
