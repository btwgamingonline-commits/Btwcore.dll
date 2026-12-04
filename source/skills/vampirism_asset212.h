#include "vampirism_icon212.h"

BOOL CreateDirectoryW(const wchar_t*,void*);
static const char leechIcon212[]="textures/btw_skills/vampirism212.png";

static void leech_install_icon212(void){
 wchar_t path[MAX_PATH],temporary[MAX_PATH];
 DWORD n=GetModuleFileNameW(0,path,MAX_PATH);
 if(!n||n>=MAX_PATH)return;
 wchar_t *name=wcsrchr(path,L'\\');
 if(!name||name-path+75>=MAX_PATH)return;
 ++name;
 wcscpy(name,L"Data Files");CreateDirectoryW(path,0);
 wcscat(name,L"\\Textures");CreateDirectoryW(path,0);
 wcscat(name,L"\\btw_skills");CreateDirectoryW(path,0);
 wcscat(name,L"\\vampirism212.png");
 HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|4u,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(f!=INVALID_HANDLE_VALUE){CloseHandle(f);return;}
 wcscpy(temporary,path);
 _snwprintf(temporary+wcslen(path),20,L".%u.tmp",GetCurrentProcessId());
 f=CreateFileW(temporary,0x40000000u,0,0,2u,FILE_ATTRIBUTE_NORMAL,0);
 if(f==INVALID_HANDLE_VALUE)return;
 int written=gui_cfg_write_bytes170(f,(const char*)vampirismPng212,sizeof(vampirismPng212))&&FlushFileBuffers(f);
 CloseHandle(f);
 if(!written||!MoveFileExW(temporary,path,8u))DeleteFileW(temporary);
}
