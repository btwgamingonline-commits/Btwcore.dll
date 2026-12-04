/* Included by the production Weather scene fixture. Native
 * Drawables/StateSets are intentionally shared to detect accidental writes. */
typedef struct Obj64 Obj64;
typedef struct {Obj64*owner;void *program,*texture[2],*uniform[3];unsigned uniforms;} State64;
struct Obj64{unsigned char bytes[0x158];int refs,dead,kind;unsigned count,mask;Obj64*child[4];State64 state;float value[4];const char*name;};
static Obj64 *all64[4096],*early64,*cloud64,*shared64,*nativeProgram64,*nativeTexture64;
static unsigned objects64,loads64,carriers64,settings64,releases64,dirty64,uniformWrites129,maskWrites129;static int water64,badCarrier64,settingMode64;
static void *groups64[64],*leaves64[64];static float nativeUV64[8]={0,0,1,0,1,1,0,1},nativeAlpha64[3]={1,.25098f,0};
static int ref64(const void*p){Obj64*o=(Obj64*)p;check(o&&!o->dead);return ++o->refs;}
static int unref64(const void*p){Obj64*o=(Obj64*)p;check(o&&!o->dead&&o->refs>0);if(--o->refs)return o->refs;o->dead=1;
 for(unsigned i=0;i<o->count;i++)unref64(o->child[i]);if(o->state.program)unref64(o->state.program);
 for(unsigned i=0;i<2;i++)if(o->state.texture[i])unref64(o->state.texture[i]);
 for(unsigned i=0;i<o->state.uniforms;i++)unref64(o->state.uniform[i]);return 0;}
static void*new64(size_t size){(void)size;check(objects64<4096);Obj64*o=malloc(sizeof(*o));memset(o,0,sizeof(*o));*(void***)o=groups64;o->kind=1;o->state.owner=o;o->name="native sky instance";all64[objects64++]=o;return o;}
static void*ctor64(void*p){((double*)((char*)p+0x108))[3]=1.;return p;}
static void name64(void*p,const char*n){((Obj64*)p)->name=n;}
static const NativeString*getname64(const void*p){static NativeString n;n=flock_string55(((const Obj64*)p)->name);return &n;}
static void variance64(void*p,int n){(void)p;(void)n;}
static unsigned char add64(void*p,void*c){Obj64*o=p;check(o->kind==1&&o->count<4);o->child[o->count++]=c;ref64(c);return 1;}
static unsigned char remove64(void*p,void*c){Obj64*o=p;for(unsigned i=0;i<o->count;i++)if(o->child[i]==c){o->child[i]=o->child[--o->count];unref64(c);return 1;}return 0;}
static void*group64(void*p){check(((Obj64*)p)->kind==1);return p;}
static void*leaf64(void*p){(void)p;return 0;}
static unsigned count64(const void*p){check(((const Obj64*)p)->kind==1);return ((const Obj64*)p)->count;}
static void*child64(void*p,unsigned i){check(i<((Obj64*)p)->count);return ((Obj64*)p)->child[i];}
static void*state64(void*p){return &((Obj64*)p)->state;}
static void attr64(void*s,void*a,unsigned m){State64*t=s;check(t->owner!=shared64&&m==7);if(t->program)unref64(t->program);t->program=a;ref64(a);}
static void uniform64(void*s,void*u,unsigned m){State64*t=s;check(t->owner!=shared64&&m==7&&t->uniforms<3);t->uniform[t->uniforms++]=u;ref64(u);}
static void*uniformCtor64(void*p,const char*n,const float*v){check(strstr(n,"btwSky")==n);((Obj64*)p)->kind=2;memcpy(((Obj64*)p)->value,v,16);return p;}
static unsigned char value64(void*p,const float*v){uniformWrites129++;memcpy(((Obj64*)p)->value,v,16);return 1;}
static void mode64(void*s,unsigned a,unsigned b){(void)a;(void)b;check(((State64*)s)->owner!=shared64);}
static void bin64(void*s,int n,const NativeString*b,int m){check(((State64*)s)->owner!=shared64&&n==0&&b->size==9&&m==1);}
static void mask64(void*p,unsigned m){maskWrites129++;check(p!=shared64);((Obj64*)p)->mask=m;}
static void dirtybound64(void*p){check(p!=shared64);dirty64++;}
static unsigned char underwater64(void*p,const float*e){(void)p;(void)e;return water64;}
static void*parent64(void*p,unsigned i){check(p==cloud64&&i==0);return early64;}
static void*getTexture64(void*s,unsigned u,int t){check(u==0&&t==0);return ((State64*)s)->texture[u];}
static void setTexture64(void*s,unsigned u,void*t,unsigned m){State64*q=s;check(q->owner!=shared64&&u<2&&m==7);if(q->texture[u])unref64(q->texture[u]);q->texture[u]=t;ref64(t);}
static const char modelPath64[]="meshes/custom_author_sky_clouds.nif";
static NativeString*setting64(NativeString*out,const NativeString*s,const NativeString*c){
 check(s->capacity==15&&s->size==9&&!memcmp(s,"skyclouds",9));check(c->capacity==15&&c->size==6&&!memcmp(c,"Models",6));settings64++;
 if(settingMode64==1){*out=flock_string55("a.nif");return out;}
 out->size=sizeof(modelPath64)-1;out->capacity=out->size;char*p=malloc(out->size+1);memcpy(p,modelPath64,out->size+1);out->ptr=p;
 if(settingMode64==2)out->size=0;return out;}
static void release64(NativeString*s,const char*p,size_t n){check(p==s->ptr&&n==s->capacity&&n>15);releases64++;free((void*)p);}
static void*instance64(void*scene,void**out,const NativeString*n,void*parent){(void)scene;check(n->capacity>15);loads64++;
 Obj64*model=new64(0),*geode=new64(0);add64(parent,model);add64(model,geode);
 if(!strcmp(n->ptr,modelPath64)){check(parent!=early64);add64(geode,shared64);}
 else{check(strstr(n->ptr,"meshes\\btw\\weather\\watch_skies\\")==n->ptr);carriers64++;check(!strcmp(((Obj64*)parent)->name,"BTW64 off-scene DDS carrier"));
  for(unsigned i=0;i<early64->count;i++)check(early64->child[i]!=parent);
  Obj64*leaf=new64(0),*texture=new64(0);leaf->kind=3;*(void***)leaf=leaves64;leaf->state.texture[0]=texture;ref64(texture);if(badCarrier64)leaf->name="marker_error";add64(geode,leaf);}
 *out=model;ref64(model);return out;}
int main(void){
 groups64[41]=(void*)group64;leaves64[41]=(void*)leaf64;
 gNew=new64;gFlockPatCtor55=ctor64;gSetName=name64;gDataVariance53=variance64;gFlockAdd55=add64;gFlockRemove55=remove64;
 gGetOrCreateState=state64;gGetState=state64;gSetAttr=attr64;gAddUniform=uniform64;gUniformCtorVec453=uniformCtor64;gUniformSetVec453=value64;
 gFlockMode55=mode64;gFlockBin55=bin64;gSetNodeMask53=mask64;gFlockDirtyBound55=dirtybound64;gFlockWater55=underwater64;gGroupAsGroup=group64;gNumChildren=count64;gChild=child64;
 gRef=ref64;gUnref=unref64;gVapourName60=getname64;gFlockInstance55=instance64;gSkySetting64=setting64;gSkyStringRelease64=release64;gSkyTexture64=getTexture64;gSkySetTexture64=setTexture64;gSkyParent64=parent64;
 gLogEnabled=0;gWatchSkies61=1;gNativeRequested=0;gConfig.profile=0;gSkyProgram63=new64(0);ref64(gSkyProgram63);
 early64=new64(0);ref64(early64);cloud64=new64(0);ctor64(cloud64);ref64(cloud64);shared64=new64(0);ref64(shared64);shared64->kind=3;*(void***)shared64=leaves64;
 nativeProgram64=new64(0);nativeTexture64=new64(0);shared64->state.program=nativeProgram64;ref64(nativeProgram64);shared64->state.texture[0]=nativeTexture64;ref64(nativeTexture64);
 memset(sky53,0,sizeof(sky53));memset(render53,0,sizeof(render53));*(void**)sky53=early64;*(void**)(sky53+0x10)=early64;*(void**)(sky53+0x38)=cloud64;sky53[0x1d0]=1;
 float uv[8],alpha[3];memcpy(uv,nativeUV64,sizeof(uv));memcpy(alpha,nativeAlpha64,sizeof(alpha));State64 originalState=shared64->state;
 VolumeNative53 n={0};n.next=-1;n.timer=1.25f;n.wind=1;n.sun[0]=n.sun[1]=n.sun[2]=.8f;
 sky_after_weather63(sky53,&n);check(gSky63[0].root&&early64->count==1&&loads64==2&&carriers64==1&&settings64==1&&releases64==1);
 check(((Obj64*)gSky63[0].root)->mask==~0u);check(((Obj64*)gSky63[0].motion)->value[0]==0&&((Obj64*)gSky63[0].motion)->value[1]==-1.25f);
 n.next=5;n.blend=.8f;n.textureBlend=.25f;sky_after_weather63(sky53,&n);check(early64->count==2);
 check(((Obj64*)gSky63[0].tint)->value[3]==.75f&&((Obj64*)gSky63[1].tint)->value[3]==.25f);void*promote=gSky63[1].root;
 double q[4]={.1,.2,.3,.92736184955};memcpy(cloud64->bytes+0x108,q,32);n.timer=8.75f;n.wind=4;n.cloudSpeed=10;n.storm=1;
 sky_after_camera63(sky53,&n);check(!memcmp((char*)gSky63[0].root+0x108,q,32)&&dirty64==2);check(((Obj64*)gSky63[0].motion)->value[0]==0&&((Obj64*)gSky63[0].motion)->value[1]==-8.75f);
 unsigned loaded=loads64;for(unsigned i=0;i<1000;i++){n.timer+=.001f;sky_after_weather63(sky53,&n);sky_after_camera63(sky53,&n);}check(loads64==loaded&&settings64==1&&early64->count==2);
 unsigned uniformStart129=uniformWrites129,maskStart129=maskWrites129;float t=n.timer;for(unsigned i=0;i<100;i++)sky_after_camera63(sky53,&n);check(uniformWrites129==uniformStart129&&maskWrites129==maskStart129);check(n.timer==t&&((Obj64*)gSky63[0].motion)->value[1]==-t&&loads64==loaded);
 n.timer=0;sky_after_camera63(sky53,&n);check(((Obj64*)gSky63[0].motion)->value[1]==0);n.timer=1000000.f;sky_after_camera63(sky53,&n);check(((Obj64*)gSky63[0].motion)->value[1]==-1000000.f);
 n.textureBlend=0;sky_after_camera63(sky53,&n);check(!((Obj64*)gSky63[1].root)->mask);n.textureBlend=1;sky_after_camera63(sky53,&n);check(!((Obj64*)gSky63[0].root)->mask);n.textureBlend=.25f;
 sky_suspend63();check(!((Obj64*)gSky63[0].root)->mask);sky_after_weather63(sky53,&n);check(((Obj64*)gSky63[0].root)->mask==~0u);
 n.current=5;n.next=-1;sky_after_weather63(sky53,&n);check(gSky63[0].root==promote&&loads64==loaded&&early64->count==1);
 for(int w=0;w<100;w++){n.current=w%10;sky_after_weather63(sky53,&n);check(early64->count==1&&gSky63[0].weather==w%10);unsigned live=0;for(unsigned j=0;j<objects64;j++)live+=!all64[j]->dead;check(live<=14);}
 sky53[0x1d0]=0;sky_after_camera63(sky53,&n);check(!((Obj64*)gSky63[0].root)->mask);sky53[0x1d0]=1;*(void**)(render53+0x98)=early64;water64=1;n.underwater=weather_underwater207(render53,n.eye);
 sky_after_camera63(sky53,&n);check(!((Obj64*)gSky63[0].root)->mask);
 int was=n.current;n.current=0;loaded=loads64;uniformStart129=uniformWrites129;maskStart129=maskWrites129;
 for(unsigned i=0;i<100u;i++){n.timer+=.1f;sky_after_weather63(sky53,&n);sky_after_camera63(sky53,&n);}
 check(loads64==loaded&&uniformWrites129==uniformStart129&&maskWrites129==maskStart129&&early64->count==1);
 water64=0;n.underwater=weather_underwater207(render53,n.eye);sky_after_camera63(sky53,&n);
 check(!((Obj64*)gSky63[0].root)->mask); /* A previous weather type stays hidden. */
 n.current=was;sky_after_camera63(sky53,&n);check(((Obj64*)gSky63[0].root)->mask==~0u);
 check(!memcmp(uv,nativeUV64,sizeof(uv))&&!memcmp(alpha,nativeAlpha64,sizeof(alpha))&&!memcmp(&originalState,&shared64->state,sizeof(originalState)));
 sky_clear63(0);n.current=0;badCarrier64=1;sky_after_weather63(sky53,&n);check(!gSky63[0].root&&early64->count==0&&shared64->refs==1);badCarrier64=0;
 settingMode64=1;gSkyModel64[0]=0;unsigned freed=releases64;check(sky_model64()&&!strcmp(gSkyModel64,"a.nif")&&releases64==freed);
 settingMode64=2;gSkyModel64[0]=0;check(!sky_model64()&&releases64==freed+1);settingMode64=0;
 gSkyRetry63[0]=0;sky_after_weather63(sky53,&n);check(early64->count==1&&early64->refs==2);
 gVolumeSkyOwner53=sky53;retire_sky_scene129();check(early64->count==0&&early64->refs==1&&!gVolumeSkyOwner53);
 sky_after_weather63(sky53,&n);check(early64->count==1);
 gNativeRequested=1;sky_after_camera63(sky53,&n);check(early64->count==0&&!gSky63[0].root&&!gSky63[1].root&&!gSkyProgram63);check(shared64->refs==1);
 gNativeRequested=0;gVapourEnabled58=1;gWatchSkies61=0;
 Obj64 *vapour=new64(0),*tint=new64(0);ref64(vapour);ref64(tint);
 add64(early64,vapour);ref64(early64);
 gVapour58[0].root=vapour;gVapour58[0].parent=early64;gVapour58[0].uniform=tint;
 gVapour58[0].sky=sky53;gVapour58[0].weather=n.current;
 vapour_after_weather58(sky53,&n);check(vapour->mask==~0u&&gVolumeMotion53.valid);
 float windTimer=gVolumeMotion53.timer;n.underwater=1;n.current=5;
 vapour_after_camera58(sky53,&n);check(!vapour->mask);
 uniformStart129=uniformWrites129;maskStart129=maskWrites129;loaded=loads64;
 for(unsigned i=0;i<100u;i++){n.timer+=.25f;vapour_after_weather58(sky53,&n);vapour_after_camera58(sky53,&n);}
 check(loads64==loaded&&uniformWrites129==uniformStart129&&maskWrites129==maskStart129&&gVolumeMotion53.timer==windTimer);
 gVolumeSkyOwner53=sky53;gVolumeResultOwner53=manager53+0x158u;
 reject_sky_frame207(sky53,gVolumeResultOwner53);
 check(early64->count==0&&early64->refs==1&&vapour->dead&&tint->dead&&!gVapour58[0].root&&!gVolumeResultOwner53);
 unref64(early64);unref64(cloud64);unref64(shared64);for(unsigned i=0;i<objects64;i++){check(all64[i]->refs==0&&all64[i]->dead);free(all64[i]);}
 printf("PASS SKY66 production: configured native mesh, read-only shared geometry/UV/alpha/state, off-scene DDS ownership; exact timer UV, live storm quaternion,textureBlend,all10 weathers,100 swaps bounded,1000 frames no reload,pause/zero/extreme timer,interior/water/error/SSO/native rollback,all refs zero; UBSan.\n");return 0;
}
