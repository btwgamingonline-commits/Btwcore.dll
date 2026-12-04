#ifndef BTW_VOLUME_RUNTIME53_H
#define BTW_VOLUME_RUNTIME53_H
/* All offsets belong only to SHA-pinned TES3MP081. vendor/rc53_weather_abi
 * and tools/verify_host.py prove native callers and field reads. */
static int volume_finite53(float x,float magnitude){return x>=-magnitude&&x<=magnitude;}
static void *volume_rendering53(const void *sky,const void *result){
    uintptr_t address=(uintptr_t)result;
    if(!readable(sky,WEATHER_SKY_MIN_SIZE)||address<WEATHER_RESULT_OWNER53)return 0;
    unsigned char *owner=(unsigned char *)(address-WEATHER_RESULT_OWNER53);
    if(!readable(owner,0x21cu))return 0;
    void *rendering=*(void **)(owner+8u);
    return readable(rendering,0xd0u)&&*(void **)((unsigned char *)rendering+0xc8u)==sky?rendering:0;
}
static int volume_snapshot53(void *self,const void *result,uintptr_t caller,VolumeNative53 *out){
    if(caller!=(uintptr_t)(gHost+WEATHER_NATIVE_CALLER53))return 0;
    void *rendering=volume_rendering53(self,result);if(!rendering)return 0;
    const unsigned char *owner=(const unsigned char *)result-WEATHER_RESULT_OWNER53;
    VolumeNative53 n={0};const unsigned char *r=result,*s=self;
    n.current=*(const int *)(owner+0x13cu);n.next=*(const int *)(owner+0x140u);
    if(n.current<0||n.current>9||n.next< -1||n.next>9)return 0;
    float factor=*(const float *)(owner+0x134u);
    n.blend=n.next<0?0.f:1.f-factor;
    n.textureBlend=*(const float *)(r+0x40u);n.wind=*(const float *)(r+0xa0u);
    n.cloudSpeed=*(const float *)(r+0xb0u);n.timer=*(const float *)(s+0xd4u);n.storm=*(r+0xc0u)!=0;
    if(!volume_finite53(factor,2.f)||!volume_finite53(n.textureBlend,2.f)||
       !volume_finite53(n.wind,100.f)||!volume_finite53(n.cloudSpeed,100.f)||!volume_finite53(n.timer,10000000.f))return 0;
    for(unsigned i=0;i<3u;++i){
        n.stormDir[i]=*(const float *)(s+0xdcu+4u*i);
        if(!volume_finite53(n.stormDir[i],100.f))return 0;
    }
    for(unsigned i=0;i<4u;++i){
        n.fog[i]=*(const float *)(r+0x44u+4u*i);n.ambient[i]=*(const float *)(r+0x54u+4u*i);
        n.sun[i]=*(const float *)(r+0x74u+4u*i);
        if(!volume_finite53(n.fog[i],10.f)||!volume_finite53(n.ambient[i],10.f)||!volume_finite53(n.sun[i],10.f))return 0;
    }
    void *sun=*(void *const *)(s+0x88u);
    if(!readable(sun,0x18u))return 0;
    void *sunTransform=*(void **)((unsigned char *)sun+0x10u);
    if(!readable(sunTransform,0x108u))return 0;
    float length2=0.f;
    for(unsigned i=0;i<3u;++i){n.sunDir[i]=(float)*(const double *)((unsigned char *)sunTransform+0xf0u+i*8u);
        if(!volume_finite53(n.sunDir[i],100000.f))return 0;length2+=n.sunDir[i]*n.sunDir[i];}
    if(!(length2>0.000001f))return 0;
    float inv=volume_inv_sqrt53(length2);for(unsigned i=0;i<3u;++i)n.sunDir[i]*=inv;
    void *camera=*(void *const *)(s+8u);
    if(!readable(camera,sizeof(void *))||!gCameraInverse53)return 0;
    /* MSVC member return-by-value: RCX=this,RDX=hidden Matrixd output.
     * Native EXE call0x57316 proves this ordering; Matrixd is 16-aligned. */
    _Alignas(16) double matrix[16];memset(matrix,0,sizeof(matrix));
    if(gCameraInverse53(camera,matrix)!=matrix)return 0;
    for(unsigned i=0;i<3u;++i){n.eye[i]=(float)matrix[12u+i];
        if(!volume_finite53(n.eye[i],100000000.f))return 0;
        for(unsigned j=0;j<3u;++j){float x=(float)matrix[i*4u+j];if(!volume_finite53(x,2.f))return 0;n.cameraBasis[i*3u+j]=x;}}
    for(unsigned i=0;i<3u;++i){float l=0.f;for(unsigned j=0;j<3u;++j)l+=n.cameraBasis[i*3u+j]*n.cameraBasis[i*3u+j];
        if(!(l>0.9f&&l<1.1f))return 0;}
    n.underwater=weather_underwater207(rendering,n.eye);
    n.rotation[3]=1.f;*out=n;return 1;
}
static void *volume_get_uniform53(void *state,unsigned index){
    if(!gGetUniform||index>=BTW_VOLUME_UNIFORMS53)return 0;
    NativeString name={0};const char *text=volume_uniform_names53[index];name.size=strlen(text);
    if(name.size<=15u){memcpy(&name,text,name.size);name.capacity=15u;}
    else {name.ptr=text;name.capacity=name.size;}
    return gGetUniform(state,&name);
}
static void volume_bind53(void *state){
    if(gVolumeUniforms53[0]){for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)gAddUniform(state,gVolumeUniforms53[i],7u);}
    else if(gSampler)gAddUniform(state,gSampler,7u); /* legacy ownership fixture */
}
static int volume_uniforms_bound53(void *state){
    if(!gGetUniform)return 1;
    if(!gVolumeUniforms53[0])return volume_get_uniform53(state,0u)==gSampler;
    for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)if(volume_get_uniform53(state,i)!=gVolumeUniforms53[i])return 0;
    return 1;
}
static void volume_unbind53(void *state){
    if(!state)return;
    if(gVolumeUniforms53[0]){for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)
        if(!gGetUniform||volume_get_uniform53(state,i)==gVolumeUniforms53[i])gRemoveUniform(state,gVolumeUniforms53[i]);}
    else if(gSampler&&(!gGetUniform||volume_get_uniform53(state,0u)==gSampler))gRemoveUniform(state,gSampler);
}
static void volume_push53(void){
    if(!gVolumeValid53||!gUniformSetVec453||!gVolumeUniforms53[0])return;
    VolumeUniforms53 values;
    if(!volume_policy53(&gVolumeNative53,&gVolumeMotion53,&values))return;
    const float *v=(const float *)&values,*old=(const float *)&gVolumePushed53;
    for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i)
        if(!gVolumePushedValid53||memcmp(v+i*4u,old+i*4u,4u*sizeof(float)))gUniformSetVec453(gVolumeUniforms53[i],v+i*4u);
    gVolumeValues53=values;gVolumePushed53=values;gVolumePushedValid53=1;
}
static void volume_restore_secondary53(void){
    if(!gHiddenNext53)return;
    if(readable(gHiddenNext53,WEATHER_NODE_MASK_OFFSET53+4u)&&
       *(const unsigned *)((unsigned char *)gHiddenNext53+WEATHER_NODE_MASK_OFFSET53)==0u&&gSetNodeMask53)
        gSetNodeMask53(gHiddenNext53,volume_secondary_mask53(0,gNextNativeMask53));
    gUnref(gHiddenNext53);gHiddenNext53=0;gNextNativeMask53=0;
}
static void volume_select_primary53(void *self){
    if(!gVolumeValid53||!gNode||!gSetNodeMask53||!readable(self,WEATHER_NEXT_CLOUD_OFFSET53+8u))return;
    void *next=*(void **)((unsigned char *)self+WEATHER_NEXT_CLOUD_OFFSET53);
    if(next!=gHiddenNext53){volume_restore_secondary53();
        if(!readable(next,WEATHER_NODE_MASK_OFFSET53+4u))return;gRef(next);gHiddenNext53=next;}
    gNextNativeMask53=volume_native_secondary_mask53(gVolumeNative53.textureBlend);
    unsigned mask=*(const unsigned *)((unsigned char *)next+WEATHER_NODE_MASK_OFFSET53);
    if(mask!=volume_secondary_mask53(1,gNextNativeMask53))gSetNodeMask53(next,0u);
}
#endif
