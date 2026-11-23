/* Production digest/report functions, Win32/CNG doubles backed by OpenSSL.
 * ABI uses Windows 16-bit wchar_t. This is not a Windows runtime test. */
#define __declspec(x)
#define BTW_OBLIVION_EMBEDDED 1
#include "../oblivion.c"
int printf(const char*,...); void exit(int); void *malloc(size_t); void free(void*);
void *fopen(const char*,const char*);size_t fread(void*,size_t,size_t,void*);int ferror(void*);int fclose(void*);
int vsnprintf(char*,size_t,const char*,__builtin_va_list);
unsigned char *SHA256(const unsigned char*,size_t,unsigned char*);
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
static unsigned char hashed[2097152];static size_t hashedSize;
static unsigned hashCalls,failHashAt;static int noSignals,readFail;
static const char *dllPath;static char sent[256];
LONG BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE*a,const wchar_t*b,const wchar_t*c,ULONG d){*a=(void*)1;return 0;}
LONG BCryptGetProperty(BCRYPT_ALG_HANDLE a,const wchar_t*b,PUCHAR p,ULONG n,ULONG*r,ULONG f){*(DWORD*)p=64;*r=4;return 0;}
LONG BCryptCreateHash(BCRYPT_ALG_HANDLE a,BCRYPT_HASH_HANDLE*h,PUCHAR p,ULONG n,PUCHAR s,ULONG t,ULONG f){*h=(void*)2;hashedSize=0;hashCalls=0;return 0;}
LONG BCryptHashData(BCRYPT_HASH_HANDLE h,PUCHAR p,ULONG n,ULONG f){if(++hashCalls==failHashAt)return -1;CHECK(hashedSize+n<=sizeof(hashed));memcpy(hashed+hashedSize,p,n);hashedSize+=n;return 0;}
LONG BCryptFinishHash(BCRYPT_HASH_HANDLE h,PUCHAR p,ULONG n,ULONG f){CHECK(n==32);SHA256(hashed,hashedSize,p);return 0;}
LONG BCryptDestroyHash(BCRYPT_HASH_HANDLE h){return 0;}
LONG BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE h,ULONG f){return 0;}
HANDLE GetProcessHeap(void){return (void*)1;}
LPVOID HeapAlloc(HANDLE h,DWORD f,SIZE_T n){return malloc(n);}
BOOL HeapFree(HANDLE h,DWORD f,LPVOID p){free(p);return 1;}
DWORD GetModuleFileNameW(HMODULE h,wchar_t*p,DWORD n){p[0]='C';p[1]=':';p[2]='\\';p[3]='x';p[4]=0;return 4;}
BOOL GetVolumeInformationW(const wchar_t*a,wchar_t*b,DWORD c,DWORD*s,DWORD*d,DWORD*e,wchar_t*f,DWORD g){*s=0x12345678;return !noSignals;}
BOOL GetComputerNameW(wchar_t*p,DWORD*n){wchar_t v[]={80,67,45,0x401,0x416};memcpy(p,v,sizeof(v));*n=5;return !noSignals;}
UINT GetSystemFirmwareTable(DWORD a,DWORD b,void*p,DWORD n){static unsigned char data[]={0,1,2,3,0xfa,0xfe,0xff,0};if(noSignals)return 0;if(p)memcpy(p,data,8);return 8;}
HANDLE CreateFileW(const wchar_t*a,DWORD b,DWORD c,void*d,DWORD e,DWORD f,HANDLE g){void *p=fopen(dllPath,"rb");return p?p:INVALID_HANDLE_VALUE;}
BOOL ReadFile(HANDLE h,void*p,DWORD n,DWORD*got,void*o){if(readFail)return 0;*got=(DWORD)fread(p,1,n,h);return !ferror(h);}
BOOL CloseHandle(HANDLE h){return fclose(h)==0;}
int _snprintf(char*p,size_t n,const char*f,...){__builtin_va_list a;__builtin_va_start(a,f);int r=vsnprintf(p,n,f,a);__builtin_va_end(a);return r;}
static unsigned version(void){return 0x30640;}
static int send(const char*s){memcpy(sent,s,strlen(s)+1);return 1;}
int main(int argc,char**argv){
 CHECK(argc==2);dllPath=argv[1];memcpy(policySalt,"legacy-policy",14);
 CHECK(make_hardware_digest());printf("HW %s\n",hardwareDigest);
 /* Preserve legacy domain INCLUDING NUL; every available signal is identical. */
 CHECK(hashedSize==19+13+4+10+8);CHECK(hashed[18]==0);
 noSignals=1;CHECK(!make_hardware_digest());noSignals=0;
 failHashAt=3;CHECK(!make_hardware_digest());failHashAt=0;
 CHECK(make_hardware_digest());coreModule=(void*)7;
 CHECK(make_core_file_digest());printf("CORE %s\n",coreFileDigest);
 readFail=1;CHECK(!make_core_file_digest());readFail=0;
 sendServerCommand=send;getCoreVersion=version;send_capability_report(12345);
 CHECK(reported&&attempts==1);printf("COMMAND %s\n",sent);
 printf("PASS identity: production HW signals, legacy digest, hash/read failure, file SHA and V3 report.\n");return 0;
}
