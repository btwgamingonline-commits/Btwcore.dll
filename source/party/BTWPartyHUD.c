#include "../integration/host_fingerprint.h"
#include "../integration/module_api.h"
#include "win_min.h"
int _vsnprintf(char *,size_t,const char *,__builtin_va_list);
static int safe_format(char *out,size_t cap,const char *fmt,...){
 if(!cap)return -1;__builtin_va_list args;__builtin_va_start(args,fmt);
 int r=_vsnprintf(out,cap,fmt,args);__builtin_va_end(args);out[cap-1]=0;return r;
}
#define _snprintf safe_format

typedef struct {union {char small[16];char *heap;} data;uint64_t size,capacity;} NativeString;
typedef struct {float r,g,b,a;} Colour;
_Static_assert(sizeof(NativeString)==32,"MSVC string ABI");

#define PARTY_MAX 3
#define NAME_MAX_BYTES 48
#define PARTY_BAR_W 65
#define PARTY_BAR_H 12
#define PARTY_ROW_H 64
#define PARTY_ROOT_W 220
#define CRED_MAX 32
#define CRED_PAGE_SIZE 10
#define CRED_NAME_MAX 96
#define CRED_BLOB_MAX 512
#define CRYPTPROTECT_UI_FORBIDDEN 0x1u

typedef struct {DWORD OriginalFirstThunk,TimeDateStamp,ForwarderChain,Name,FirstThunk;} ImportDescX;
typedef struct {DWORD cbData;BYTE *pbData;} DATA_BLOB_X;
typedef struct {char name[CRED_NAME_MAX];BYTE blob[CRED_BLOB_MAX];DWORD blobLen;} Credential;
typedef struct {
 int active,pid,hp,mp,fp,hpc,hpm,mpc,mpm,fpc,fpm,hpb,hpx;
 char name[NAME_MAX_BYTES+1];
} PartySlotCache;
typedef struct {int valid,x,y,w,h;} WidgetRect;

static unsigned char *host;
static int ready,failed;static volatile int initializing;
static uintptr_t guiLo,guiHi;
static wchar_t logpath[MAX_PATH],iniPath[MAX_PATH],credPath[MAX_PATH],configDir[MAX_PATH];
static DWORD uiThread;
static ULONGLONG lastPoll;
static int lastRevision=-1,lastMetaRevision=-1,lastStatsRevision=-1,lastCount=-1,lastProto,lastSession,partyShown,partyNeedsRender;
static int lastRootX=-100000,lastRootY=-100000,lastRootW=-1,lastRootH=-1;
static PartySlotCache partyCache[PARTY_MAX];
static int partyBarW=PARTY_BAR_W,partyBarH=PARTY_BAR_H,partyRootW=PARTY_ROOT_W,partyX,partyGap;
static void *lastWorld;

static void *root,*slotRoot[PARTY_MAX],*slotName[PARTY_MAX];
static void *hpBar[PARTY_MAX],*mpBar[PARTY_MAX],*fatBar[PARTY_MAX];
static void *hpCrystal[PARTY_MAX];
static int hpFx183;
static void *hpText[PARTY_MAX],*mpText[PARTY_MAX],*fatText[PARTY_MAX];

static void *(*gui_instance)(void);
static void *(*gui_find_widget)(void *,const NativeString *,unsigned char);
static void *(*create_root)(void *,const NativeString *,const NativeString *,int,int,int,int,unsigned,const NativeString *,const NativeString *);
static void *(*create_widget)(void *,const NativeString *,const NativeString *,int,int,int,int,unsigned,const NativeString *);
static void (*widget_visible)(void *,unsigned char),(*set_coord)(void *,int,int,int,int),(*font_height)(void *,int),(*text_align)(void *,unsigned);
static void (*button_selected)(void *,unsigned char),(*destroy_widget)(void*,void*);
static void (*ustring_ctor)(void *,const char *),(*ustring_dtor)(void *),(*text_caption)(void *,const void *);
static const char *(*ustring_utf8)(const void *);
static const void *(*edit_get_caption)(void *),*(*text_get_caption)(void *);
static void (*edit_set_caption)(void *,const void *);
static unsigned char (*edit_get_password)(void *);
static void (*image_texture)(void *,const NativeString *),(*progress_range)(void *,size_t),(*progress_pos)(void *,size_t),(*property)(void *,const NativeString *,const NativeString *);
static int (*view_width)(void *),(*view_height)(void *),(*absolute_left)(void *),(*absolute_top)(void *),(*crop_width)(void *),(*crop_height)(void *);
static void *(*input_instance)(void),*(*mouse_focus)(void *);

typedef BOOL (WINAPI *FnCryptProtectData)(DATA_BLOB_X*,const wchar_t*,DATA_BLOB_X*,void*,void*,DWORD,DATA_BLOB_X*);
typedef BOOL (WINAPI *FnCryptUnprotectData)(DATA_BLOB_X*,wchar_t**,DATA_BLOB_X*,void*,void*,DWORD,DATA_BLOB_X*);
typedef HANDLE (WINAPI *FnLocalFree)(HANDLE);
static FnCryptProtectData crypt_protect; static FnCryptUnprotectData crypt_unprotect; static FnLocalFree local_free;

static Credential creds[CRED_MAX];static int credCount;
static void *credEdit,*credOk,*credSelector,*credList,*credEmpty,*credChoice[CRED_PAGE_SIZE],*credPrev,*credNext,*credPageText,*loginHistoryButton;
static int credChoiceMap[CRED_PAGE_SIZE],credChoiceCount,credListOpen,credWasPassword,credWasLoginLike,credLoginScreen;
static int credFilteredMap[CRED_MAX],credFilteredCount,credPage;
static char credLastText[256],credLastLabel[256],credCandidate[CRED_NAME_MAX],credPending[CRED_NAME_MAX];
static ULONGLONG credCandidateAt;
static void *loginMain,*loginLabelServer,*loginEditServer,*loginEditPort;
static WidgetRect loginServerLabelRect,loginServerRect,loginPortRect;
static unsigned char (*origMouseMove)(void*,int,int,int),(*origMousePress)(void*,int,int,int),(*origKeyPress)(void*,int,unsigned int);

static const unsigned char expected_exe[32]=BTW_HOST_SHA256_BYTES;
static const unsigned char expected_gui[32]={0xf9,0x61,0xea,0x0c,0x48,0x3d,0x00,0xe6,0x69,0x79,0xd4,0xb0,0xbb,0x63,0x00,0x15,0x07,0xb7,0x58,0xe8,0x6b,0xff,0x17,0x34,0x64,0x4d,0x04,0xbb,0x88,0x8c,0xef,0xd7};

static int readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&n<=end-a;}
static NativeString borrowed(const char *text){NativeString s={0};s.size=strlen(text);if(s.size<16){memcpy(s.data.small,text,s.size+1);s.capacity=15;}else{s.data.heap=(char *)text;s.capacity=s.size;}return s;}
static void log_line(const char *s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static int widget_alive(void *w){if(!w||!readable(w,16))return 0;uintptr_t v=(uintptr_t)*(void **)w;return v>=guiLo&&v<guiHi;}
static void caption(void *w,const char *text){if(!w||!widget_alive(w))return;unsigned char u[256] __attribute__((aligned(16)))={0};ustring_ctor(u,text);text_caption(w,u);ustring_dtor(u);}
static void set_no_input(void *w){if(!w)return;NativeString k=borrowed("NeedMouse"),v=borrowed("false");property(w,&k,&v);k=borrowed("NeedKey");property(w,&k,&v);k=borrowed("InheritsPick");property(w,&k,&v);}
static void *make(void *parent,const char *type,const char *skin,const char *name,int x,int y,int w,int h){NativeString t=borrowed(type),s=borrowed(skin),n=borrowed(name);void *v=create_widget(parent,&t,&s,x,y,w,h,0,&n);if(v)set_no_input(v);return v;}
static void *make_input(void *parent,const char *type,const char *skin,const char *name,int x,int y,int w,int h){NativeString t=borrowed(type),s=borrowed(skin),n=borrowed(name);return create_widget(parent,&t,&s,x,y,w,h,0,&n);}
static void *crop_this(void *w){return w?(char *)w+8:0;}
static void *find_widget(const char *name){if(!gui_find_widget||!gui_instance)return 0;NativeString n=borrowed(name);return gui_find_widget(gui_instance(),&n,0);}
static int w_left(void *w){return w&&absolute_left?absolute_left(crop_this(w)):0;}
static int w_top(void *w){return w&&absolute_top?absolute_top(crop_this(w)):0;}
static int w_width(void *w){return w&&crop_width?crop_width(crop_this(w)):0;}
static int w_height(void *w){return w&&crop_height?crop_height(crop_this(w)):0;}
static void cache_child_rect(void *parent,void *w,WidgetRect *r){if(!r||r->valid||!parent||!w||!widget_alive(parent)||!widget_alive(w))return;r->x=w_left(w)-w_left(parent);r->y=w_top(w)-w_top(parent);r->w=w_width(w);r->h=w_height(w);r->valid=1;}
static void login_reflow(int open,int dropH){if(!credLoginScreen)return;loginMain=find_widget("_Main");loginLabelServer=find_widget("LabelServer");loginEditServer=find_widget("EditServer");loginEditPort=find_widget("EditPort");if(!loginMain||!widget_alive(loginMain))return;cache_child_rect(loginMain,loginLabelServer,&loginServerLabelRect);cache_child_rect(loginMain,loginEditServer,&loginServerRect);cache_child_rect(loginMain,loginEditPort,&loginPortRect);int d=open?dropH:0;if(loginServerLabelRect.valid&&loginLabelServer&&widget_alive(loginLabelServer))set_coord(loginLabelServer,loginServerLabelRect.x,loginServerLabelRect.y+d,loginServerLabelRect.w,loginServerLabelRect.h);if(loginServerRect.valid&&loginEditServer&&widget_alive(loginEditServer))set_coord(loginEditServer,loginServerRect.x,loginServerRect.y+d,loginServerRect.w,loginServerRect.h);if(loginPortRect.valid&&loginEditPort&&widget_alive(loginEditPort))set_coord(loginEditPort,loginPortRect.x,loginPortRect.y+d,loginPortRect.w,loginPortRect.h);}
static int clamp100(int v){return v<0?0:(v>100?100:v);}static int percent_of(int cur,int max){if(max<=0)return 0;long long v=((long long)cur*100+(max/2))/max;return clamp100((int)v);}
static int icontains_ascii(const char *s,const char *q){if(!s||!q||!*q)return 0;for(;*s;s++){const char *a=s,*b=q;while(*a&&*b){char ca=*a,cb=*b;if(ca>='A'&&ca<='Z')ca+=32;if(cb>='A'&&cb<='Z')cb+=32;if(ca!=cb)break;a++;b++;}if(!*b)return 1;}return 0;}
static int contains_raw(const char *s,const char *q){if(!s||!q||!*q)return 0;for(;*s;s++){const char *a=s,*b=q;while(*a&&*b&&*a==*b){a++;b++;}if(!*b)return 1;}return 0;}
static void copy_text(char *dst,size_t cap,const char *src){if(!cap)return;size_t n=src?strlen(src):0;if(n>=cap)n=cap-1;if(n)memcpy(dst,src,n);dst[n]=0;}
static int login_like(const char *label){return icontains_ascii(label,"login")||icontains_ascii(label,"account")||icontains_ascii(label,"character")||icontains_ascii(label,"name")||contains_raw(label,"логин")||contains_raw(label,"Логин")||contains_raw(label,"ЛОГИН")||contains_raw(label,"аккаунт")||contains_raw(label,"Аккаунт")||contains_raw(label,"персонаж")||contains_raw(label,"Персонаж")||contains_raw(label,"имя")||contains_raw(label,"Имя");}
static int password_like(const char *label){return icontains_ascii(label,"password")||icontains_ascii(label,"passphrase")||contains_raw(label,"пароль")||contains_raw(label,"Пароль")||contains_raw(label,"ПАРОЛЬ");}
static size_t caption_utf8(void *w,int edit,char *out,size_t cap){if(!out||!cap)return 0;out[0]=0;if(!w||!ustring_utf8)return 0;const void *u=edit?(edit_get_caption?edit_get_caption(w):0):(text_get_caption?text_get_caption(w):0);const char *p=u?ustring_utf8(u):0;if(!p)return 0;size_t n=strlen(p);if(n>=cap)n=cap-1;memcpy(out,p,n);out[n]=0;return n;}
static void edit_caption(void *w,const char *text){if(!w||!edit_set_caption)return;unsigned char u[256] __attribute__((aligned(16)))={0};ustring_ctor(u,text?text:"");edit_set_caption(w,u);ustring_dtor(u);}
static int hexv(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static void hex_encode(const BYTE *src,DWORD n,char *out,size_t cap){static const char h[]="0123456789abcdef";size_t need=(size_t)n*2;if(!out||cap<=need){if(out&&cap)out[0]=0;return;}for(DWORD i=0;i<n;i++){out[i*2]=h[src[i]>>4];out[i*2+1]=h[src[i]&15];}out[need]=0;}
static DWORD hex_decode(const char *src,BYTE *out,DWORD cap){DWORD n=0;if(!src)return 0;while(src[0]&&src[1]&&n<cap){int a=hexv(src[0]),b=hexv(src[1]);if(a<0||b<0)break;out[n++]=(BYTE)((a<<4)|b);src+=2;}return n;}
static int cred_find(const char *name){for(int i=0;i<credCount;i++)if(!strcmp(creds[i].name,name))return i;return -1;}
static void secure_zero(void *p,size_t n){volatile BYTE *b=(volatile BYTE *)p;while(n--)*b++=0;}
static int protect_password(const char *plain,BYTE *out,DWORD *outLen){if(!crypt_protect||!local_free||!plain||!out||!outLen)return 0;DATA_BLOB_X in={(DWORD)(strlen(plain)+1),(BYTE *)plain},enc={0};if(!crypt_protect(&in,L"BTWPartyHUD credential",0,0,0,CRYPTPROTECT_UI_FORBIDDEN,&enc)||!enc.pbData||enc.cbData>CRED_BLOB_MAX){if(enc.pbData)local_free(enc.pbData);return 0;}memcpy(out,enc.pbData,enc.cbData);*outLen=enc.cbData;secure_zero(enc.pbData,enc.cbData);local_free(enc.pbData);return 1;}
static int unprotect_password(const Credential *c,char *out,size_t cap){if(!crypt_unprotect||!local_free||!c||!c->blobLen||!out||cap<2)return 0;DATA_BLOB_X in={c->blobLen,(BYTE *)c->blob},dec={0};if(!crypt_unprotect(&in,0,0,0,0,CRYPTPROTECT_UI_FORBIDDEN,&dec)||!dec.pbData||!dec.cbData){if(dec.pbData)local_free(dec.pbData);return 0;}size_t n=dec.cbData;while(n&&dec.pbData[n-1]==0)n--;if(n>=cap)n=cap-1;memcpy(out,dec.pbData,n);out[n]=0;secure_zero(dec.pbData,dec.cbData);local_free(dec.pbData);return 1;}
static void file_write(HANDLE f,const char *s){if(!f||f==INVALID_HANDLE_VALUE||!s)return;DWORD n;WriteFile(f,s,(DWORD)strlen(s),&n,0);}
static int save_credentials(void){CreateDirectoryW(configDir,0);HANDLE f=CreateFileW(credPath,0x40000000u,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return 0;file_write(f,"BTWPHC2\r\n");for(int i=0;i<credCount;i++){char uh[CRED_NAME_MAX*2+2],ph[CRED_BLOB_MAX*2+2];hex_encode((BYTE *)creds[i].name,(DWORD)strlen(creds[i].name),uh,sizeof(uh));hex_encode(creds[i].blob,creds[i].blobLen,ph,sizeof(ph));file_write(f,"U=");file_write(f,uh);file_write(f,"\tP=");file_write(f,ph);file_write(f,"\r\n");}CloseHandle(f);return 1;}
static void load_credentials(void){credCount=0;HANDLE f=CreateFileW(credPath,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return;DWORD sz=GetFileSize(f,0),rd=0;if(!sz||sz>262144){CloseHandle(f);return;}char *buf=(char *)HeapAlloc(GetProcessHeap(),0,sz+1);if(!buf){CloseHandle(f);return;}if(!ReadFile(f,buf,sz,&rd,0)||rd!=sz){HeapFree(GetProcessHeap(),0,buf);CloseHandle(f);return;}buf[sz]=0;CloseHandle(f);char *p=buf;while(*p&&credCount<CRED_MAX){char *line=p;while(*p&&*p!='\r'&&*p!='\n')p++;char save=*p;*p=0;if(line[0]=='U'&&line[1]=='='){char *tab=line+2;while(*tab&&*tab!='\t')tab++;if(*tab=='\t'&&tab[1]=='P'&&tab[2]=='='){*tab=0;Credential c;memset(&c,0,sizeof(c));DWORD nn=hex_decode(line+2,(BYTE *)c.name,CRED_NAME_MAX-1);c.name[nn]=0;c.blobLen=hex_decode(tab+3,c.blob,CRED_BLOB_MAX);if(c.name[0])creds[credCount++]=c;}}if(!save)break;*p=save;while(*p=='\r'||*p=='\n')p++;}HeapFree(GetProcessHeap(),0,buf);}
static int upsert_name(const char *name){if(!name||!*name)return -1;int i=cred_find(name);if(i>=0){Credential keep=creds[i];for(int j=i+1;j<credCount;j++)creds[j-1]=creds[j];creds[credCount-1]=keep;return credCount-1;}if(credCount>=CRED_MAX){for(int j=1;j<CRED_MAX;j++)creds[j-1]=creds[j];credCount=CRED_MAX-1;}i=credCount++;memset(&creds[i],0,sizeof(creds[i]));copy_text(creds[i].name,sizeof(creds[i].name),name);return i;}
static void remember_login(const char *name){int i=upsert_name(name);if(i>=0)save_credentials();}
static void remember_password(const char *name,const char *password){if(!name||!*name||!password||!*password)return;int i=upsert_name(name);if(i<0)return;BYTE enc[CRED_BLOB_MAX];DWORD n=0;if(protect_password(password,enc,&n)){memcpy(creds[i].blob,enc,n);creds[i].blobLen=n;secure_zero(enc,sizeof(enc));save_credentials();log_line("Credential password saved with DPAPI (plaintext not logged).");}}

static void credential_tick(void);
static void handle_credential_widget(void *w);
static unsigned char hook_mouse_move(void *self,int x,int y,int z){unsigned char r=origMouseMove?origMouseMove(self,x,y,z):0;credential_tick();return r;}
static unsigned char hook_mouse_press(void *self,int x,int y,int button){unsigned char r=origMousePress?origMousePress(self,x,y,button):0;credential_tick();if(button==0&&input_instance&&mouse_focus){void *in=input_instance(),*w=in?mouse_focus(in):0;if(w)handle_credential_widget(w);}return r;}
static unsigned char hook_key_press(void *self,int key,unsigned int ch){unsigned char r=origKeyPress?origKeyPress(self,key,ch):0;credential_tick();return r;}
static int ieq_ascii(const char *a,const char *b){if(!a||!b)return 0;while(*a||*b){char x=*a,y=*b;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;if(*a)a++;if(*b)b++;}return 1;}
static void *iat_hook(const char *dllName,const char *funcName,void *replacement){if(!host)return 0;DWORD pe=*(DWORD *)(host+0x3c);unsigned char *nt=host+pe;DWORD importRva=*(DWORD *)(nt+0x90);if(!importRva)return 0;ImportDescX *d=(ImportDescX *)(host+importRva);for(;d->Name;d++){const char *dll=(const char *)(host+d->Name);if(!ieq_ascii(dll,dllName))continue;uint64_t *oft=(uint64_t *)(host+(d->OriginalFirstThunk?d->OriginalFirstThunk:d->FirstThunk)),*iat=(uint64_t *)(host+d->FirstThunk);for(size_t i=0;oft[i];i++){if(oft[i]&0x8000000000000000ULL)continue;const char *name=(const char *)(host+(DWORD)oft[i]+2);if(strcmp(name,funcName))continue;void *old=(void *)(uintptr_t)iat[i];DWORD op=0;if(!VirtualProtect(&iat[i],sizeof(uint64_t),PAGE_READWRITE,&op))return 0;iat[i]=(uint64_t)(uintptr_t)replacement;DWORD dummy=0;VirtualProtect(&iat[i],sizeof(uint64_t),op,&dummy);FlushInstructionCache(GetCurrentProcess(),&iat[i],sizeof(uint64_t));return old;}}return 0;}

static int sha256_file(HMODULE module,const unsigned char expected[32]){wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(module,path,MAX_PATH);if(!n||n>=MAX_PATH)return 0;HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE)return 0;DWORD size=GetFileSize(f,0),read=0;unsigned char *data=0;int ok=0;if(size&&size<64*1024*1024&&(data=HeapAlloc(GetProcessHeap(),0,size))){if(ReadFile(f,data,size,&read,0)&&read==size){BCRYPT_ALG_HANDLE a=0;BCRYPT_HASH_HANDLE h=0;DWORD os=0,res=0;PUCHAR obj=0;unsigned char digest[32];if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,0,0)>=0&&BCryptGetProperty(a,BCRYPT_OBJECT_LENGTH,(PUCHAR)&os,sizeof(os),&res,0)>=0&&(obj=HeapAlloc(GetProcessHeap(),0,os))&&BCryptCreateHash(a,&h,obj,os,0,0,0)>=0&&BCryptHashData(h,data,size,0)>=0&&BCryptFinishHash(h,digest,32,0)>=0&&!memcmp(digest,expected,32))ok=1;if(h)BCryptDestroyHash(h);if(obj)HeapFree(GetProcessHeap(),0,obj);if(a)BCryptCloseAlgorithmProvider(a,0);}HeapFree(GetProcessHeap(),0,data);}CloseHandle(f);return ok;}

static int global(const char *name,int *out){void *e=*(void **)(host+0x98a010);if(!readable(e,8))return 0;void *world=*(void **)e;if(!readable(world,8)||*(void **)world!=host+0x7b7268||!readable(*(void **)world,0x120))return 0;void **vt=*(void ***)world;NativeString s=borrowed(name);if(!((unsigned char (*)(void *,const NativeString *))vt[0xf8/8])(world,&s))return 0;*out=((int (*)(void *,const NativeString *))vt[0x118/8])(world,&s);return 1;}
static int read_name(int slot,char *out,int cap){char key[48];int len=0;_snprintf(key,sizeof(key),"btw_p_n%dl",slot+1);if(!global(key,&len)||len<0||len>NAME_MAX_BYTES){out[0]=0;return 0;}int pos=0,parts=(len+2)/3;for(int i=1;i<=parts&&pos<cap-1;i++){int v=0;_snprintf(key,sizeof(key),"btw_p_n%d_%d",slot+1,i);if(!global(key,&v)||v<0){out[0]=0;return 0;}for(int b=0;b<3&&pos<len&&pos<cap-1;b++){out[pos++]=(char)(v&255);v/=256;}}out[pos]=0;return 1;}

#define GET(v,n) do{FARPROC f=GetProcAddress(gui,n);memcpy(&v,&f,sizeof(v));if(!v){log_line("Missing MyGUI export: " n);return 0;}}while(0)
static int init(void){
 host=(unsigned char *)GetModuleHandleW(0);DWORD n=GetModuleFileNameW(0,logpath,MAX_PATH);if(!n||n>=MAX_PATH)return 0;wchar_t *sep=wcsrchr(logpath,L'\\');if(!sep)return 0;sep[1]=0;if(wcslen(logpath)>MAX_PATH-64)return 0;wcscpy(iniPath,logpath);wcscat(iniPath,L"BTWCore.ini");wcscpy(configDir,logpath);wcscat(configDir,L"config");wcscpy(credPath,configDir);wcscat(credPath,L"\\BTWPartyHUD_credentials.dat");wcscpy(logpath,L"NUL");
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui||!sha256_file(0,expected_exe)||!sha256_file(gui,expected_gui)){log_line("REFUSED: EXE/MyGUI fingerprint mismatch.");return 0;}int peoff=*(int *)((char *)gui+0x3c);DWORD imageSize=*(DWORD *)((char *)gui+peoff+0x50);guiLo=(uintptr_t)gui;guiHi=guiLo+imageSize;
 GET(gui_instance,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");GET(gui_find_widget,"?findWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@Z");
 GET(create_root,"?createWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@00@Z");GET(create_widget,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
 GET(destroy_widget,"?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");
 GET(widget_visible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");GET(set_coord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");GET(font_height,"?setFontHeight@TextBox@MyGUI@@UEAAXH@Z");GET(text_align,"?setTextAlign@TextBox@MyGUI@@UEAAXUAlign@2@@Z");GET(button_selected,"?setStateSelected@Button@MyGUI@@QEAAX_N@Z");
 GET(ustring_ctor,"??0UString@MyGUI@@QEAA@PEBD@Z");GET(ustring_dtor,"??1UString@MyGUI@@QEAA@XZ");GET(ustring_utf8,"?asUTF8_c_str@UString@MyGUI@@QEBAPEBDXZ");GET(text_caption,"?setCaption@TextBox@MyGUI@@UEAAXAEBVUString@2@@Z");GET(text_get_caption,"?getCaption@TextBox@MyGUI@@UEBAAEBVUString@2@XZ");GET(edit_get_caption,"?getCaption@EditBox@MyGUI@@UEBAAEBVUString@2@XZ");GET(edit_set_caption,"?setCaption@EditBox@MyGUI@@UEAAXAEBVUString@2@@Z");{FARPROC f=GetProcAddress(gui,"?getEditPassword@EditBox@MyGUI@@QEBA_NXZ");memcpy(&edit_get_password,&f,sizeof(edit_get_password));if(!edit_get_password)log_line("Credential note: EditBox::getEditPassword export unavailable; password mode will use label fallback.");}
 GET(image_texture,"?setImageTexture@ImageBox@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");GET(progress_range,"?setProgressRange@ProgressBar@MyGUI@@QEAAX_K@Z");GET(progress_pos,"?setProgressPosition@ProgressBar@MyGUI@@QEAAX_K@Z");GET(property,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
 GET(view_width,"?getViewWidth@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");GET(view_height,"?getViewHeight@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");GET(absolute_left,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(absolute_top,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(crop_width,"?getWidth@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(crop_height,"?getHeight@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(input_instance,"?getInstance@InputManager@MyGUI@@SAAEAV12@XZ");GET(mouse_focus,"?getMouseFocusWidget@InputManager@MyGUI@@QEBAPEAVWidget@2@XZ");
 /* RC12: credential/login history was moved to source/login/BTWCredentialHistory.c.
    Do not install input hooks here: PartyHUD must remain a rendering-only module. */
 partyX=GetPrivateProfileIntW(L"PartyHUD",L"X",13,iniPath);
 partyGap=GetPrivateProfileIntW(L"PartyHUD",L"GapAbovePlayerHealth",8,iniPath);
 if(partyGap<0)partyGap=0;if(partyGap>60)partyGap=60;
 log_line("BTWPartyHUD 1.2.2 renderer: HealthFrame + visible name/PID + HP/MP/Fatigue + protocol v3; credential UI external.");return 1;
}


#include "party_health_widgets183.h"
static int party_root_live(void){return root&&find_widget("BTWPartyHUDRoot")==root&&widget_alive(root);}
static void forget_party_widgets(void){
 root=0;for(int i=0;i<PARTY_MAX;i++)slotRoot[i]=slotName[i]=hpCrystal[i]=hpBar[i]=mpBar[i]=fatBar[i]=hpText[i]=mpText[i]=fatText[i]=0;
 partyShown=0;partyNeedsRender=1;lastRootX=lastRootY=-100000;lastRootW=lastRootH=-1;
}
static void show_party(int on){if(root&&partyShown!=on){widget_visible(root,(unsigned char)on);partyShown=on;}}
static void clear_party_data(void){
 memset(partyCache,0,sizeof(partyCache));lastProto=0;
 lastRevision=lastMetaRevision=lastStatsRevision=lastCount=-1;partyNeedsRender=1;
 if(party_root_live())show_party(0);else if(root)forget_party_widgets();
}
static int build_ui(void){
 int x=partyX,vh=view_height(gui_instance()),gap=partyGap;
 partyRootW=partyBarW+155;if(partyRootW<PARTY_ROOT_W)partyRootW=PARTY_ROOT_W;
 int height=PARTY_MAX*PARTY_ROW_H;int healthTop=vh-108;int y=healthTop-gap-height;if(y<4)y=4;
 NativeString t=borrowed("Widget"),s0=borrowed(""),layer=borrowed("HUD"),name=borrowed("BTWPartyHUDRoot");root=create_root(gui_instance(),&t,&s0,x,y,partyRootW,height,0,&layer,&name);if(!root)return 0;set_no_input(root);widget_visible(root,0);
 lastRootX=x;lastRootY=y;lastRootW=partyRootW;lastRootH=height;
 for(int i=0;i<PARTY_MAX;i++){char id[48];int yy=(PARTY_MAX-1-i)*PARTY_ROW_H;_snprintf(id,sizeof(id),"BTWPartySlot%d",i+1);slotRoot[i]=make(root,"Widget","",id,0,yy,partyRootW,PARTY_ROW_H-2);if(!slotRoot[i])goto fail;
  /* Use the same widget family/skin as OpenMW's visible tooltip caption.
     NormalText is designed for EditBox captions; using it on a TextBox was not
     reliable in this build and could leave the party name invisible. */
  _snprintf(id,sizeof(id),"BTWPartyName%d",i+1);slotName[i]=make(slotRoot[i],"EditBox","NormalText",id,0,0,partyRootW-4,18);if(slotName[i]){font_height(slotName[i],14);text_align(slotName[i],10);}
  _snprintf(id,sizeof(id),"BTWPartyHP%d",i+1);hpBar[i]=make(slotRoot[i],"ProgressBar","MW_EnergyBar_Red",id,0,18,partyBarW,partyBarH);
  _snprintf(id,sizeof(id),"BTWPartyFortify%d",i+1);hpCrystal[i]=party_crystal183(slotRoot[i],id,18,partyBarH);
  _snprintf(id,sizeof(id),"BTWPartyMP%d",i+1);mpBar[i]=make(slotRoot[i],"ProgressBar","MW_EnergyBar_Blue",id,0,33,partyBarW,partyBarH);
  _snprintf(id,sizeof(id),"BTWPartyFP%d",i+1);fatBar[i]=make(slotRoot[i],"ProgressBar","MW_EnergyBar_Green",id,0,48,partyBarW,partyBarH);
  if(hpBar[i]){progress_range(hpBar[i],100);progress_pos(hpBar[i],0);}if(mpBar[i]){progress_range(mpBar[i],100);progress_pos(mpBar[i],0);}if(fatBar[i]){progress_range(fatBar[i],100);progress_pos(fatBar[i],0);}
  int tx=partyBarW+7,tw=partyRootW-tx-4;
  _snprintf(id,sizeof(id),"BTWPartyHPText%d",i+1);hpText[i]=make(slotRoot[i],"TextBox","SandText",id,tx,17,tw,14);
  _snprintf(id,sizeof(id),"BTWPartyMPText%d",i+1);mpText[i]=make(slotRoot[i],"TextBox","SandText",id,tx,32,tw,14);
  _snprintf(id,sizeof(id),"BTWPartyFPText%d",i+1);fatText[i]=make(slotRoot[i],"TextBox","SandText",id,tx,47,tw,14);
  if(!slotName[i]||!hpBar[i]||!mpBar[i]||!fatBar[i]||!hpText[i]||!mpText[i]||!fatText[i])goto fail;
  font_height(hpText[i],12);font_height(mpText[i],12);font_height(fatText[i],12);widget_visible(slotRoot[i],0);
 }return 1;
fail:
 destroy_widget(gui_instance(),root);forget_party_widgets();return 0;
}
static void position_party_root(void){
 if(!root||!widget_alive(root))return;
 int x=partyX,gap=partyGap,vh=view_height(gui_instance());
 if(vh<300)return;int healthTop=vh-108;
 int h=PARTY_MAX*PARTY_ROW_H,y=healthTop-gap-h;if(y<4)y=4;
 if(x!=lastRootX||y!=lastRootY||partyRootW!=lastRootW||h!=lastRootH||w_left(root)!=x||w_top(root)!=y){set_coord(root,x,y,partyRootW,h);lastRootX=x;lastRootY=y;lastRootW=partyRootW;lastRootH=h;}
}
static void apply_slot(int i,const PartySlotCache *p){
 if(i<0||i>=PARTY_MAX||!slotRoot[i]||!p)return;if(!p->active){widget_visible(slotRoot[i],0);return;}
 int hp=clamp100(p->hp),mp=clamp100(p->mp),fp=clamp100(p->fp);widget_visible(slotRoot[i],1);
 char title[128];const char *nm=p->name[0]?p->name:"Игрок";if(p->pid>=0)_snprintf(title,sizeof(title),"%s  [PID %d]",nm,p->pid);else copy_text(title,sizeof(title),nm);
 /* slotName is an EditBox/NormalText caption, exactly like OpenMW's tooltip title. */
 edit_caption(slotName[i],title);
 party_health_draw183(hpBar[i],hpCrystal[i],18,partyBarW,partyBarH,p->hpc,p->hpm,p->hpb,p->hpx,hp);progress_pos(mpBar[i],mp);progress_pos(fatBar[i],fp);char b[64];
 if(p->hpm>0)_snprintf(b,sizeof(b),"%d / %d",p->hpc,p->hpm+p->hpx);else _snprintf(b,sizeof(b),"%d%%",hp);caption(hpText[i],b);
 if(p->mpm>0)_snprintf(b,sizeof(b),"%d / %d",p->mpc,p->mpm);else _snprintf(b,sizeof(b),"%d%%",mp);caption(mpText[i],b);
 if(p->fpm>0)_snprintf(b,sizeof(b),"%d / %d",p->fpc,p->fpm);else _snprintf(b,sizeof(b),"%d%%",fp);caption(fatText[i],b);
}

static void *credential_selector(void){if(credLoginScreen&&loginHistoryButton&&widget_alive(loginHistoryButton))return loginHistoryButton;return credSelector;}
static void credential_hide(void){
 login_reflow(0,0);if(credSelector&&widget_alive(credSelector))widget_visible(credSelector,0);if(credList&&widget_alive(credList))widget_visible(credList,0);
 void *sel=credential_selector();if(sel&&widget_alive(sel)&&button_selected)button_selected(sel,0);credListOpen=0;credPage=0;
}
static void finalize_credential_dialog(void){
 if(!credEdit)return;if(credLastText[0]){if(credWasPassword){const char *name=credPending[0]?credPending:((GetTickCount64()-credCandidateAt<120000)?credCandidate:"");if(name&&*name)remember_password(name,credLastText);}else{copy_text(credCandidate,sizeof(credCandidate),credLastText);credCandidateAt=GetTickCount64();if(credWasLoginLike){copy_text(credPending,sizeof(credPending),credLastText);remember_login(credLastText);}}}
 secure_zero(credLastText,sizeof(credLastText));credential_hide();credEdit=credOk=0;credWasPassword=credWasLoginLike=credLoginScreen=0;loginHistoryButton=0;
}
static void ensure_credential_ui(void){
 if(!credSelector||!widget_alive(credSelector)){NativeString t=borrowed("Button"),s0=borrowed("MW_Button"),layer=borrowed("Windows"),n=borrowed("BTWCredentialSelect");credSelector=create_root(gui_instance(),&t,&s0,0,0,150,24,0,&layer,&n);if(credSelector)widget_visible(credSelector,0);}
 if(credList&&widget_alive(credList))return;
 NativeString t=borrowed("Widget"),s0=borrowed("MW_Box"),layer=borrowed("Windows"),n=borrowed("BTWCredentialList");credList=create_root(gui_instance(),&t,&s0,0,0,240,30,0,&layer,&n);if(!credList)return;widget_visible(credList,0);
 for(int i=0;i<CRED_PAGE_SIZE;i++){char id[48];_snprintf(id,sizeof(id),"BTWCredentialChoice%d",i+1);credChoice[i]=make_input(credList,"Button","MW_Button",id,4,4+i*26,232,24);if(credChoice[i])widget_visible(credChoice[i],0);}
 credEmpty=make(credList,"TextBox","SandText","BTWCredentialEmpty",8,7,224,20);if(credEmpty){font_height(credEmpty,12);caption(credEmpty,"Нет сохранённых данных");widget_visible(credEmpty,0);}
 credPrev=make_input(credList,"Button","MW_Button","BTWCredentialPrev",4,4,34,24);credNext=make_input(credList,"Button","MW_Button","BTWCredentialNext",202,4,34,24);credPageText=make(credList,"TextBox","SandText","BTWCredentialPage",44,7,152,20);
 if(credPrev){caption(credPrev,"<");widget_visible(credPrev,0);}if(credNext){caption(credNext,">");widget_visible(credNext,0);}if(credPageText){font_height(credPageText,12);text_align(credPageText,10);widget_visible(credPageText,0);}
}
static int update_credential_list(int passMode){
 ensure_credential_ui();if(!credList)return 0;credFilteredCount=0;
 for(int i=credCount-1;i>=0&&credFilteredCount<CRED_MAX;i--){if(passMode&&!creds[i].blobLen)continue;credFilteredMap[credFilteredCount++]=i;}
 int pageCount=credFilteredCount?(credFilteredCount+CRED_PAGE_SIZE-1)/CRED_PAGE_SIZE:1;if(credPage<0)credPage=0;if(credPage>=pageCount)credPage=pageCount-1;
 int start=credPage*CRED_PAGE_SIZE,remain=credFilteredCount-start;credChoiceCount=remain>0?(remain<CRED_PAGE_SIZE?remain:CRED_PAGE_SIZE):0;
 int listW=credLoginScreen?306:240;
 for(int j=0;j<CRED_PAGE_SIZE;j++){if(credChoice[j]&&widget_alive(credChoice[j])){if(j<credChoiceCount){int idx=credFilteredMap[start+j];credChoiceMap[j]=idx;set_coord(credChoice[j],4,4+j*26,listW-8,24);caption(credChoice[j],creds[idx].name);widget_visible(credChoice[j],1);}else widget_visible(credChoice[j],0);}}
 if(credEmpty&&widget_alive(credEmpty)){set_coord(credEmpty,8,7,listW-16,20);widget_visible(credEmpty,credFilteredCount==0);}
 int footerY=(credChoiceCount?4+credChoiceCount*26:30),showPager=pageCount>1;
 if(credPrev&&widget_alive(credPrev)){set_coord(credPrev,4,footerY,34,24);widget_visible(credPrev,showPager);button_selected(credPrev,0);}
 if(credNext&&widget_alive(credNext)){set_coord(credNext,listW-38,footerY,34,24);widget_visible(credNext,showPager);button_selected(credNext,0);}
 if(credPageText&&widget_alive(credPageText)){char b[48];_snprintf(b,sizeof(b),"%d / %d",credPage+1,pageCount);set_coord(credPageText,44,footerY+3,listW-88,20);caption(credPageText,b);widget_visible(credPageText,showPager);}
 int h=footerY+(showPager?30:4);if(h<34)h=34;void *sel=credential_selector();if(!sel||!widget_alive(sel))return h;
 int x=credLoginScreen?w_left(credEdit):w_left(sel),y=credLoginScreen?(w_top(credEdit)+w_height(credEdit)+4):(w_top(sel)+w_height(sel)+4);
 set_coord(credList,x,y,listW,h);if(credLoginScreen)login_reflow(1,h+6);return h;
}
static void credential_tick(void){
 if(!ready||!gui_find_widget)return;
 void *loginEdit=find_widget("EditLogin"),*loginConnect=find_widget("ButtonConnect");int loginMode=loginEdit&&widget_alive(loginEdit)&&loginConnect&&widget_alive(loginConnect);
 void *edit=0,*ok=0,*lab=0;
 if(loginMode){edit=loginEdit;ok=loginConnect;lab=find_widget("LabelName");}
 else{edit=find_widget("TextEdit");ok=find_widget("OKButton");lab=find_widget("LabelT");}
 if(!edit||!widget_alive(edit)||!ok||!widget_alive(ok)){if(credEdit)finalize_credential_dialog();return;}
 if(credEdit&&edit!=credEdit)finalize_credential_dialog();
 if(edit!=credEdit){
  credEdit=edit;credOk=ok;credLoginScreen=loginMode;credLastText[0]=0;credLastLabel[0]=0;if(lab&&widget_alive(lab))caption_utf8(lab,0,credLastLabel,sizeof(credLastLabel));
  if(loginMode){credWasPassword=0;credWasLoginLike=1;loginHistoryButton=find_widget("BTWLoginHistoryButton");}
  else{credWasPassword=edit_get_password?edit_get_password(edit):password_like(credLastLabel);credWasLoginLike=login_like(credLastLabel);loginHistoryButton=0;}
  if(credWasPassword&&credCandidate[0]&&GetTickCount64()-credCandidateAt<120000)copy_text(credPending,sizeof(credPending),credCandidate);credListOpen=0;credPage=0;
 }
 caption_utf8(edit,1,credLastText,sizeof(credLastText));int show=credWasPassword||credWasLoginLike;if(!show){credential_hide();return;}ensure_credential_ui();
 void *sel=credential_selector();
 if(credLoginScreen&&sel==loginHistoryButton){if(credSelector&&widget_alive(credSelector))widget_visible(credSelector,0);}
 else{int oh=w_height(ok);if(oh<20)oh=24;int sx,sy,sw;if(credLoginScreen){sx=w_left(edit)+w_width(edit)+4;sy=w_top(edit);sw=96;caption(credSelector,"История");}else{sx=w_left(ok)-156;if(sx<4)sx=4;sy=w_top(ok);sw=150;caption(credSelector,credWasPassword?"Пароли":"Имена");}set_coord(credSelector,sx,sy,sw,oh);widget_visible(credSelector,1);sel=credSelector;}
 if(sel&&widget_alive(sel)&&button_selected)button_selected(sel,credListOpen?1:0);
 if(credListOpen){update_credential_list(credWasPassword);widget_visible(credList,1);}else{login_reflow(0,0);if(credList&&widget_alive(credList))widget_visible(credList,0);}
}
static void handle_credential_widget(void *w){
 if(!w||!credEdit)return;void *sel=credential_selector();
 if(w==sel){credListOpen=!credListOpen;credPage=0;if(button_selected)button_selected(sel,credListOpen?1:0);credential_tick();return;}
 if(!credListOpen)return;
 if(w==credPrev){if(credPage>0)credPage--;credential_tick();return;}
 if(w==credNext){int pages=credFilteredCount?(credFilteredCount+CRED_PAGE_SIZE-1)/CRED_PAGE_SIZE:1;if(credPage+1<pages)credPage++;credential_tick();return;}
 for(int j=0;j<credChoiceCount;j++)if(w==credChoice[j]){int i=credChoiceMap[j];if(i<0||i>=credCount)return;if(credWasPassword){char pw[256];if(unprotect_password(&creds[i],pw,sizeof(pw))){edit_caption(credEdit,pw);copy_text(credPending,sizeof(credPending),creds[i].name);secure_zero(pw,sizeof(pw));}}else{edit_caption(credEdit,creds[i].name);copy_text(credCandidate,sizeof(credCandidate),creds[i].name);copy_text(credPending,sizeof(credPending),creds[i].name);credCandidateAt=GetTickCount64();remember_login(creds[i].name);}credListOpen=0;if(button_selected&&sel)button_selected(sel,0);credential_tick();return;}
}

#include "party_targets126.h"

/* Merge only complete revisioned snapshots. Packet gaps are not group
 * removals; an explicit count=0 or an ended session clears the HUD. */
static int party_read129(int proto,int count){
 int meta=0,stats=0,rev=0,end=0;
 if(proto==3){
  if(!global("btw_p_meta",&meta)||!global("btw_p_stats",&stats)||meta<1||stats<1)return 0;
  if(proto==lastProto&&count==lastCount&&meta==lastMetaRevision&&stats==lastStatsRevision)return 0;
 }else{
  if(!global("btw_p_rev",&rev)||rev<0)return 0;
  if(proto==lastProto&&count==lastCount&&rev==lastRevision)return 0;
 }
 PartySlotCache rows[PARTY_MAX];memcpy(rows,partyCache,sizeof(rows));
 for(int i=0;i<PARTY_MAX;i++){
  PartySlotCache *p=rows+i;
  if(i>=count){memset(p,0,sizeof(*p));p->pid=-1;continue;}
  if(proto!=3||proto!=lastProto||count!=lastCount||meta!=lastMetaRevision){
   memset(p,0,sizeof(*p));p->pid=-1;
   if(!ptKey126("a",i+1,&p->active)||p->active!=1||!read_name(i,p->name,sizeof(p->name)))return 0;
   if(proto==3&&(!ptKey126("pid",i+1,&p->pid)||p->pid<0))return 0;
  }
  p->hpb=p->hpx=0;
  if(proto==3){
   if(hpFx183&&(!ptKey126("hpb",i+1,&p->hpb)||!ptKey126("hpx",i+1,&p->hpx)||
      p->hpb<0||p->hpx<0||p->hpb>p->hpx||p->hpx>7999999))return 0;
   if(!ptKey126("hpc",i+1,&p->hpc)||!ptKey126("hpm",i+1,&p->hpm)||
      !ptKey126("mpc",i+1,&p->mpc)||!ptKey126("mpm",i+1,&p->mpm)||
      !ptKey126("fpc",i+1,&p->fpc)||!ptKey126("fpm",i+1,&p->fpm))return 0;
   p->hp=percent_of(p->hpc,p->hpm);p->mp=percent_of(p->mpc,p->mpm);p->fp=percent_of(p->fpc,p->fpm);
  }else{
   if(!ptKey126("hp",i+1,&p->hp)||!ptKey126("mp",i+1,&p->mp)||!ptKey126("fp",i+1,&p->fp))return 0;
   if(proto==2){
    ptKey126("hpc",i+1,&p->hpc);ptKey126("hpm",i+1,&p->hpm);
    ptKey126("mpc",i+1,&p->mpc);ptKey126("mpm",i+1,&p->mpm);
    ptKey126("fpc",i+1,&p->fpc);ptKey126("fpm",i+1,&p->fpm);
   }
  }
 }
 if(!global("btw_p_count",&end)||end!=count)return 0;
 if(proto==3){
  if(!global("btw_p_meta",&end)||end!=meta||!global("btw_p_stats",&end)||end!=stats)return 0;
 }else if(!global("btw_p_rev",&end)||end!=rev)return 0;
 int changed=count!=lastCount||memcmp(rows,partyCache,sizeof(rows));
 memcpy(partyCache,rows,sizeof(rows));lastProto=proto;lastCount=count;
 lastRevision=rev;lastMetaRevision=meta;lastStatsRevision=stats;return changed;
}
BTW_MODULE_API void BTWPartyHUD_Tick(void){
 if(failed)return;if(!ready){if(initializing)return;initializing=1;ready=init();initializing=0;if(!ready){failed=1;return;}}
 if(uiThread&&uiThread!=GetCurrentThreadId())return;uiThread=GetCurrentThreadId();
 ULONGLONG now=GetTickCount64();if(lastPoll&&now-lastPoll<200)return;lastPoll=now;
 void *env=*(void **)(host+0x98a010),*world=readable(env,8)?*(void**)env:0;
 if(!readable(world,8)||*(void**)world!=host+0x7b7268||!BTWQuest_PartyLogged126()){
  if(lastWorld){clear_party_data();ptClear126();lastWorld=0;lastSession=0;}
  return;
 }
 if(lastWorld!=world){lastWorld=world;lastSession=0;clear_party_data();ptClear126();}
 int session=0;if(global("btw_p_session",&session)&&session>0&&session!=lastSession){
  lastSession=session;clear_party_data();ptClear126();
 }
 if(root&&!party_root_live())forget_party_widgets();
 int proto=0,count=0;
 hpFx183=0;global("btw_p_hpfx",&hpFx183);
 if(global("btw_p_proto",&proto)&&proto>=1&&proto<=3&&global("btw_p_count",&count)&&count>=0&&count<=PARTY_MAX){
  if(count==0){if(lastCount!=0){clear_party_data();lastCount=0;}}
  else if(party_read129(proto,count))partyNeedsRender=1;
 }
 if(lastCount<=0){show_party(0);ptTick126(0);return;}
 if(!root&&!build_ui())return;
 position_party_root();
 if(partyNeedsRender){
  for(int i=0;i<PARTY_MAX;i++)apply_slot(i,&partyCache[i]);
  partyNeedsRender=0;
 }
 show_party(1);ptTick126(lastCount);
}

int BTWPartyHUD_Initialize(void){
 if(ready)return 1;if(failed)return 0;if(initializing)return 0;initializing=1;ready=init();initializing=0;if(!ready)failed=1;return ready;
}
