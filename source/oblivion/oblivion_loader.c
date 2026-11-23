#define BTW_OBLIVION_EMBEDDED 1
#include "oblivion.c"
int BTWOblivion_Initialize(void){selfModule=GetModuleHandleW(L"BTWCore.dll");return Oblivion_Initialize();}
void BTWOblivion_Tick(void){
 static ULONGLONG prior;
 ULONGLONG tick=GetTickCount64();
 if(prior&&tick-prior<50u)return;
 prior=tick;Oblivion_Tick();
}
