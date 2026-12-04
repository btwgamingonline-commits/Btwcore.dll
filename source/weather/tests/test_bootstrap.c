/* Actual compatibility bridge, mocked module loader only. No engine process. */
#include "../win_min.h"
int printf(const char *, ...);
void exit(int);
#define CHECK(x) do{if(!(x)){printf("FAIL bootstrap line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static unsigned integration=1, coreEnabled=1, abi=0x10000u, build=0x10100u;
static int initOk=1, activateOk=1, shutdownOk=1, loadOk=1;
static int loads, frees, inits, activations, shutdowns, logs;
static void log_line(const char *s){CHECK(s&&*s);++logs;}
#include "../oblivion_bootstrap.h"
static int wideEqual(const wchar_t *a,const wchar_t *b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
wchar_t *wcscpy(wchar_t *a,const wchar_t *b){wchar_t *start=a;while((*a++=*b++)){}return start;}
wchar_t *wcsrchr(const wchar_t *a,wchar_t c){wchar_t *found=0;do{if(*a==c)found=(wchar_t *)a;}while(*a++);return found;}
DWORD GetModuleFileNameW(HMODULE m,wchar_t *path,DWORD size){
    (void)m;CHECK(size==MAX_PATH);const wchar_t *s=L"C:\\BTW\\client.exe";wcscpy(path,s);
    DWORD n=0;while(s[n])++n;return n;
}
UINT GetPrivateProfileIntW(const wchar_t *section,const wchar_t *key,int fallback,const wchar_t *path){
    (void)fallback;CHECK(path&&*path);
    if(wideEqual(section,L"Integration")){CHECK(wideEqual(key,L"LoadOblivion"));return integration;}
    CHECK(wideEqual(section,L"Modules")&&wideEqual(key,L"Oblivion"));return coreEnabled;
}
HMODULE LoadLibraryW(const wchar_t *path){CHECK(wideEqual(path,L"C:\\BTW\\oblivion.dll"));++loads;return loadOk?(void *)9:0;}
BOOL FreeLibrary(HMODULE module){CHECK(module==(void *)9);++frees;return 1;}
static unsigned version(void){return abi;}
static unsigned revision(void){return build;}
static int initialize(void){++inits;return initOk;}
static int activate(void){++activations;return activateOk;}
static int shutdown(void){++shutdowns;return shutdownOk;}
FARPROC GetProcAddress(HMODULE module,const char *name){
    CHECK(module==(void *)9);
    if(!strcmp(name,"Oblivion_GetVersion"))return (FARPROC)version;
    if(!strcmp(name,"Oblivion_GetBuild"))return (FARPROC)revision;
    if(!strcmp(name,"Oblivion_Initialize"))return (FARPROC)initialize;
    if(!strcmp(name,"Oblivion_Activate"))return (FARPROC)activate;
    if(!strcmp(name,"Oblivion_Shutdown"))return (FARPROC)shutdown;
    return 0;
}
int main(void){
    integration=0;oblivion_bootstrap_prepare(L"weather.ini");CHECK(!loads&&!inits);
    integration=1;coreEnabled=0;oblivion_bootstrap_prepare(L"weather.ini");CHECK(!loads&&!inits);
    coreEnabled=1;loadOk=0;oblivion_bootstrap_prepare(L"weather.ini");CHECK(loads==1&&!gOblivionModule);
    loadOk=1;abi=2;oblivion_bootstrap_prepare(L"weather.ini");CHECK(loads==2&&frees==1&&!inits);
    abi=0x10000u;build=0x10000u;oblivion_bootstrap_prepare(L"weather.ini");CHECK(frees==2&&!inits);
    build=0x10100u;initOk=0;oblivion_bootstrap_prepare(L"weather.ini");CHECK(frees==3&&inits==1);
    initOk=1;oblivion_bootstrap_prepare(L"weather.ini");CHECK(gOblivionModule&&inits==2&&loads==5);
    CHECK(oblivion_bootstrap_shutdown()&&shutdowns==1&&!activations); /* Prepared-only cleanup. */
    oblivion_bootstrap_prepare(L"weather.ini");CHECK(inits==3&&loads==5);
    activateOk=0;oblivion_bootstrap_activate();CHECK(activations==1&&!gOblivionActivated);
    activateOk=1;oblivion_bootstrap_activate();CHECK(activations==2&&gOblivionActivated);
    oblivion_bootstrap_activate();CHECK(activations==2); /* One main-thread activation. */
    shutdownOk=0;CHECK(!oblivion_bootstrap_shutdown()&&gOblivionActivated);
    shutdownOk=1;CHECK(oblivion_bootstrap_shutdown()&&!gOblivionActivated&&frees==3);
    CHECK(logs>0);
    printf("PASS: optional loader flags, missing DLL, ABI/build refusal, prepare failure, one load, main-thread activation, prepared cleanup, unsafe shutdown retention and reinitialize.\n");
    return 0;
}
