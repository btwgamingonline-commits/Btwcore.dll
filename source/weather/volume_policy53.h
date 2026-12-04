#ifndef BTW_WEATHER_VOLUME_POLICY53_H
#define BTW_WEATHER_VOLUME_POLICY53_H
/* Portable production policy, shared by the native bridge and real OSG tests.
 * IDs are the official Morrowind/TES3MP WeatherType order. Colour, wind,
 * transition time, eye and solar direction are native inputs, never a clock
 * or a guessed sky texture name. Distances use Morrowind world units. */
#define BTW_VOLUME_UNIFORMS53 11u
typedef struct {
    int current,next,storm,underwater;
    float blend,textureBlend,wind,cloudSpeed,timer;
    float stormDir[3],eye[3],sunDir[3],fog[4],ambient[4],sun[4],rotation[4],cameraBasis[9];
} VolumeNative53;
typedef struct {float timer,travel[2];int valid;} VolumeMotion53;
typedef struct {
    float weather[4],shape[4],wind[4],eye[4],sun[4],sunColour[4],ambient[4],fog[4],viewRight[4],viewUp[4],viewBack[4];
} VolumeUniforms53;
static const char *const volume_uniform_names53[BTW_VOLUME_UNIFORMS53]={
    "btwCloudWeather","btwCloudShape","btwCloudWind","btwCloudEye","btwCloudSun",
    "btwCloudSunColour","btwCloudAmbient","btwCloudFog","btwCloudViewRight","btwCloudViewUp","btwCloudViewBack"
};
/* coverage,density,base,thickness, extinction,detail,dust,precipitation */
static const float volume_weather_table53[10][8]={
    {0.32f,0.80f,6200.f,3300.f,0.90f,0.30f,0.00f,0.00f},
    {0.70f,1.10f,5500.f,4000.f,1.00f,0.34f,0.00f,0.00f},
    {0.48f,0.90f,4200.f,3000.f,1.05f,0.28f,0.00f,0.00f},
    {0.96f,1.35f,4300.f,4300.f,1.10f,0.25f,0.00f,0.00f},
    {0.99f,1.65f,3600.f,4600.f,1.20f,0.30f,0.00f,1.00f},
    {1.00f,2.10f,3300.f,5500.f,1.35f,0.38f,0.00f,1.00f},
    {0.98f,1.60f,2400.f,5200.f,1.15f,0.44f,1.00f,0.00f},
    {0.99f,1.80f,2300.f,5500.f,1.25f,0.42f,1.10f,0.00f},
    {0.87f,1.20f,4000.f,3900.f,1.00f,0.32f,0.00f,1.00f},
    {1.00f,1.80f,2600.f,5500.f,1.25f,0.42f,0.10f,1.00f}
};
static float volume_clamp53(float v,float lo,float hi){return v<lo?lo:(v>hi?hi:v);}
static float volume_inv_sqrt53(float x){
    /* No new CRT/Windows import; two Newton steps suffice for an advection
     * direction. Shader ray/light vectors are normalized again on the GPU. */
    union {float f;unsigned u;} n;n.f=x;n.u=0x5f3759dfu-(n.u>>1);
    n.f=n.f*(1.5f-0.5f*x*n.f*n.f);n.f=n.f*(1.5f-0.5f*x*n.f*n.f);return n.f;
}
static unsigned volume_native_secondary_mask53(float textureBlend){return textureBlend>0.f?~0u:0u;}
static unsigned volume_secondary_mask53(int volumeActive,unsigned nativeMask){return volumeActive?0u:nativeMask;}
static int volume_policy53(const VolumeNative53 *n,VolumeMotion53 *motion,VolumeUniforms53 *u){
    if(n->current<0||n->current>9||n->next< -1||n->next>9)return 0;
    int next=n->next<0?n->current:n->next;
    float t=n->next<0?0.f:volume_clamp53(n->blend,0.f,1.f);
    const float *a=volume_weather_table53[n->current],*b=volume_weather_table53[next];
    for(unsigned i=0;i<4u;++i){u->weather[i]=a[i]+(b[i]-a[i])*t;u->shape[i]=a[i+4u]+(b[i+4u]-a[i+4u])*t;}
    float dx=n->storm?n->stormDir[0]:0.f,dy=n->storm?n->stormDir[1]:1.f;
    float length2=dx*dx+dy*dy;
    if(!(length2>0.000001f&&length2<10000.f)){dx=0.f;dy=1.f;}
    else {float inv=volume_inv_sqrt53(length2);dx*=inv;dy*=inv;}
    if(!motion->valid){motion->timer=n->timer;motion->valid=1;}
    float delta=n->timer-motion->timer;motion->timer=n->timer;
    /* The native timer is an accumulated duration*cloudSpeed*.003, WITHOUT
     * wrapping. Reset/load can move backwards: rebase without teleporting. */
    if(delta>=0.f&&delta<=20.f){
        float distance=delta*12000.f*(0.8f+0.3f*volume_clamp53(n->wind,0.f,4.f));
        motion->travel[0]+=dx*distance;motion->travel[1]+=dy*distance;
    }
    u->wind[0]=motion->travel[0];u->wind[1]=motion->travel[1];u->wind[2]=dx;u->wind[3]=dy;
    for(unsigned i=0;i<3u;++i){u->eye[i]=n->eye[i];u->sun[i]=n->sunDir[i];u->sunColour[i]=volume_clamp53(n->sun[i],0.f,4.f);
        u->ambient[i]=volume_clamp53(n->ambient[i],0.f,4.f);u->fog[i]=volume_clamp53(n->fog[i],0.f,4.f);}
    u->eye[3]=n->timer;
    float daylight=u->sunColour[0];if(u->sunColour[1]>daylight)daylight=u->sunColour[1];if(u->sunColour[2]>daylight)daylight=u->sunColour[2];
    u->sun[3]=volume_clamp53(daylight,0.f,1.f);u->sunColour[3]=0.48f;
    float ha=n->current==2?0.50f:0.18f,hb=next==2?0.50f:0.18f;
    u->ambient[3]=ha+(hb-ha)*t;u->fog[3]=0.f;
    for(unsigned i=0;i<3u;++i){u->viewRight[i]=n->cameraBasis[i];u->viewUp[i]=n->cameraBasis[3u+i];u->viewBack[i]=n->cameraBasis[6u+i];}
    u->viewRight[3]=u->viewUp[3]=u->viewBack[3]=0.f;
    return 1;
}
#endif
