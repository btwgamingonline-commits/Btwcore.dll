/* Production native bridge, three-argument camera callback, transactional
 * patching and every partial-prologue unwind PC. No test shader or fixture DLL. */
#define __declspec(x)
#include "../BTWWeather.c"
int printf(const char *,...);void abort(void);void *malloc(size_t);void free(void *);
static void check_at(int v,int line){if(!v){printf("FAILED line %d\n",line);abort();}}
#define check(v) check_at(!!(v),__LINE__)
int vsnprintf(char *,size_t,const char *,__builtin_va_list);
int _snprintf(char *p,size_t n,const char *f,...){
    __builtin_va_list args;__builtin_va_start(args,f);
    int written=vsnprintf(p,n,f,args);
    __builtin_va_end(args);return written;
}
static DWORD thread53=77;
static unsigned allocations53,frees53,protects53,addCalls53,deleteCalls53,liveTables53;
static unsigned failAlloc53,failProtect53,failAdd53,failDelete53;
static WeatherRuntimeFunction53 *tables53[8];
static unsigned char host53[0x88000],sky53[0x200],manager53[0x240],render53[0xd0],camera53[16],sun53[32],sunTransform53[0x110],secondary53[0xd0];
static unsigned char alternateCamera207[16],water207[0x78u];
static unsigned waterCalls207;
static unsigned char is_underwater207(void *water,const float eye[3]){
    check(water==water207);++waterCalls207;return eye[2]<25.f;
}
static float eye53[3]={10,20,30};static unsigned originalCalls53,pushes53,maskWrites53;
static int callbackToken53,visitorToken53;
static unsigned char add_function53(WeatherRuntimeFunction53 *table,DWORD count,ULONGLONG base){
    ++addCalls53;if(addCalls53==failAdd53)return 0;check(count==1u&&table==(void *)(uintptr_t)(base+WEATHER_TRAMP_TABLE53));
    check(table->begin==0&&table->end<64&&table->unwind==64);check(liveTables53<8u);tables53[liveTables53++]=table;return 1;
}
static unsigned char delete_function53(WeatherRuntimeFunction53 *table){
    ++deleteCalls53;if(deleteCalls53==failDelete53)return 0;
    for(unsigned i=0;i<liveTables53;++i)if(tables53[i]==table){tables53[i]=tables53[--liveTables53];return 1;}
    return 0;
}
HMODULE GetModuleHandleW(const wchar_t *name){(void)name;return (HMODULE)1;}
FARPROC GetProcAddress(HMODULE module,const char *name){(void)module;FARPROC p=0;
    if(!strcmp(name,"RtlAddFunctionTable")){WeatherAddFunctionTable53 f=add_function53;memcpy(&p,&f,sizeof(p));}
    else if(!strcmp(name,"RtlDeleteFunctionTable")){WeatherDeleteFunctionTable53 f=delete_function53;memcpy(&p,&f,sizeof(p));}
    return p;
}
SIZE_T VirtualQuery(const void *p,MEMORY_BASIC_INFORMATION *m,SIZE_T n){(void)n;if((uintptr_t)p<4096u)return 0;
    m->BaseAddress=(void *)p;m->RegionSize=4096;m->State=MEM_COMMIT;m->Protect=PAGE_READWRITE;return sizeof(*m);}
DWORD GetCurrentThreadId(void){return thread53;}
/* Local flock is disabled in this retained cloud fixture; real flock clock has its own gate. */
ULONGLONG GetTickCount64(void){return 1000u;}
LPVOID VirtualAlloc(LPVOID p,SIZE_T size,DWORD type,DWORD protection){(void)p;(void)type;(void)protection;
    ++allocations53;if(allocations53==failAlloc53)return 0;return malloc(size);}
BOOL VirtualFree(LPVOID p,SIZE_T size,DWORD type){(void)size;(void)type;++frees53;free(p);return 1;}
BOOL VirtualProtect(LPVOID p,SIZE_T n,DWORD protection,DWORD *old){(void)p;(void)n;(void)protection;*old=PAGE_EXECUTE_READ;
    ++protects53;return protects53!=failProtect53;}
HANDLE GetCurrentProcess(void){return (HANDLE)1;}
BOOL FlushInstructionCache(HANDLE p,LPCVOID a,SIZE_T n){(void)p;(void)a;(void)n;return 1;}
HANDLE CreateFileW(const wchar_t*a,DWORD b,DWORD c,void*d,DWORD e,DWORD f,HANDLE g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;abort();return 0;}
BOOL WriteFile(HANDLE a,const void*b,DWORD c,DWORD*d,void*e){(void)a;(void)b;(void)c;(void)d;(void)e;abort();return 0;}
BOOL CloseHandle(HANDLE h){(void)h;abort();return 0;}
typedef struct {int refs;float value[4];} Uniform53;
static Uniform53 uniforms53[BTW_VOLUME_UNIFORMS53];
typedef struct {int refs;void *program,*uniforms[BTW_VOLUME_UNIFORMS53];} State53;
static State53 state53;
static unsigned char cloud53[256];
static void *get_state53(void *node){check(node==cloud53);return &state53;}
static void *get_attribute53(void *state,int type,unsigned member){(void)type;(void)member;return ((State53 *)state)->program;}
static void remove_attribute53(void *state,int type,unsigned member){(void)type;(void)member;((State53 *)state)->program=0;}
static int reference53(const void *p){return ++*(int *)p;}
static int unreference53(const void *p){return --*(int *)p;}
static unsigned uniform_index53(const NativeString *name){const char *s=name->capacity>15?name->ptr:(const char *)name;
    for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)if(strlen(volume_uniform_names53[i])==name->size&&!memcmp(s,volume_uniform_names53[i],name->size))return i;
    abort();return 0;
}
static void *get_uniform53(void *state,const NativeString *name){return ((State53 *)state)->uniforms[uniform_index53(name)];}
static void add_uniform53(void *state,void *u,unsigned mode){check(mode==7u);
    unsigned index=(unsigned)((Uniform53 *)u-uniforms53);check(index<BTW_VOLUME_UNIFORMS53);((State53 *)state)->uniforms[index]=u;}
static void remove_uniform53(void *state,void *u){for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)if(((State53 *)state)->uniforms[i]==u)((State53 *)state)->uniforms[i]=0;}
static unsigned char set_uniform53(void *u,const float *value){memcpy(((Uniform53 *)u)->value,value,16u);++pushes53;return 1;}
static void set_mask53(void *node,unsigned value){*(unsigned *)((unsigned char *)node+WEATHER_NODE_MASK_OFFSET53)=value;++maskWrites53;}
static void *inverse53(const void *camera,double *out){check(camera==camera53&&((uintptr_t)out&15u)==0u);
    for(unsigned i=0;i<16u;++i)out[i]=i%5==0?1.:0.;for(unsigned i=0;i<3u;++i)out[12+i]=eye53[i];return out;}
static void original_callback53(void *callback,void *camera,void *visitor){
    check(callback==&callbackToken53&&visitor==&visitorToken53);++originalCalls53;
    if(camera==camera53)eye53[0]+=5.f;else check(camera==alternateCamera207);
}
static void native_fixture53(void){
    memset(sky53,0,sizeof(sky53));memset(manager53,0,sizeof(manager53));memset(render53,0,sizeof(render53));
    memset(sun53,0,sizeof(sun53));memset(sunTransform53,0,sizeof(sunTransform53));memset(secondary53,0,sizeof(secondary53));
    gHost=host53;gMainThread=77;gLogEnabled=0;gStatus=0;thread53=77;
    *(void **)(sky53+8u)=camera53;*(void **)(sky53+0x88u)=sun53;*(void **)(sun53+0x10u)=sunTransform53;
    *(double *)(sunTransform53+0x100u)=1000.;*(void **)(manager53+8u)=render53;*(void **)(render53+0xc8u)=sky53;
    *(int *)(manager53+0x13cu)=1;*(int *)(manager53+0x140u)=2;*(float *)(manager53+0x134u)=.75f;
    unsigned char *result=manager53+0x158u;*(float *)(result+0x40u)=.6f;
    *(float *)(result+0xa0u)=.5f;*(float *)(result+0xb0u)=1.2f;
    for(unsigned i=0;i<4u;++i){*(float *)(result+0x44u+i*4u)=.4f;*(float *)(result+0x54u+i*4u)=.2f;*(float *)(result+0x74u+i*4u)=.8f;}
    *(float *)(sky53+0xd4u)=1.f;*(void **)(sky53+0x58u)=secondary53;*(int *)secondary53=1;
    *(unsigned *)(secondary53+0xc4u)=~0u;
    gCameraInverse53=inverse53;gUniformSetVec453=set_uniform53;gSetNodeMask53=set_mask53;
    gRef=reference53;gUnref=unreference53;gGetState=get_state53;gGetAttr=get_attribute53;gRemoveAttr=remove_attribute53;
    gGetUniform=get_uniform53;gAddUniform=add_uniform53;gRemoveUniform=remove_uniform53;
    for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i){uniforms53[i].refs=1;gVolumeUniforms53[i]=uniforms53+i;}
    gSampler=uniforms53;gVolumePushedValid53=0;memset(&gVolumeMotion53,0,sizeof(gVolumeMotion53));
}
static void test_bridge53(void){
    native_fixture53();VolumeNative53 n;
    check(volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5eu),&n));
    check(n.current==1&&n.next==2&&n.blend==.25f&&n.textureBlend==.6f&&n.eye[0]==10.f&&n.cameraBasis[0]==1.f&&n.cameraBasis[4]==1.f&&n.sunDir[2]>.99f);
    check(!volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5fu),&n));
    *(int *)(manager53+0x140u)=-1;check(volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5eu),&n)&&n.next==-1&&n.blend==0.f);
    *(int *)(manager53+0x13cu)=10;check(!volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5eu),&n));*(int *)(manager53+0x13cu)=1;
    *(void **)(render53+0xc8u)=0;check(!volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5eu),&n));*(void **)(render53+0xc8u)=sky53;
    unsigned nan=0x7fc00000u;memcpy(manager53+0x158u+0xa0u,&nan,4u);check(!volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5eu),&n));
    native_fixture53();check(volume_snapshot53(sky53,manager53+0x158u,(uintptr_t)(host53+0x30ad5eu),&n));
    gVolumeNative53=n;gVolumeValid53=1;gVolumeSkyOwner53=sky53;gVolumeResultOwner53=manager53+0x158u;
    gCameraCallbackOriginal53=original_callback53;gNode=0;pushes53=originalCalls53=0;
    camera_update_hook53(&callbackToken53,camera53,&visitorToken53);
    check(originalCalls53==1&&pushes53==BTW_VOLUME_UNIFORMS53&&uniforms53[3].value[0]==15.f); /* AFTER original */
    float wind=uniforms53[2].value[1];*(float *)(sky53+0xd4u)=1.1f;
    camera_update_hook53(&callbackToken53,camera53,&visitorToken53);check(uniforms53[2].value[1]>wind&&uniforms53[3].value[0]==20.f);
    wind=uniforms53[2].value[1];camera_update_hook53(&callbackToken53,camera53,&visitorToken53);check(uniforms53[2].value[1]==wind);
    unsigned old=pushes53;thread53=78;camera_update_hook53(&callbackToken53,camera53,&visitorToken53);check(pushes53==old);thread53=77;
    /* A transient bad frame can recover on the next camera update. A secondary
     * camera must not retire a valid scene or publish the wrong eye. */
    camera_update_hook53(&callbackToken53,alternateCamera207,&visitorToken53);
    check(gVolumeValid53&&gVolumeSkyOwner53==sky53&&pushes53==old);
    memcpy(manager53+0x158u+0xa0u,&nan,4u);
    camera_update_hook53(&callbackToken53,camera53,&visitorToken53);
    check(!gVolumeValid53&&gVolumeSkyOwner53==sky53&&gVolumeResultOwner53==manager53+0x158u&&pushes53==old);
    *(float *)(manager53+0x158u+0xa0u)=.5f;
    camera_update_hook53(&callbackToken53,camera53,&visitorToken53);check(gVolumeValid53&&pushes53>old);

    *(void **)(render53+0x98u)=water207;gFlockWater55=is_underwater207;
    state53.refs=2;*(int *)cloud53=2;gNode=cloud53;gAttachedState=&state53;
    gProgram=state53.program=cloud53;volume_bind53(&state53);
    gVolumeNative53.textureBlend=.6f;volume_select_primary53(sky53);
    old=pushes53;eye53[2]=20.f;
    for(unsigned i=0;i<100u;++i)camera_update_hook53(&callbackToken53,camera53,&visitorToken53);
    check(waterCalls207==100&&gVolumeNative53.underwater&&pushes53==old&&gVolumeValid53);
    check(!gNode&&!gAttachedState&&!gHiddenNext53&&!state53.program&&!state53.uniforms[0]);
    check(state53.refs==1&&*(int *)cloud53==1&&*(unsigned *)(secondary53+0xc4u)==~0u);
    eye53[2]=30.f;camera_update_hook53(&callbackToken53,camera53,&visitorToken53);
    check(waterCalls207==101&&!gVolumeNative53.underwater&&pushes53>old);
    gFlockWater55=0;gProgram=0;
    *(void **)(render53+0xc8u)=0;camera_update_hook53(&callbackToken53,camera53,&visitorToken53);check(!gVolumeValid53&&!gVolumeSkyOwner53);
    check(!gVolumeResultOwner53&&!gVolumePushedValid53&&!gVolumeMotion53.valid);
    memset(&state53,0,sizeof(state53));volume_bind53(&state53);check(volume_uniforms_bound53(&state53));
    state53.uniforms[10]=0;check(!volume_uniforms_bound53(&state53));volume_bind53(&state53);check(volume_uniforms_bound53(&state53));
    state53.uniforms[5]=(void *)0x1234;volume_unbind53(&state53);check(state53.uniforms[5]==(void *)0x1234&&!state53.uniforms[0]&&!state53.uniforms[10]);
    gVolumeValid53=1;gNode=cloud53;gVolumeNative53.textureBlend=.4f;volume_select_primary53(sky53);
    check(gHiddenNext53==secondary53&&*(int *)secondary53==2&&*(unsigned *)(secondary53+0xc4u)==0);
    *(unsigned *)(secondary53+0xc4u)=~0u;volume_select_primary53(sky53);check(*(unsigned *)(secondary53+0xc4u)==0);
    volume_restore_secondary53();check(*(int *)secondary53==1&&*(unsigned *)(secondary53+0xc4u)==~0u);
    gVolumeNative53.textureBlend=0.f;volume_select_primary53(sky53);volume_restore_secondary53();check(*(unsigned *)(secondary53+0xc4u)==0);
    volume_select_primary53(sky53);*(unsigned *)(secondary53+0xc4u)=123u;volume_restore_secondary53();check(*(unsigned *)(secondary53+0xc4u)==123u);
    gNode=0;gVolumeValid53=0;for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)gVolumeUniforms53[i]=0;gSampler=0;
}
static void test_policy53(void){
    VolumeNative53 n={0};n.next=-1;n.sunDir[2]=1.f;for(unsigned i=0;i<3u;++i)n.cameraBasis[i*3u+i]=1.f;
    VolumeMotion53 motion={0};VolumeUniforms53 u,a,b;for(int weather=0;weather<10;++weather){
        n.current=weather;n.next=-1;check(volume_policy53(&n,&motion,&a));n.next=(weather+1)%10;n.blend=0;
        check(volume_policy53(&n,&motion,&u)&&!memcmp(&a,&u,sizeof(u)));n.blend=1;check(volume_policy53(&n,&motion,&b));
        n.current=n.next;n.next=-1;check(volume_policy53(&n,&motion,&u)&&!memcmp(&b,&u,sizeof(u)));}
    n.current=1;n.next=-1;n.timer=1.f;n.wind=1.f;volume_policy53(&n,&motion,&u);float y=motion.travel[1];
    n.timer=1.1f;volume_policy53(&n,&motion,&u);check(motion.travel[1]>y);y=motion.travel[1];
    n.storm=1;n.stormDir[0]=1;n.stormDir[1]=0;volume_policy53(&n,&motion,&u);check(motion.travel[1]==y);
    n.timer=1.2f;volume_policy53(&n,&motion,&u);check(motion.travel[0]>0&&motion.travel[1]==y);float x=motion.travel[0];
    n.timer=.1f;volume_policy53(&n,&motion,&u);check(motion.travel[0]==x&&motion.travel[1]==y);
}
/* Independent forward instruction model + UNWIND_INFO interpreter. At every
 * boundary, apply only completed PUSHes; restore only codes <= ControlPc.
 * RBX is never changed by copied code, and intentionally has no SAVE record. */
static void test_unwind_pc53(unsigned char *trampoline,unsigned stolen){
    const unsigned *boundaries;static const unsigned weather[]={0,3,7,8,9,10,12,14,24,27};
    static const unsigned camera[]={0,3,7,8,9,10,15,25,28};unsigned count;
    if(stolen==14){boundaries=weather;count=sizeof(weather)/sizeof(weather[0]);}else{boundaries=camera;count=sizeof(camera)/sizeof(camera[0]);}
    const unsigned char *u=trampoline+64;check(u[0]==1&&u[1]==stolen&&u[3]==0&&u[2]==(stolen==14?5:3));
    for(unsigned k=0;k<count;++k){unsigned pc=boundaries[k],sp=64;uintptr_t stack[128]={0},reg[16],initial[16];
        for(unsigned r=0;r<16u;++r)reg[r]=initial[r]=0xabc000u+r;stack[64]=0xfaceu;
        const unsigned ends[]={8,9,10,12,14},regs[]={5,6,7,12,13};unsigned pushes=stolen==14?5:3;
        for(unsigned i=0;i<pushes;++i)if(pc>=ends[i])stack[--sp]=reg[regs[i]];
        if(stolen==15&&pc>=15)reg[5]=(uintptr_t)(stack+sp)-128u;
        if(pc>=stolen+10)reg[11]=0x11223344u;
        for(unsigned i=0;i<u[2];++i){unsigned end=u[4+i*2u],op=u[5+i*2u]&15u,r=u[5+i*2u]>>4u;
            check(op==0u);if(end<=pc)reg[r]=stack[sp++];}
        check(sp==64&&stack[sp]==0xfaceu);const unsigned nonvolatile[]={3,5,6,7,12,13,14,15};
        for(unsigned i=0;i<8u;++i)check(reg[nonvolatile[i]]==initial[nonvolatile[i]]);
    }
    check(trampoline[stolen]==0x49&&trampoline[stolen+1]==0xbb&&trampoline[stolen+10]==0x41&&trampoline[stolen+11]==0xff&&trampoline[stolen+12]==0xe3);
}
static void reset_patch53(void){
    check(!gTrampoline&&!gCameraCallbackTrampoline53&&!liveTables53);memset(host53,0,sizeof(host53));gHost=host53;
    memcpy(host53+WEATHER_SET_WEATHER_RVA,weather_set_weather_prologue,WEATHER_STOLEN);
    memcpy(host53+WEATHER_CAMERA_CALLBACK_RVA53,weather_camera_callback_prologue53,WEATHER_CAMERA_CALLBACK_STOLEN53);
    allocations53=frees53=protects53=addCalls53=deleteCalls53=0;failAlloc53=failProtect53=failAdd53=failDelete53=0;
    gStatus=BTW_WEATHER_STATUS_READY;gConfig=weather_config(0,60,45);gLogEnabled=0;gMainThread=77;gVolumeValid53=0;gNode=0;
}
static void native_entries53(void){check(!memcmp(host53+WEATHER_SET_WEATHER_RVA,weather_set_weather_prologue,WEATHER_STOLEN));
    check(!memcmp(host53+WEATHER_CAMERA_CALLBACK_RVA53,weather_camera_callback_prologue53,WEATHER_CAMERA_CALLBACK_STOLEN53));}
static void test_install53(void){
    reset_patch53();host53[WEATHER_CAMERA_CALLBACK_RVA53]^=1;check(!activate_clouds()&&!allocations53);host53[WEATHER_CAMERA_CALLBACK_RVA53]^=1;
    for(unsigned fail=1;fail<=2;++fail){reset_patch53();failAlloc53=fail;check(!activate_clouds());native_entries53();check(!liveTables53&&frees53==fail-1u);}
    for(unsigned fail=1;fail<=2;++fail){reset_patch53();failAdd53=fail;check(!activate_clouds());native_entries53();check(!liveTables53&&frees53==fail);}
    for(unsigned fail=1;fail<=6;++fail){reset_patch53();failProtect53=fail;check(!activate_clouds());
        if(fail<=4){native_entries53();check(!liveTables53&&allocations53==frees53&&!gCloudHooked&&!gCameraCallbackHooked53);}
        else {check(gCloudHooked&&gCameraCallbackHooked53&&liveTables53==2u);BTWWeather_Shutdown();native_entries53();check(!liveTables53&&allocations53==frees53);}}
    reset_patch53();check(activate_clouds());check(liveTables53==2u&&gCloudHooked&&gCameraCallbackHooked53);
    check(cloud_jump_target53(host53+WEATHER_SET_WEATHER_RVA)==(uintptr_t)weather_hook);
    check(cloud_jump_target53(host53+WEATHER_CAMERA_CALLBACK_RVA53)==(uintptr_t)camera_update_hook53);
    check(!memcmp(gTrampoline,weather_set_weather_prologue,WEATHER_STOLEN));check(!memcmp(gCameraCallbackTrampoline53,weather_camera_callback_prologue53,WEATHER_CAMERA_CALLBACK_STOLEN53));
    test_unwind_pc53(gTrampoline,WEATHER_STOLEN);test_unwind_pc53(gCameraCallbackTrampoline53,WEATHER_CAMERA_CALLBACK_STOLEN53);
    host53[WEATHER_CAMERA_CALLBACK_RVA53]=0xcc;BTWWeather_Shutdown();check(liveTables53==2u&&gCloudHooked);
    host53[WEATHER_CAMERA_CALLBACK_RVA53]=0xff;failDelete53=deleteCalls53+1;BTWWeather_Shutdown();native_entries53();check(liveTables53==2u&&gTrampoline);
    failDelete53=0;BTWWeather_Shutdown();check(!liveTables53&&allocations53==frees53&&!gStatus&&!gTrampoline&&!gCameraCallbackTrampoline53);
}
#ifndef BTW_SKY_FIXTURE
int main(void){test_bridge53();test_policy53();test_install53();
    printf("PASS Weather53: exact native snapshot/owner validation; all10 blend endpoints; camera AFTER original 3-arg callback;11 uniforms/SSO/ownership recovery; pause/rebase/continuous wind; single primary/secondary rollback; two-entry prepare failures and shutdown; dynamic unwind every partial PC for both prologues.\n");return 0;}
#endif
