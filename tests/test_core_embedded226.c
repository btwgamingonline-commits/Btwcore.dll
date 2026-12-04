/* Mock only the module/Windows boundaries; execute the production Core
 * initialization and retry path. No executable image is mapped or patched. */
#define __stdcall
#define __cdecl
#include "../source/core.c"
extern int puts(const char *);
extern void abort(void);
extern int vsnprintf(char *,size_t,const char *,__builtin_va_list);
#define CHECK(x) do { if(!(x)){puts(#x);abort();} }while(0)
static int goodSkills,skillsChecked,enchantCalls,doorCalls,integrationCalls;
static char owner;

wchar_t *wcsrchr(const wchar_t *s,wchar_t c){wchar_t *p=0;do {if(*s==c)p=(wchar_t *)s;}while(*s++);return p;}
size_t wcslen(const wchar_t *s){size_t n=0;while(s[n])++n;return n;}
wchar_t *wcscpy(wchar_t *d,const wchar_t *s){wchar_t *r=d;while((*d++=*s++));return r;}
wchar_t *wcscat(wchar_t *d,const wchar_t *s){wcscpy(d+wcslen(d),s);return d;}
int _snprintf(char *d,size_t n,const char *s,...){__builtin_va_list va;__builtin_va_start(va,s);int r=vsnprintf(d,n,s,va);__builtin_va_end(va);return r;}
DWORD GetModuleFileNameW(HMODULE mod,wchar_t *out,DWORD n){(void)mod;CHECK(n==MAX_PATH);wcscpy(out,L"C:\\BTW\\BTW.exe");return (DWORD)wcslen(out);}
static int equal(const wchar_t *a,const wchar_t *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
UINT GetPrivateProfileIntW(const wchar_t *sec,const wchar_t *key,int d,const wchar_t *file){(void)d;(void)file;return equal(sec,L"Doors")||equal(key,L"EnchantmentFix");}
HANDLE CreateFileW(const wchar_t *f,DWORD a,DWORD s,void *b,DWORD c,DWORD d,HANDLE h){(void)f;(void)a;(void)s;(void)b;(void)c;(void)d;(void)h;return INVALID_HANDLE_VALUE;}
BOOL WriteFile(HANDLE h,const void *p,DWORD n,DWORD *o,void *q){(void)h;(void)p;(void)n;(void)o;(void)q;return 0;}
BOOL CloseHandle(HANDLE h){(void)h;return 1;}
void BTWAuction_Log92(const char *s){(void)s;}
int BTWSkills_Initialize(void){skillsChecked=1;return goodSkills;}
int BTWCombat_BrutalAvailable225(void){CHECK(skillsChecked);return 1;}
int BTWEnchantmentFix_Initialize(HMODULE core){CHECK(goodSkills&&skillsChecked&&core==&owner);enchantCalls++;return 1;}
unsigned BTWDoorPreview_Initialize(HMODULE core,unsigned options){CHECK(goodSkills&&core==&owner&&options==3&&enchantCalls==1);return ++doorCalls==1?0u:3u;}
int BTWIntegration_Initialize(void){CHECK(skillsChecked&&enchantCalls==1);integrationCalls++;return 1;}
int BTWCore_NetSyncInitialize(void){return 0;}
int BetterCombat_Initialize(void){return 0;}
int BTWSpellforge_InitTimeVisual(void){return 1;}
int BetterCombat_EnsureGameplay68(void){return 1;}
int BTWOblivion_Initialize(void){return 0;}
int BTWShop_Initialize(HINSTANCE h){(void)h;return 0;}
int BTWPartyHUD_Initialize(void){return 0;}
int BTWSummonHUD_Initialize(void){return 0;}
int BTWPartyRules_Initialize(void){return 0;}
int BTWAnimatedPickup_Initialize(void){return 0;}
int BTWSkills_NecromancerInitialize(void){return 0;}

int main(void)
{
    core_worker(&owner);
    CHECK(!BTWCore_IsReady()&&enchantCalls==0&&doorCalls==0&&integrationCalls==0);
    BTWCore_RetryDoors226();
    CHECK(!doorCalls);
    goodSkills=1;coreReady=0;skillsChecked=0;
    core_worker(&owner);
    CHECK(BTWCore_IsReady()&&enchantCalls==1&&integrationCalls==1&&doorCalls==1);
    CHECK((BTWCore_GetModuleStatus()&32768u)&&!(BTWCore_GetModuleStatus()&65536u));
    BTWCore_RetryDoors226();
    CHECK(doorCalls==2&&(BTWCore_GetModuleStatus()&65536u));
    BTWCore_RetryDoors226();
    CHECK(doorCalls==2&&enchantCalls==1);
    puts("PASS embedded module calls, host preflight, one main-thread retry and status");
    return 0;
}
