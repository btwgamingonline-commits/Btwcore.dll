#ifndef BTW_NETSYNC_REMOTE_MOVEMENT53_H
#define BTW_NETSYNC_REMOTE_MOVEMENT53_H
/* RC53: observe the actual PlayerList -> DedicatedPlayer::update boundary;
 * apply presentation ONLY at RenderingManager's two native scene setters.
 * DedicatedPlayer::move, packet fields, RefData, Movement and physics retain
 * their original inputs, duration, return path and authoritative behaviour.
 * No C++ object/node is retained for later dereference. The index holds only
 * indices into our fixed scalar state array, and opaque identity values. */
static unsigned remote_render_hash(const void *ref,const void *cell){
 return (unsigned)(((uintptr_t)ref>>4)^((uintptr_t)cell>>5))&255u;
}
static void remote_render_register(PlayerSmoothState *s){
 unsigned h=remote_render_hash(s->actorIdentity,s->cellIdentity),value=(unsigned)(s-gStates)+1u;
 for(unsigned k=0;k<8;k++){
  unsigned *entry=&gRemoteRenderIndex[(h+k)&255u],n=*entry;
  if(n==value||!n||!gStates[n-1].renderReady){*entry=value;return;}
 }
 /* Eight crowded buckets are exceptional; lookup then uses the bounded
    scalar-array fallback. No actor disappears because of a hash collision. */
 gRemoteRenderIndex[h]=value;
}
static int remote_render_matches(PlayerSmoothState *s,const NetSyncPtr *ptr){
 if(!s->renderReady||s->actorIdentity!=ptr->ref||s->cellIdentity!=ptr->cell||
    s->containerIdentity!=ptr->container)return 0;
 /* Untracked NPCs, meshes and items also reach these shared setters.
    Only sample the clock for a matching remote player. */
 ULONGLONG now=GetTickCount64();
 if(now<s->frameMs||now-s->frameMs>250u)return 0;
 /* This is the LIVE native setter argument, not s->actorIdentity. Replacing
    the render node invalidates presentation even if a Ptr address is reused. */
 return *(void**)((char*)ptr->ref+0x188u)==s->renderNodeIdentity;
}
static PlayerSmoothState *remote_render_state(const NetSyncPtr *ptr){
 if(!gInstalled||!gEnabled||GetCurrentThreadId()!=gGameplayThread||
    !ptr||!ptr->ref)return 0;
 /* Arguments are live native renderer arguments, which the original setter
    immediately dereferences too. Do not add a VirtualQuery syscall for every
    unrelated moving NPC/object merely because this ENTRY is shared. */
 unsigned h=remote_render_hash(ptr->ref,ptr->cell);
 for(unsigned k=0;k<8;k++){
  unsigned n=gRemoteRenderIndex[(h+k)&255u];if(!n)return 0;
  if(remote_render_matches(&gStates[n-1],ptr))return &gStates[n-1];
 }
 for(unsigned k=0;k<MAX_TRACKED;k++)if(remote_render_matches(&gStates[k],ptr))return &gStates[k];
 return 0;
}
static void netsync_update_hook(void *player,float dt){
 DedicatedMoveFn original=gUpdateOriginal;if(!original||!player)return;
 if(!gInstalled||!gEnabled){original(player,dt);return;}
 DWORD tid=GetCurrentThreadId();
 if(gGameplayThread&&gGameplayThread!=tid){gStatus|=STATUS_FAILSAFE;original(player,dt);return;}
 if(!readable((char*)player+POSITION_OFF,2*sizeof(PositionABI))||
    !readable((char*)player+REFERENCE_OFF,4*sizeof(void*))){original(player,dt);return;}
 const NetSyncPtr *ptr=(const NetSyncPtr*)((char*)player+REFERENCE_OFF+8);
 void *reference=*(void**)((char*)player+REFERENCE_OFF);
 ULONGLONG now=GetTickCount64();PlayerSmoothState *s=state_for(player,now);
 if(!f_sane(dt)||dt<=0.f||!reference||!ptr->ref||
    !readable(ptr->ref,0x190u)||!*(void**)((char*)ptr->ref+8)){
  s->renderReady=0;original(player,dt);return;
 }
 void *node=*(void**)((char*)ptr->ref+0x188u);
 PositionABI raw=*(const PositionABI*)((char*)player+POSITION_OFF);
 PositionABI dir=*(const PositionABI*)((char*)player+DIRECTION_OFF);
 for(int i=0;i<3;i++)if(!f_sane(raw.pos[i])||!f_sane(raw.rot[i])||!f_sane(dir.pos[i])||!f_sane(dir.rot[i])){
  s->renderReady=0;original(player,dt);return;
 }
 if(!gGameplayThread)gGameplayThread=tid;
 if(!s->renderReady||s->referenceIdentity!=reference||s->actorIdentity!=ptr->ref||
    s->cellIdentity!=ptr->cell||s->containerIdentity!=ptr->container||
    s->renderNodeIdentity!=node||now<s->frameMs||now-s->frameMs>250u||dt>.25f){
  hard_reset(s,&raw,&dir,now);gStats.hardResets++;
  s->referenceIdentity=reference;s->actorIdentity=ptr->ref;s->cellIdentity=ptr->cell;
  s->containerIdentity=ptr->container;s->renderNodeIdentity=node;
 }
 if(snapshot_changed(s,&raw,&dir))observe_snapshot(s,&raw,&dir,now);
 s->frameMs=now;s->frameDt=dt;s->rotationAdvanced=0;s->renderReady=node!=0;
 if(dt<=.25f)present_frame(s,dt,now);
 else s->rotationReady=0;
 remote_render_register(s);
 /* Critical: no substitute dt, no packet writes (even temporarily), and no
    forced call to move when the host deliberately skips it below 10 FPS. */
 original(player,dt);
}
static void netsync_render_move_hook(void *renderer,const NetSyncPtr *ptr,const NetSyncVec *position){
 NetSyncRenderMoveFn original=gRenderMoveOriginal;if(!original)return;
 PlayerSmoothState *s=remote_render_state(ptr);
 if(!s||!position){original(renderer,ptr,position);return;}
 float d[3];for(unsigned i=0;i<3;i++){
  if(!f_sane(position->value[i])){original(renderer,ptr,position);return;}
  d[i]=position->value[i]-s->presentedPos[i];
 }
 /* Refuse a stale presentation across a native correction/collision/cell
    discontinuity. This never changes the authoritative correction itself. */
 if(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]>(float)cfgTeleportDistance*(float)cfgTeleportDistance){
  s->renderReady=0;original(renderer,ptr,position);return;
 }
 NetSyncVec shown;for(unsigned i=0;i<3;i++)shown.value[i]=s->presentedPos[i];
 gStatus|=STATUS_ACTIVE;original(renderer,ptr,&shown);
}
static void netsync_render_rotate_hook(void *renderer,const NetSyncPtr *ptr,const double *quaternion){
 NetSyncRenderRotateFn original=gRenderRotateOriginal;if(!original)return;
 PlayerSmoothState *s=remote_render_state(ptr);
 if(!s||!quaternion){original(renderer,ptr,quaternion);return;}
 double target[4],norm=0.;
 for(unsigned i=0;i<4;i++){
  double q=quaternion[i];if(!(q==q&&q>-10000000.&&q<10000000.)){original(renderer,ptr,quaternion);return;}
  target[i]=q;norm+=q*q;
 }
 if(norm<1e-12||norm>1e12){original(renderer,ptr,quaternion);return;}
 norm=__builtin_sqrt(norm);for(unsigned i=0;i<4;i++)target[i]/=norm;
 if(!s->rotationReady){memcpy(s->displayQuaternion,target,sizeof(target));s->rotationReady=1;}
 else if(!s->rotationAdvanced){
  double dot=0.;for(unsigned i=0;i<4;i++)dot+=target[i]*s->displayQuaternion[i];
  if(dot<0.)for(unsigned i=0;i<4;i++)target[i]=-target[i];
  /* Shortest-arc normalized interpolation. Exponential time response keeps
     the presentation independent of renderer setter call count and FPS. */
  double alpha=1.-__builtin_exp(-(double)s->frameDt*1000./(double)cfgRotationCatchupMs);
  norm=0.;for(unsigned i=0;i<4;i++){s->displayQuaternion[i]+=(target[i]-s->displayQuaternion[i])*alpha;norm+=s->displayQuaternion[i]*s->displayQuaternion[i];}
  norm=__builtin_sqrt(norm);for(unsigned i=0;i<4;i++)s->displayQuaternion[i]/=norm;
 }
 s->rotationAdvanced=1;gStatus|=STATUS_ACTIVE;
 original(renderer,ptr,s->displayQuaternion);
}
#endif
