#include <stddef.h>
/* Exercise the production Camera update against the existing in-memory cfg I/O. */
#define main verify_existing_gui_cfg
#include "test_gui_cfg210.c"
#undef main

typedef struct {
 union {char small[16];char *heap;} data;
 uint64_t size,capacity;
} NativeString;
#define PAGE_EXECUTE_READWRITE 0x40u
static unsigned char *host;
static int enabled,uiThread;
static void (*guiSetFloat181)(const NativeString*,const NativeString*,float);
static int sig_at(unsigned a,const unsigned char*b,size_t c){(void)a;(void)b;(void)c;return 0;}
static int readable(const void *p,size_t n){(void)p;(void)n;return 0;}
static HANDLE GetCurrentProcess(void){return NULL;}
static DWORD GetCurrentThreadId(void){return 1;}
static int BTWCore_IsReady(void){return 0;}
static void *current_world(void){return NULL;}
static void *input_instance(void){return NULL;}
static int is_modal(void *p){(void)p;return 0;}
static void log_line(const char *s){(void)s;}
static NativeString borrowed(const char *s){(void)s;return (NativeString){0};}
static int VirtualProtect(void*p,size_t n,DWORD f,DWORD*o){(void)p;(void)n;(void)f;(void)o;return 0;}
static void FlushInstructionCache(HANDLE h,const void*p,size_t n){(void)h;(void)p;(void)n;}
#include "../source/skills/view_distance212.h"

int main(void){
 wcscpy(guiCfg170.path,L"settings.cfg");
 wcscpy(guiCfg170.temporary,L"settings.tmp");
 strcpy(disk,"\xef\xbb\xbf[Camera]\r\nviewing distance = 34000   # reach\r\n[Terrain]\r\ndistant terrain = true\r\n");
 assert(view_save212(38096));
 assert(!strcmp(disk,"\xef\xbb\xbf[Camera]\r\nviewing distance = 38096   # reach\r\n[Terrain]\r\ndistant terrain = true\r\n"));
 strcpy(disk,"[Camera]\nfov=78\n[Windows]\nmap x=0.2");
 assert(view_save212(8200));
 assert(!strcmp(disk,"[Camera]\nfov=78\nviewing distance = 8200\n[Windows]\nmap x=0.2"));
 strcpy(disk,"[Terrain]\ndistant terrain = true");
 assert(view_save212(12000));
 assert(!strcmp(disk,"[Terrain]\ndistant terrain = true\n[Camera]\nviewing distance = 12000\n"));
 failWrite=1;assert(!view_save212(14000)&&strstr(disk,"12000"));
 strcpy(disk,"[Camera]\nviewing distance=12\nviewing distance=34\n");
 assert(!view_save212(14000)&&strstr(disk,"34"));
 assert(allocs==frees);
 puts("PASS viewing distance persistence preserves surrounding text, handles missing keys and rejects ambiguous or failed writes");
 return 0;
}
