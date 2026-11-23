/* Compile the production parser, polling loop and merge writer against in-memory Win32 file I/O. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
typedef struct {int x,y,w,h;} Rect;
typedef uint32_t DWORD;
typedef uint64_t ULONGLONG;
typedef int BOOL;
typedef void *HANDLE;
#define WINAPI
#define MAX_PATH 260
#define GENERIC_READ 1
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define OPEN_EXISTING 3
#define FILE_ATTRIBUTE_NORMAL 0
#define INVALID_HANDLE_VALUE ((void*)-1)
#define _snprintf snprintf
#define _snwprintf swprintf
static char disk[8192]="[GUI]\nbtw quick access visible = false\n[Camera]\nviewing distance = 10000\n",temp[8192];
static unsigned reads,allocs,frees,failRead,failWrite,stamp=1;
static DWORD GetModuleFileNameW(void*a,wchar_t*b,DWORD c){(void)a;(void)b;(void)c;return 0;}
static DWORD GetCurrentProcessId(void){return 123;}
static HANDLE GetProcessHeap(void){return disk;}
static void *HeapAlloc(HANDLE h,DWORD f,size_t n){(void)h;(void)f;++allocs;return malloc(n);}
static int HeapFree(HANDLE h,DWORD f,void *p){(void)h;(void)f;++frees;free(p);return 1;}
static HANDLE CreateFileW(const wchar_t*p,DWORD a,DWORD b,void*c,DWORD op,DWORD d,void*e){
 (void)p;(void)a;(void)b;(void)c;(void)d;(void)e;if(op==OPEN_EXISTING)return disk;
 temp[0]=0;return temp;
}
static int CloseHandle(HANDLE f){(void)f;return 1;}
static DWORD GetFileSize(HANDLE f,void*n){(void)n;return strlen(f);}
static int ReadFile(HANDLE f,char*p,DWORD n,DWORD *got,void*r){
 (void)r;++reads;if(failRead){--failRead;return 0;}memcpy(p,f,n);*got=n;return 1;
}
static int WriteFile(HANDLE f,const char*p,DWORD n,DWORD *done,void*r){
 (void)r;size_t len=strlen(f);assert(len+n<sizeof(temp));memcpy((char*)f+len,p,n);((char*)f)[len+n]=0;*done=n;return 1;
}
DWORD GetLastError(void){return 2;}
BOOL FlushFileBuffers(HANDLE f){(void)f;return 1;}
BOOL DeleteFileW(const wchar_t*p){(void)p;return 1;}
BOOL MoveFileExW(const wchar_t*a,const wchar_t*b,DWORD flags){
 (void)a;(void)b;(void)flags;if(failWrite){--failWrite;return 0;}strcpy(disk,temp);++stamp;return 1;
}
static const Rect *get_coord(void*w){return w;}
static void rect_set(void*w,Rect r){(void)w;(void)r;}
#ifndef GUI_CFG_HEADER
#define GUI_CFG_HEADER "../source/skills/gui_cfg170.h"
#endif
#include GUI_CFG_HEADER
#ifndef REFERENCE
BOOL GetFileAttributesExW(const wchar_t*p,int level,GuiCfgFileInfo *info){
 (void)p;(void)level;memset(info,0,sizeof(*info));info->written[0]=stamp;info->sizeLow=strlen(disk);return 1;
}
#endif
int main(void){
 wcscpy(guiCfg170.path,L"settings.cfg");wcscpy(guiCfg170.temporary,L"settings.tmp");
 for(unsigned t=0;t<60000;t+=350)gui_cfg_file_tick170(t,0,1);
 unsigned idle=reads;
#ifdef REFERENCE
 assert(idle==172);
#else
 assert(idle==2);
#endif
 strcpy(disk,"[GUI]\nbtw quick access visible = true \n[Camera]\nviewing distance = 20000\n");++stamp;
 failRead=1;gui_cfg_file_tick170(60200,0,1);gui_cfg_file_tick170(60550,0,1);assert(guiCfg170.prefs[GUI_QUICK_ACCESS].desired==1);
 /* Equal length and timestamp. The periodic verification still sees the edit. */
 strcpy(disk,"[GUI]\nbtw quick access visible = false\n[Camera]\nviewing distance = 20000\n");
 gui_cfg_file_tick170(60900,0,1);
#ifndef REFERENCE
 assert(guiCfg170.prefs[GUI_QUICK_ACCESS].desired==1);
#endif
 gui_cfg_file_tick170(91000,0,1);assert(guiCfg170.prefs[GUI_QUICK_ACCESS].desired==0);
 gui_cfg_pref_change175(GUI_QUICK_ACCESS,1,91200);
 strcpy(disk,"[GUI]\nbtw quick access visible = false\n[Camera]\nviewing distance = 36000\n[Terrain]\ndistant terrain = true\n");
 failWrite=1;gui_cfg_file_tick170(91550,0,1);assert(guiCfg170.dirty);
 gui_cfg_file_tick170(92050,0,1);assert(!guiCfg170.dirty);
 assert(strstr(disk,"quick access visible = true")&&strstr(disk,"viewing distance = 36000")&&strstr(disk,"distant terrain = true"));
 unsigned before=reads;gui_cfg_file_tick170(92051,1,0);assert(reads==before+1);assert(frees==allocs);
 printf("PASS %u full reads in 60 seconds, equal timestamps, retries, fresh save merge, %u balanced buffers\n",idle,allocs);
}
