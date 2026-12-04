#ifdef BTW_WEATHER_EMBEDDED
/* Core owns the single embedded Oblivion; never load a second DLL. */
static void oblivion_bootstrap_prepare(const wchar_t *p){(void)p;}
static void oblivion_bootstrap_activate(void){}
static int oblivion_bootstrap_shutdown(void){return 1;}
#else
#ifndef BTW_WEATHER_OBLIVION_BOOTSTRAP_H
#define BTW_WEATHER_OBLIVION_BOOTSTRAP_H
/* BTWCore 3.6.30 embeds its original Oblivion and cannot discover a replacement
 * DLL. This optional, one-time bridge activates the extended standalone DLL
 * without rebuilding Core or adding another input/frame hook to Weather. */
HMODULE WINAPI LoadLibraryW(const wchar_t *);
BOOL WINAPI FreeLibrary(HMODULE);
static HMODULE gOblivionModule;
static int (*gOblivionInitialize)(void);
static int (*gOblivionActivate)(void);
static int (*gOblivionShutdown)(void);
static int gOblivionActivated;
static void oblivion_bootstrap_prepare(const wchar_t *weatherPath) {
    if(!GetPrivateProfileIntW(L"Integration",L"LoadOblivion",1,weatherPath))return;
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(0,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return;
    wchar_t *sep=wcsrchr(path,L'\\');if(!sep||sep-path>MAX_PATH-32)return;
    wcscpy(sep+1,L"BTWCore.ini");
    if(!GetPrivateProfileIntW(L"Modules",L"Oblivion",1,path))return;
    if(gOblivionModule){
        if(!gOblivionInitialize())log_line("OBLIVION: standalone re-prepare refused; see Oblivion.log.");
        return;
    }
    wcscpy(sep+1,L"oblivion.dll");
    HMODULE module=LoadLibraryW(path);
    if(!module){log_line("OBLIVION: external module unavailable; Weather continues independently.");return;}
    unsigned (*version)(void)=0,(*build)(void)=0;int (*initialize)(void)=0;
    int (*activate)(void)=0,(*shutdown)(void)=0;
#define OBL_RESOLVE(dst,name) do{FARPROC p=GetProcAddress(module,name);memcpy(&(dst),&p,sizeof(dst));}while(0)
    OBL_RESOLVE(version,"Oblivion_GetVersion");OBL_RESOLVE(build,"Oblivion_GetBuild");
    OBL_RESOLVE(initialize,"Oblivion_Initialize");OBL_RESOLVE(activate,"Oblivion_Activate");
    OBL_RESOLVE(shutdown,"Oblivion_Shutdown");
#undef OBL_RESOLVE
    if(!version||version()!=0x00010000u||!build||build()<0x00010100u||!initialize||!activate||!shutdown||!initialize()) {
        FreeLibrary(module);log_line("OBLIVION: standalone ABI/prepare refused; see Oblivion.log.");return;
    }
    gOblivionModule=module;gOblivionInitialize=initialize;
    gOblivionActivate=activate;gOblivionShutdown=shutdown;
    log_line("OBLIVION: standalone drop extension prepared; activation deferred to engine main thread.");
}
static void oblivion_bootstrap_activate(void) {
    if(!gOblivionModule||gOblivionActivated)return;
    if(!gOblivionActivate()){log_line("OBLIVION: main-thread activation refused; drop extension inactive.");return;}
    gOblivionActivated=1;log_line("OBLIVION: standalone drop extension active; embedded capability report preserved.");
}
static int oblivion_bootstrap_shutdown(void) {
    if(gOblivionModule&&!gOblivionShutdown())return 0;
    gOblivionActivated=0;
    /* Kept loaded until process exit. No dangling callback/unload race. */
    return 1;
}
#endif

#endif
