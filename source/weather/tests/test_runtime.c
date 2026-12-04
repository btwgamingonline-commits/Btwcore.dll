/* Host-side integration test. The real attachment callback is exercised with
 * an OSG test double: native weather always runs, no repeated allocations or
 * StateSet writes, reference ownership, replacement, conflict and opt-out. */
#define __declspec(x)
#include "../BTWWeather.c"
int printf(const char *,...);
/* This manual READY fixture has no NetSync owner; full init integration is tested separately. */
int BTWNetSync_WeatherMoveOwner55(void **hook,void **original){if(hook)*hook=0;if(original)*original=0;return 0;}
void abort(void);
int _snprintf(char *p,size_t n,const char *format,...){(void)p;(void)n;(void)format;abort();return 0;}
typedef struct { int refs;void *program,*uniform; } FakeNode;
static int calls,writes,removes,uniforms,queries;
static unsigned lastSetMode,auditMode51=7u;
static void *stateOwner,*replacementState;
static DWORD threadId=77;
static void check(int value){if(!value)abort();}
static void native_weather(void *self,const void *result){check(self&&result);++calls;}
static int ref_node(const void *node){return ++((FakeNode *)node)->refs;}
static int unref_node(const void *node){return --((FakeNode *)node)->refs;}
static void *state(void *node){++queries;return node==stateOwner&&replacementState?replacementState:node;}
static void *get_attr(void *ss,int type,unsigned member){(void)type;(void)member;return ((FakeNode *)ss)->program;}
static void set_attr(void *ss,void *p,unsigned mode){check(mode==7||mode==4);lastSetMode=mode;((FakeNode *)ss)->program=p;++writes;}
static void add_uniform(void *ss,void *u,unsigned mode){check(mode==7);((FakeNode *)ss)->uniform=u;++uniforms;}
static void *get_uniform(void *ss,const NativeString *name){
    check(name->size==15u&&name->capacity==15u&&!memcmp(name,"btwCloudWeather",15u));
    return ((FakeNode *)ss)->uniform;
}
static void remove_attr(void *ss,int type,unsigned member){(void)type;(void)member;((FakeNode *)ss)->program=0;++removes;}
static void remove_uniform(void *ss,void *u){check(((FakeNode *)ss)->uniform==u);((FakeNode *)ss)->uniform=0;}
SIZE_T VirtualQuery(const void *p,MEMORY_BASIC_INFORMATION *m,SIZE_T n){
    (void)n;m->BaseAddress=(void *)p;m->RegionSize=4096;m->State=MEM_COMMIT;m->Protect=PAGE_READWRITE;return sizeof(*m);
}
DWORD GetCurrentThreadId(void){return threadId;}
ULONGLONG GetTickCount64(void){return 1000;}
HMODULE GetModuleHandleW(const wchar_t *name){(void)name;abort();return 0;}
FARPROC GetProcAddress(HMODULE m,const char *name){(void)m;(void)name;abort();return 0;}
HANDLE CreateFileW(const wchar_t*a,DWORD b,DWORD c,void*d,DWORD e,DWORD f,HANDLE g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;abort();return 0;}
BOOL WriteFile(HANDLE a,const void*b,DWORD c,DWORD*d,void*e){(void)a;(void)b;(void)c;(void)d;(void)e;abort();return 0;}
BOOL CloseHandle(HANDLE h){(void)h;abort();return 0;}
LPVOID VirtualAlloc(LPVOID a,SIZE_T n,DWORD t,DWORD p){(void)a;(void)n;(void)t;(void)p;abort();return 0;}
BOOL VirtualFree(LPVOID a,SIZE_T n,DWORD t){(void)a;(void)n;(void)t;abort();return 0;}
BOOL VirtualProtect(LPVOID a,SIZE_T n,DWORD p,DWORD *o){(void)a;(void)n;(void)p;(void)o;abort();return 0;}
HANDLE GetCurrentProcess(void){abort();return 0;}
BOOL FlushInstructionCache(HANDLE h,LPCVOID p,SIZE_T n){(void)h;(void)p;(void)n;abort();return 0;}
typedef struct {int refs;unsigned shaders;} FakeProgram51;
typedef struct AuditNode51 {
    void **vtable;FakeNode *state;struct AuditNode51 *children[2];unsigned count;
} AuditNode51;
static void *audit_as_group(void *node){return node;}
static void *audit_not_group(void *node){(void)node;return 0;}
static void *audit_state(void *node){return ((AuditNode51 *)node)->state;}
static unsigned audit_count(const void *node){return ((const AuditNode51 *)node)->count;}
static void *audit_child(void *node,unsigned i){
    AuditNode51 *n=node;return n->children[i<2u?i:0u];
}
static const void *audit_pair(void *state,int type,unsigned member){
    static struct {void *program;unsigned mode;} pair;
    (void)type;(void)member;pair.program=((FakeNode *)state)->program;pair.mode=auditMode51;return &pair;
}
static unsigned audit_shaders(const void *p){return ((const FakeProgram51 *)p)->shaders;}
static void test_cloud_audit(void){
    void *groupVtable[64]={0},*leafVtable[64]={0};
    NodeCastFn group=audit_as_group,leaf=audit_not_group;
    memcpy(groupVtable+9,&group,sizeof(group));memcpy(leafVtable+9,&leaf,sizeof(leaf));
    FakeProgram51 own={1,2},empty={1,0},custom={1,2};
    FakeNode parentState={1,&own,0},emptyState={1,&empty,0},customState={1,&custom,0};
    AuditNode51 a={leafVtable,&emptyState,{0,0},0},b={leafVtable,&customState,{0,0},0};
    AuditNode51 root={groupVtable,&parentState,{&a,&b},2};CloudAudit51 result;
    gProgram=&own;gGetState=audit_state;gGroupAsGroup=group;gNumChildren=audit_count;
    gChild=audit_child;gGetAttrPair=audit_pair;gNumShaders=audit_shaders;
    memcpy(groupVtable+10,&group,sizeof(group));
    check(!cloud_scan51(&root,&result)&&!result.nodes&&!gCloudMaskCount51);
    groupVtable[10]=0;
    auditMode51=4u;
    check(cloud_scan51(&root,&result));
    check(result.nodes==3u&&result.leaves==2u&&result.programs==3u&&result.repaired==1u&&!result.limited);
    check(emptyState.program==&own&&customState.program==&custom&&gCloudMaskCount51==1u);
    check(emptyState.refs==2&&empty.refs==2&&custom.refs==1);
    check(cloud_scan51(&root,&result)&&!result.repaired&&gCloudMaskCount51==1u);
    emptyState.program=&empty;check(cloud_scan51(&root,&result)&&result.repaired==1u);
    check(gCloudMaskCount51==1u&&empty.refs==2&&emptyState.refs==2);
    cloud_restore_masks51();check(emptyState.program==&empty&&empty.refs==1&&emptyState.refs==1&&lastSetMode==4u);
    check(cloud_scan51(&root,&result)&&result.repaired==1u);
    emptyState.program=&custom;cloud_restore_masks51();
    check(emptyState.program==&custom&&empty.refs==1&&emptyState.refs==1);
    root.children[0]=&root;root.children[1]=&root;root.count=256;
    check(cloud_scan51(&root,&result)&&result.nodes==WEATHER_AUDIT_NODES&&result.limited);
    gProgram=0;gGetState=state;gGroupAsGroup=0;gNumChildren=0;gChild=0;gGetAttrPair=0;gNumShaders=0;auditMode51=7u;
}
int main(void){
    /* Legacy native-cloud StateSet control, without the new independent NIF layer. */
    gWatchSkies61=0;
    NativeString shortName={0},longName={0};char textureName[97];
    memcpy(&shortName,"tx_sky",6u);shortName.size=6u;shortName.capacity=15u;
    cloud_texture_name51(textureName,&shortName);check(!strcmp(textureName,"tx_sky"));
    longName.ptr="textures/tx_weather_clouds.dds";longName.size=strlen(longName.ptr);longName.capacity=longName.size;
    cloud_texture_name51(textureName,&longName);check(!strcmp(textureName,longName.ptr));
    longName.size=5000u;cloud_texture_name51(textureName,&longName);check(!strcmp(textureName,"<unavailable>"));
    float nanValue=0;unsigned nanBits=0x7fc00000u;memcpy(&nanValue,&nanBits,4u);
    check(cloud_milli51(.25f)==250&&cloud_milli51(nanValue)==-9999);
    for(int profile=-10;profile<=10;++profile){
        WeatherConfig c=weather_config(profile,-40,200);
        check(c.relief==0&&c.depth==100);
        check(c.profile==((profile>=-1&&profile<=2)?profile:-1));
        check(weather_samples(c.profile)<=32);
    }
    unsigned char sky[512]={0};FakeNode a={1,0,0},b={1,0,0};int result=1;
    sky[WEATHER_CREATED_OFFSET]=1;*(void **)(sky+WEATHER_CLOUD_NODE_OFFSET)=&a;
    gVolumeValid53=1;gVolumeSkyOwner53=sky; /* standalone ownership fixture, ABI snapshot has its own tests */
    gOriginal=native_weather;gLogEnabled=0;gMainThread=77;gStatus=BTW_WEATHER_STATUS_READY|BTW_WEATHER_STATUS_HOOKED;
    gProgram=(void *)1;gSampler=(void *)2;gGetState=state;gGetOrCreateState=state;gGetAttr=get_attr;
    gRef=ref_node;gUnref=unref_node;gSetAttr=set_attr;gAddUniform=add_uniform;gRemoveAttr=remove_attr;gRemoveUniform=remove_uniform;
    gGetUniform=get_uniform;
    weather_hook(sky,&result);check(calls==1&&writes==1&&uniforms==1&&a.refs==3&&a.program==gProgram);
    int oldQueries=queries;
    for(int i=0;i<100000;++i)weather_hook(sky,&result);
    check(calls==100001&&writes==1&&uniforms==1&&queries<=oldQueries+200&&a.refs==3);
    *(void **)(sky+WEATHER_CLOUD_NODE_OFFSET)=&b;weather_hook(sky,&result);
    check(a.refs==1&&!a.program&&!a.uniform&&b.refs==3&&b.program==gProgram&&writes==2&&removes==1);
    BTWWeather_RequestNative();weather_hook(sky,&result);
    check(b.refs==1&&!b.program&&!b.uniform&&!gNode&&removes==2);
    weather_hook(sky,&result);check(removes==2&&writes==2);
    gNativeRequested=0;gStatus=BTW_WEATHER_STATUS_READY|BTW_WEATHER_STATUS_HOOKED;
    b.program=(void *)99;weather_hook(sky,&result);
    check(b.program==(void *)99&&b.refs==1&&!gNode&&(gStatus&BTW_WEATHER_STATUS_CONFLICT));
    gStatus=BTW_WEATHER_STATUS_READY|BTW_WEATHER_STATUS_HOOKED;b.program=0;threadId=78;
    weather_hook(sky,&result);check(!gNode&&!b.program&&(gStatus&BTW_WEATHER_STATUS_REFUSED));
    check(calls==100006);
    /* A stable CloudNode pointer does not mean its StateSet is still ours.
     * Model the engine dropping the old state, then replacing/clearing it. */
    FakeNode c={1,0,0},d={1,0,0};threadId=77;
    gStatus=BTW_WEATHER_STATUS_READY|BTW_WEATHER_STATUS_HOOKED;
    *(void **)(sky+WEATHER_CLOUD_NODE_OFFSET)=&c;weather_hook(sky,&result);
    check(c.program==gProgram&&gAttachedState==&c&&c.refs==3);
    stateOwner=&c;replacementState=&d;
    gCloudUpdates=1023;weather_hook(sky,&result);
    check(d.program==gProgram&&d.uniform==gSampler&&gAttachedState==&d&&c.refs==2&&d.refs==2);
    check(!c.program&&!c.uniform); /* Cleanup targeted the old buffer. */
    d.program=d.uniform=0;gCloudUpdates=1023;weather_hook(sky,&result);
    check(d.program==gProgram&&d.uniform==gSampler&&c.refs==2);
    int priorWrites=writes,priorUniforms=uniforms;d.uniform=0;gCloudUpdates=1023;weather_hook(sky,&result);
    check(d.uniform==gSampler&&writes==priorWrites&&uniforms==priorUniforms+1);
    FakeProgram51 rootEmpty={1,0};d.program=&rootEmpty;gNumShaders=audit_shaders;gGetAttrPair=audit_pair;
    gCloudUpdates=1023;weather_hook(sky,&result);
    check(d.program==gProgram&&d.uniform==gSampler&&rootEmpty.refs==2&&d.refs==3&&gCloudMaskCount51==1u);
    int priorQueries=queries;priorWrites=writes;threadId=78;gCloudUpdates=1023;
    weather_hook(sky,&result);
    check(gNode==&c&&d.program==gProgram&&c.refs==2&&queries==priorQueries&&writes==priorWrites);
    check(gStatus&BTW_WEATHER_STATUS_REFUSED);
    gNativeRequested=1;weather_hook(sky,&result);
    check(gNode==&c&&d.program==gProgram&&queries==priorQueries&&writes==priorWrites);
    FakeNode inherited={1,d.program,d.uniform}; /* OSG shallow copy before the next weather update. */
    replacementState=&inherited;
    threadId=77;weather_hook(sky,&result);gNativeRequested=0;
    check(d.program==&rootEmpty&&!d.uniform&&c.refs==1&&d.refs==1&&rootEmpty.refs==1&&!gAttachedState&&!gNode);
    check(inherited.program==&rootEmpty&&!inherited.uniform&&inherited.refs==1);
    gNumShaders=0;gGetAttrPair=0;
    stateOwner=replacementState=0;
    gProgram=gSampler=0;gStatus=BTW_WEATHER_STATUS_READY;threadId=77;
    gConfig=weather_config(-1,60,45);
    gVisualConfig=(VisualFilterConfig){1,1,1};
    check(BTWWeather_Activate());
    check(gFeatures==(28u|BTW_WEATHER_FEATURE_NO_FOG_PARTICLES94)&&!gCloudHooked);
    check(BTWWeather_GetABI()==0x00010000u&&BTWWeather_GetVersion()==0x00010000u);
    check(BTWWeather_GetBuild()==BTW_WEATHER_BUILD);
    check(BTWWeather_Activate());threadId=78;check(!BTWWeather_Activate());threadId=77;
    BTWWeather_Shutdown();check(!gStatus&&!gFeatures&&!gMainThread);
    gStatus=BTW_WEATHER_STATUS_READY|BTW_WEATHER_STATUS_DISABLED;
    check(BTWWeather_Activate());threadId=78;check(!BTWWeather_Activate());threadId=77;
    BTWWeather_Shutdown();check(!gStatus&&!gMainThread);
    test_cloud_audit();
    printf("PASS: config bounds, 100000 updates with <=200 paired OSG checks and no writes/allocations, StateSet/program/sampler recovery, protected-empty-child repair/rollback/custom preservation, ambiguous vtable refusal, bounded cyclic tree, replacement, native fallback, cached-node/native-detach thread guards, Profile=-1 preserves extensions, stable Core loader ABI, shutdown.\n");
    return 0;
}
