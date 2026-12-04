#ifndef BTW_PALMFX_NETWORK22_H
#define BTW_PALMFX_NETWORK22_H
/* Cosmetic descriptor in the EXISTING SFC7 PlayerCast envelope. No packet ID,
   target, damage or skill state is added. Every client should run RC12.22;
   older receivers cannot interpret the palette descriptor. Included after
   sf_destroy_cast_copy; the runtime definitions follow combat_spell_bridge.h. */
#define PALM22_REMOTE_CAP 128
#define PALM22_HEARTBEAT_MS 1500u
#define PALM22_EXPIRE_MS 8000u
static int palm22_local_snapshot(SfPtr *actor,int out[2],int *drawn);
static void palm22_anim_before_play(void *anim,const char *group,const char *start);
static int palm22_install(void);
typedef struct { SfPtr actor; ULONGLONG stamp; unsigned char used,right,left; } Palm22Remote;
static Palm22Remote palm22Remotes[PALM22_REMOTE_CAP];
static void *palm22NetWorld;
static SfPtr palm22SentActor;
static int palm22SentRight=-1,palm22SentLeft=-1,palm22SentDrawn=-1;
static ULONGLONG palm22SentAt;
static int palm22_ptr_equal(const SfPtr *a,const SfPtr *b){
 return a&&b&&a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;
}
static void palm22_net_reset(void){
 memset(palm22Remotes,0,sizeof(palm22Remotes));memset(&palm22SentActor,0,sizeof(palm22SentActor));
 palm22SentRight=palm22SentLeft=palm22SentDrawn=-1;palm22SentAt=0;
}
static int palm22_net_scope(void){
 void *world=current_world();
 if(world!=palm22NetWorld){palm22_net_reset();palm22NetWorld=world;}
 if(!sfNetReplication){palm22_net_reset();return 0;}
 return world!=0;
}
/* Consume the palette prefix even when malformed. Never reinterpret it as a
   spell ID. Cast hand descriptors are handled by cast_hand_sync.h before this
   palette path is reached. */
static int palm22_net_receive(const SfCastLayout *cast,const void *caster){
 const char *s=cast?sf_native_string_data(&cast->spellId):0;
 if(!s||s[0]!='@'||s[1]!='P'||s[2]!='2'||s[3]!='2'||s[4]!=':')return 0;
 if(!palm22_net_scope()||!caster||!readable(caster,sizeof(SfPtr)))return 1;
 const SfPtr *actor=(const SfPtr*)caster;
 if(!actor->mRef||cast->type!=0||cast->hasProjectile||cast->pressed||cast->success||!cast->instant)return 1;
 if(strlen(s)!=10||s[6]!=':'||s[8]!=':'||s[5]<'0'||s[5]>'4'||s[7]<'0'||s[7]>'4'||s[9]<'0'||s[9]>'1')return 1;
 int right=s[5]-'0',left=s[7]-'0',drawn=s[9]-'0';
 if(!drawn&&(right||left))return 1;
 ULONGLONG now=GetTickCount64();Palm22Remote *slot=0,*oldest=&palm22Remotes[0];
 for(int i=0;i<PALM22_REMOTE_CAP;i++){
  Palm22Remote *p=&palm22Remotes[i];
  if(p->used&&palm22_ptr_equal(&p->actor,actor)){slot=p;break;}
  if(!p->used&&!slot)slot=p;if(p->stamp<oldest->stamp)oldest=p;
 }
 if(!slot)slot=oldest;
 slot->actor=*actor;slot->used=1;slot->stamp=now;slot->right=(unsigned char)right;slot->left=(unsigned char)left;
 return 1;
}
static int palm22_remote_elements(const SfPtr *actor,int out[2]){
 if(!out)return 0;out[0]=out[1]=0;
 if(!actor||!actor->mRef||!palm22_net_scope())return 0;
 ULONGLONG now=GetTickCount64();
 for(int i=0;i<PALM22_REMOTE_CAP;i++){
  Palm22Remote *p=&palm22Remotes[i];if(!p->used)continue;
  if(now-p->stamp>PALM22_EXPIRE_MS){p->used=0;continue;}
  if(palm22_ptr_equal(&p->actor,actor)){out[0]=p->right;out[1]=p->left;return 1;}
 }
 return 0;
}
/* Snapshot/send/restore is synchronous on the existing gameplay service.
   A pending native cast is never overwritten, flushed or marked as sent here. */
static void palm22_net_tick(void){
 if(!palm22_net_scope())return;
 SfPtr actor={0};int elements[2]={0,0},drawn=0;
 if(!palm22_local_snapshot(&actor,elements,&drawn)||!actor.mRef)return;
 if(elements[0]<0||elements[0]>4||elements[1]<0||elements[1]>4||(drawn!=0&&drawn!=1))return;
 if(!drawn)elements[0]=elements[1]=0;
 ULONGLONG now=GetTickCount64();
 int changed=!palm22_ptr_equal(&actor,&palm22SentActor)||elements[0]!=palm22SentRight||elements[1]!=palm22SentLeft||drawn!=palm22SentDrawn;
 if(!changed&&now-palm22SentAt<PALM22_HEARTBEAT_MS)return;
 void *lp=sf_local_player();if(!lp)return;
 SfCastLayout *cast=(SfCastLayout*)((char*)lp+SF_LOCAL_CAST_OFFSET);
 if(!readable(cast,sizeof(*cast))||cast->shouldSend)return;
 char text[16];_snprintf(text,sizeof(text),"@P22:%d:%d:%d",elements[0],elements[1],drawn);
 SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 cast->target.isPlayer=0;cast->target.refNum=SF_TAG_CONFIG;cast->target.mpNum=sf_net_pack_adv(1,100,0,0,0,0,100);
 cast->type=0;cast->spellId=borrowed(text);cast->hasProjectile=0;cast->pressed=0;cast->success=0;cast->instant=1;cast->shouldSend=0;
 int ok=sf_send_cast_packet(lp);memcpy(cast,&saved,sizeof(saved));
 if(ok){palm22SentActor=actor;palm22SentRight=elements[0];palm22SentLeft=elements[1];palm22SentDrawn=drawn;palm22SentAt=now;}
}
#endif
