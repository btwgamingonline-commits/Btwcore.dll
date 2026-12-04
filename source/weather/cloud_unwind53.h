#ifndef BTW_CLOUD_UNWIND53_H
#define BTW_CLOUD_UNWIND53_H
/* Windows x64 unwind for the COPIED partial prologues, not the complete native
 * frame. No native exception handler is copied: continuation runs inside the
 * original EXE, whose original .pdata/.xdata then owns the full frame. */
typedef struct {unsigned begin,end,unwind;} WeatherRuntimeFunction53;
typedef unsigned char (*WeatherAddFunctionTable53)(WeatherRuntimeFunction53 *,DWORD,ULONGLONG);
typedef unsigned char (*WeatherDeleteFunctionTable53)(WeatherRuntimeFunction53 *);
static WeatherAddFunctionTable53 gAddFunctionTable53;
static WeatherDeleteFunctionTable53 gDeleteFunctionTable53;
#define WEATHER_TRAMP_SIZE53 128u
#define WEATHER_TRAMP_UNWIND53 64u
#define WEATHER_TRAMP_TABLE53 96u
static int cloud_unwind_api53(void){
    if(gAddFunctionTable53&&gDeleteFunctionTable53)return 1;
    HMODULE kernel=GetModuleHandleW(L"kernel32.dll");if(!kernel)return 0;
    FARPROC p=GetProcAddress(kernel,"RtlAddFunctionTable");memcpy(&gAddFunctionTable53,&p,sizeof(gAddFunctionTable53));
    p=GetProcAddress(kernel,"RtlDeleteFunctionTable");memcpy(&gDeleteFunctionTable53,&p,sizeof(gDeleteFunctionTable53));
    return gAddFunctionTable53&&gDeleteFunctionTable53;
}
static void cloud_continue53(unsigned char *p,const void *target){
    /* FF25 is a possible x64 epilogue terminator; the copied frame has NOT
     * been popped. R11 is volatile and neither native continuation needs its
     * incoming value. This MOV/JMP sequence keeps partial-frame unwind active. */
    p[0]=0x49;p[1]=0xbb;memcpy(p+2,&target,8u);p[10]=0x41;p[11]=0xff;p[12]=0xe3;
}
static int cloud_release_trampoline53(void *t){
    if(!t)return 1;
    WeatherRuntimeFunction53 *table=(WeatherRuntimeFunction53 *)((unsigned char *)t+WEATHER_TRAMP_TABLE53);
    if(!gDeleteFunctionTable53||!gDeleteFunctionTable53(table))return 0;
    return VirtualFree(t,0,MEM_RELEASE)!=0;
}
static unsigned char *cloud_trampoline53(unsigned char *target,unsigned stolen){
    if(!cloud_unwind_api53())return 0;
    unsigned char *t=VirtualAlloc(0,WEATHER_TRAMP_SIZE53,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!t)return 0;
    memset(t,0,WEATHER_TRAMP_SIZE53);memcpy(t,target,stolen);cloud_continue53(t+stolen,target+stolen);
    /* setWeather: five pushes -> RSP=entry-40.
     * camera callback: three pushes -> RSP=entry-24.
     * RBX remains unchanged throughout both copied prologues, so its live
     * value is already the caller value. Do not encode its redundant SAVE:
     * an offset relative to final RSP would be wrong at a partial-prologue PC.
     * Callback LEA RBP does not declare an unwind frame register (native also
     * uses FrameRegister=0); PUSH RBP already preserves its incoming value. */
    static const unsigned char weatherUnwind[]={1,14,5,0,14,0xd0,12,0xc0,10,0x70,9,0x60,8,0x50,0,0};
    static const unsigned char cameraUnwind[]={1,15,3,0,10,0x70,9,0x60,8,0x50,0,0};
    if(stolen==WEATHER_STOLEN)memcpy(t+WEATHER_TRAMP_UNWIND53,weatherUnwind,sizeof(weatherUnwind));
    else if(stolen==WEATHER_CAMERA_CALLBACK_STOLEN53)memcpy(t+WEATHER_TRAMP_UNWIND53,cameraUnwind,sizeof(cameraUnwind));
    else {VirtualFree(t,0,MEM_RELEASE);return 0;}
    WeatherRuntimeFunction53 *table=(WeatherRuntimeFunction53 *)(t+WEATHER_TRAMP_TABLE53);
    table->begin=0;table->end=stolen+13u;table->unwind=WEATHER_TRAMP_UNWIND53;
    DWORD old=0;if(!VirtualProtect(t,WEATHER_TRAMP_SIZE53,PAGE_EXECUTE_READ,&old)){VirtualFree(t,0,MEM_RELEASE);return 0;}
    if(!FlushInstructionCache(GetCurrentProcess(),t,WEATHER_TRAMP_SIZE53)||!gAddFunctionTable53(table,1u,(ULONGLONG)(uintptr_t)t)){
        VirtualFree(t,0,MEM_RELEASE);return 0;
    }
    return t;
}
#endif
