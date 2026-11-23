#ifndef BTW_BOSS_VISUAL83_H
#define BTW_BOSS_VISUAL83_H
/* Native spellcast remains the event/timing track. The visible track uses one
 * authored arm alias; its keys are not a second native cast. */
static int boss_cleanup83(void*anim,const SfPtr*a){
 if(!anim||!BTWBoss_Level83(a))return 0;NativeString native=borrowed("spellcast");
 if(!BTWCombat_ActorAlive(a)||!BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*,float*,float*),0x4d590u)(anim,&native,0,0)){
  for(unsigned h=0;h<2;h++){NativeString g=borrowed(h?"cbcastleft":"cbcastright");BOSS83_NATIVE(void(*)(void*,const NativeString*),0x4d3f0u)(anim,&g);}
 }return 1;
}
static int boss_anim83(void*anim,const NativeString*group,const void*priority,int mask,unsigned char disable,float speed,const NativeString*start,const NativeString*stop,float point,size_t loops,unsigned char fallback){
 const char*g=sf_native_string_data(group);if(!g||strcmp(g,"spellcast")||!readable(anim,0xf8))return 0;
 const SfPtr*a=(const SfPtr*)((char*)anim+0xe0);if(!BTWBoss_Level83(a))return 0;
 int h=BTWBoss_Hand83(a);NativeString alias=borrowed(h==2?"cbcastleft":"cbcastright");
 if(!BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*),0x4eb10u)(anim,&alias))return 0;
 sfAnimPlayOriginal(anim,group,priority,0,disable,speed,start,stop,point,loops,fallback);
 int p[4]={1,7,h==2?8:0,h==1?8:0};
 sfAnimPlayOriginal(anim,&alias,p,h==2?6:10,disable,speed,start,stop,point,loops,fallback);(void)mask;return 1;
}
/* Only four exact callers are redirected. Animation::getNode/addEffect
 * entries stay ORIGINAL for the existing throw, Forge and reanimation ABI
 * checks. World::getActorHeadTransform supplies the native world matrix. */
static void*bossEmitterAnim83;static int bossEmitterHand83;
void*BTWBoss_Node83(void*anim,const void*ptr){
 const NativeString*name=ptr;const char*n=sf_native_string_data(name);
 if(bossEmitterAnim83==anim&&bossEmitterHand83&&n&&(!strcmp(n,"Head")||!strcmp(n,"Bip01 Head"))){
  NativeString hand=borrowed(bossEmitterHand83==2?"Bip01 L Hand":"Bip01 R Hand");
  return BOSS83_NATIVE(void*(*)(void*,const NativeString*),0x4de30u)(anim,&hand);
 }
 if(n&&readable(anim,0xf8)&&(!strcmp(n,"Bip01 R Hand")||!strcmp(n,"Bip01 L Hand"))){
  const SfPtr*a=(const SfPtr*)((char*)anim+0xe0);
  if(BTWBoss_Level83(a)&&strcmp(n,BTWBoss_Hand83(a)==2?"Bip01 L Hand":"Bip01 R Hand"))return 0;
 }
 return BOSS83_NATIVE(void*(*)(void*,const NativeString*),0x4de30u)(anim,name);
}
static int boss_magic83(void*mgr,const NativeString*spell,const void*ptr,const float*fallback){
 int level=BTWBoss_Level83(ptr);if(!level)return 0;
 const SfPtr*a=ptr;int authority=BOSS83_NATIVE(void*(*)(const SfPtr*),0x40fb20u)(a)!=0;
 unsigned count=boss_volley83(level),steps=boss_tier3_83(level);int speed=100+20*level;
 void*old=bossEmitterAnim83;int oldHand=bossEmitterHand83;void*w=current_world();
 bossEmitterAnim83=w?BOSS83_NATIVE(void*(*)(void*,const SfPtr*),0x268030u)(w,a):0;bossEmitterHand83=BTWBoss_Hand83(a);
 float handPosition[3];int haveHand=0;
 if(authority&&bossEmitterAnim83){NativeString hand=borrowed(bossEmitterHand83==2?"Bip01 L Hand":"Bip01 R Hand");
  if(BOSS83_NATIVE(void*(*)(void*,const NativeString*),0x4de30u)(bossEmitterAnim83,&hand)){
   float matrix[16] __attribute__((aligned(16)));BOSS83_NATIVE(void*(*)(void*,float*,const SfPtr*),0x267ab0u)(w,matrix,a);
   haveHand=1;for(unsigned j=0;j<3;j++){handPosition[j]=matrix[12+j];if(!(handPosition[j]>-1.e20f&&handPosition[j]<1.e20f))haveHand=0;}
  }
 }
 const char*id=sf_native_string_data(spell);int instant=id&&sf_lightning_spell(id);
 for(unsigned i=0;i<count;i++){
  unsigned char*before=sf_last_magic_state(mgr);int previous=before?*(int*)(before+0x1c):-1;
  sfMagicDepth++;sfMagicOriginal(mgr,spell,ptr,fallback);sfMagicDepth--;
  unsigned char*state=sf_last_magic_state(mgr);if(!state||*(int*)(state+0x1c)==previous)continue;
  void*node=*(void**)state;if(!readable(node,0x128))continue;
  if(haveHand){void*physics=*(void**)((char*)mgr+0x18);void*projectile=BOSS83_NATIVE(void*(*)(void*,int),SF_GET_PROJECTILE_RVA)(physics,*(int*)(state+0x1c));
   if(projectile){BOSS83_NATIVE(void(*)(void*,const float*),SF_PROJECTILE_SETPOS_RVA)(projectile,handPosition);sf_set_node_position(node,handPosition);}
  }
  float forward[3],dir[3];sf_forward_from_node(node,forward);float angle=sf_spread_angle_deg((int)i,(int)count,level*4)*.01745329251994329577f;
  sf_rotate_xy(forward,sf_cos_poly(angle),sf_sin_poly(angle),dir);sf_set_node_direction(node,dir);sf_scale_last_magic_speed(mgr,speed);
  SfBoltMeta*m=sf_meta_register(*(int*)(state+0x1c),level>=5,steps,steps,steps,speed,"",0,0,authority);
  if(m&&instant){m->instantShock=1;float actual[3];sf_lightning_resolve(mgr,state,0,actual);}
 }
 if(haveHand){SfCastLayout*cast=BOSS83_NATIVE(void*(*)(const SfPtr*),0x40fb20u)(a);if(readable(cast,sizeof(*cast)))for(unsigned j=0;j<3;j++)cast->projectileOrigin[j]=handPosition[j];}
 bossEmitterAnim83=old;bossEmitterHand83=oldHand;if(instant)sf_process_hits_hook(mgr);return 1;
}
#endif
