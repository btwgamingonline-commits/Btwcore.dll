#define BTWRINGS_EMBEDDED 1
#include "BTWRings.c"
void BTWCore_SetModuleBit(unsigned);
void BTWRings_CoreTick60(void){
 static int active,disabled;static ULONGLONG tried;
 if(active||disabled)return;
 wchar_t path[1024];DWORD n=GetModuleFileNameW(GetModuleHandleW(L"BTWCore.dll"),path,1024);
 if(!n||n>=990)return;wchar_t *end=wcsrchr(path,L'\\');if(!end)return;end[1]=0;wcscat(path,L"BTWCore.ini");
 if(!GetPrivateProfileIntW(L"Modules",L"Rings",1,path)){disabled=1;return;}
 ULONGLONG now=GetTickCount64();if(tried&&now-tried<2000u)return;tried=now;
 if(BTWRings_InitializeEmbedded60()){active=1;BTWCore_SetModuleBit(4096u);}
}
