#ifndef BTW_WEATHER_CLOUD_AUDIT51_H
#define BTW_WEATHER_CLOUD_AUDIT51_H
/* Inspect only the native cloud subtree, never the world. Fixed bounds and no
 * frame allocation. Run at attachment and two early follow-ups so the native
 * StateSetUpdater has applied both alternating StateSets. Later paired checks
 * are bounded to two traversals per 1024 weather updates. */
#define WEATHER_AUDIT_NODES 128u
typedef struct {
    unsigned nodes,leaves,states,programs,protectedPrograms,foreignPrograms,limited,repaired;
} CloudAudit51;
#define WEATHER_MASK_STATES 32u
typedef struct {void *state,*oldProgram;unsigned mode;} CloudMask51;
static CloudMask51 gCloudMasks51[WEATHER_MASK_STATES];
static unsigned gCloudMaskCount51;
static void cloud_restore_masks51(void) {
    for(unsigned i=0;i<gCloudMaskCount51;++i){
        CloudMask51 *m=gCloudMasks51+i;
        if(gGetAttr(m->state,gProgramType,0)==gProgram)gSetAttr(m->state,m->oldProgram,m->mode);
        gUnref(m->oldProgram);gUnref(m->state);
    }
    memset(gCloudMasks51,0,sizeof(gCloudMasks51));gCloudMaskCount51=0;
}
static int cloud_unmask51(void *state,void *program,unsigned mode) {
    if(!gNumShaders||gNumShaders(program)!=0u)return 0;
    for(unsigned i=0;i<gCloudMaskCount51;++i)if(gCloudMasks51[i].state==state){
        if(gCloudMasks51[i].oldProgram!=program)return 0;
        gSetAttr(state,gProgram,7u);return 1;
    }
    if(gCloudMaskCount51==WEATHER_MASK_STATES)return 0;
    CloudMask51 *m=gCloudMasks51+gCloudMaskCount51++;
    m->state=state;m->oldProgram=program;m->mode=mode;gRef(state);gRef(program);
    /* An empty PROTECTED Program explicitly disables shaders below the parent.
     * Replace only that proven mask, preserving it for ownership-safe rollback. */
    gSetAttr(state,gProgram,7u);return 1;
}

/* Calling Node::asGroup through its exported base implementation is incorrect:
 * it returns null even for a derived Group. Discover the actual virtual slot
 * from the exact EXE's verified PositionAttitudeTransform vtable. A fallback
 * for the host harness requires a UNIQUE exported-function match: MSVC ICF can
 * merge trivial asNode/asGroup/asTransform methods to one address. */
static NodeCastFn cloud_group_dispatch51(void *root,unsigned *slot) {
    if(!root||!gGroupAsGroup||!readable(root,sizeof(void *)))return 0;
    void **v=*(void ***)root;
    if(!readable(v,64u*sizeof(void *)))return 0;
    if(gHost&&v==(void **)(gHost+WEATHER_CLOUD_VTABLE_RVA)){
        uintptr_t target=*(const uintptr_t *)(gHost+WEATHER_AS_GROUP_IAT_RVA);
        if(v[WEATHER_AS_GROUP_SLOT]!=(void *)(gHost+WEATHER_AS_GROUP_THUNK_RVA)||
           target!=(uintptr_t)gGroupAsGroup)return 0;
        *slot=WEATHER_AS_GROUP_SLOT;NodeCastFn f=0;memcpy(&f,v+*slot,sizeof(f));return f;
    }
    unsigned matches=0;
    for(unsigned i=0;i<64u;++i){
        NodeCastFn f=0;memcpy(&f,v+i,sizeof(f));
        if(f==gGroupAsGroup){*slot=i;++matches;}
    }
    return matches==1u?gGroupAsGroup:0;
}
static int cloud_scan51(void *root,CloudAudit51 *out) {
    void *pending[WEATHER_AUDIT_NODES];unsigned used=1,slot=0;
    memset(out,0,sizeof(*out));pending[0]=root;
    if(!gNumChildren||!gChild||!gGetAttrPair||!cloud_group_dispatch51(root,&slot))return 0;
    while(used&&out->nodes<WEATHER_AUDIT_NODES){
        void *node=pending[--used];
        if(!readable(node,sizeof(void *))){out->limited=1;continue;}
        ++out->nodes;
        void *state=gGetState(node);
        if(state){
            ++out->states;
            const void *pair=gGetAttrPair(state,gProgramType,0);
            if(pair&&readable(pair,12u)){
                void *program=*(void *const *)pair;
                unsigned mode=*(const unsigned *)((const unsigned char *)pair+8u);
                if(program){++out->programs;if(program!=gProgram)++out->foreignPrograms;
                    if(mode&4u){++out->protectedPrograms;
                        if(program!=gProgram)out->repaired+=(unsigned)cloud_unmask51(state,program,mode);}}
            }
        }
        void **v=*(void ***)node;NodeCastFn cast=0;
        if(!readable(v,(slot+1u)*sizeof(void *))){out->limited=1;continue;}
        memcpy(&cast,v+slot,sizeof(cast));
        void *group=cast?cast(node):0;
        unsigned children=group?gNumChildren(group):0;
        if(!children)++out->leaves;
        if(children>WEATHER_AUDIT_NODES-used){children=WEATHER_AUDIT_NODES-used;out->limited=1;}
        for(unsigned i=0;i<children;++i){void *child=gChild(group,i);if(child)pending[used++]=child;}
    }
    if(used)out->limited=1;
    return 1;
}
static void cloud_audit51(void *root) {
    CloudAudit51 a;
    if(!cloud_scan51(root,&a)){
        if(gCloudUpdates<=65u)log_line("CLOUD-TREE 1.2.0/RC12.53: native virtual dispatch unavailable; parent attachment alone does not confirm rendering.");return;
    }
    if(!gLogEnabled||(!a.repaired&&gCloudUpdates>65u))return;
    char line[280];
    _snprintf(line,sizeof(line),
        "CLOUD-TREE 1.2.0/RC12.53: nodes=%u leaves=%u states=%u programs=%u protected=%u foreign=%u repairedEmpty=%u bounded=%u; nonempty custom programs retained.",
        a.nodes,a.leaves,a.states,a.programs,a.protectedPrograms,a.foreignPrograms,a.repaired,a.limited);
    log_line(line);
}
static int cloud_milli51(float value) {
    if(!(value>=-4.f&&value<=4.f))return -9999;
    return (int)(value*1000.f);
}
static void cloud_texture_name51(char name[97],const NativeString *str) {
    const char *text=str->capacity>15u?str->ptr:(const char *)str;
    size_t n=str->size>96u?96u:str->size;
    if(str->size>str->capacity||str->size>4096u||(n&&!readable(text,n))){
        memcpy(name,"<unavailable>",14u);return;
    }
    if(n)memcpy(name,text,n);name[n]=0;
}
static void cloud_inputs51(const void *result) {
    if(!gLogEnabled||!readable(result,WEATHER_RESULT_MIN_SIZE))return;
    const unsigned char *r=result;char current[97],next[97],line[512];
    cloud_texture_name51(current,(const NativeString *)r);
    cloud_texture_name51(next,(const NativeString *)(r+32u));
    float blend=*(const float *)(r+WEATHER_RESULT_BLEND_OFFSET);
    const float *fog=(const float *)(r+WEATHER_RESULT_FOG_OFFSET);
    _snprintf(line,sizeof(line),
        "CLOUD-INPUT 1.2.0/RC12.53: current='%s' next='%s' blendPermille=%d fogRGBPermille=%d,%d,%d profile=%d samples=%u; native textures are diagnostic only; 3D coverage uses live weather IDs.",
        current,next,cloud_milli51(blend),cloud_milli51(fog[0]),cloud_milli51(fog[1]),cloud_milli51(fog[2]),
        gConfig.profile,weather_samples(gConfig.profile));
    log_line(line);
}
#endif
