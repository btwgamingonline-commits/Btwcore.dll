#ifndef BTW_ENEMY_HUD181_H
#define BTW_ENEMY_HUD181_H
#include "enemy_health181.h"
#include "../party/party_health183.h"

enum { ENEMY_BADGES181=25, ENEMY_POOLS181=24 };
enum { ENEMY_MELEE181=1, ENEMY_SHIELD181=2, ENEMY_PAIR181=4, ENEMY_RANGED181=8 };
int BTWCombat_TierEquipment181(const void *);
typedef struct { unsigned char cls,slot,rank; } EnemyBadge181;
typedef struct {
 void *ref,*cell;
 int actorId;
 ULONGLONG stamp;
 EnemyPool181 health;
} EnemyTarget181;
static EnemyTarget181 enemyTargets181[ENEMY_POOLS181];
static struct {
 void *hud,*root,*bar,*crystal,*row,*world;
 void *player,*playerCell;
 void *icons[ENEMY_BADGES181],*ranks[ENEMY_BADGES181],*slots[ENEMY_BADGES181];
 EnemyBadge181 badges[ENEMY_BADGES181];
 int badgeCount,actorId,viewWidth,red,blue;
 ULONGLONG retryAt,badgeAt,sampleAt;
} enemyHud181;
static void (*enemyHealthOriginal181)(void *);

static void enemy_passive181(void *widget){
 if(!widget||!skillsProperty162)return;
 NativeString key=borrowed("NeedMouse"),value=borrowed("false");
 skillsProperty162(widget,&key,&value);
}
static void enemy_badge_add181(EnemyBadge181 *out,int *count,int cls,int slot,int rank){
 if(rank<1||*count>=ENEMY_BADGES181)return;
 out[(*count)++]=(EnemyBadge181){(unsigned char)cls,(unsigned char)slot,(unsigned char)rank};
}
static int enemy_tier_badges181(const SfPtr *actor,EnemyBadge181 *out){
 int rank=BTWBoss_Level83(actor),smith=BTWBoss_SmithLevel178(actor),count=0;
 if(!rank&&!smith)return 0;
 if(rank){
  enemy_badge_add181(out,&count,4,24,rank);
  enemy_badge_add181(out,&count,4,25,rank);
  enemy_badge_add181(out,&count,4,2,rank);
  enemy_badge_add181(out,&count,0,5,rank);
 }
 int equipment=BTWCombat_TierEquipment181(actor);
 if(rank&&(equipment&ENEMY_MELEE181))enemy_badge_add181(out,&count,4,23,rank);
 if(smith&&(equipment&ENEMY_MELEE181))enemy_badge_add181(out,&count,6,13,smith);
 if(rank&&(equipment&ENEMY_SHIELD181))enemy_badge_add181(out,&count,5,23,rank);
 if(rank&&(equipment&ENEMY_PAIR181))enemy_badge_add181(out,&count,7,21,5);
 if(smith)enemy_badge_add181(out,&count,8,smith>=9?13:smith>=5?11:8,smith);
 if(rank){
  void *spells=boss_spells83(actor);
  Boss83State pair={0};
  int weave=boss_pair83(spells,2,&pair);
  if(pair.pair[0][0]){
   enemy_badge_add181(out,&count,2,1,rank);
   enemy_badge_add181(out,&count,2,8,rank);
   enemy_badge_add181(out,&count,2,9,rank);
   unsigned steps=boss_tier3_83(rank);
   for(int slot=3;slot<=5;slot++)enemy_badge_add181(out,&count,2,slot,(int)steps);
   if(rank>=5)enemy_badge_add181(out,&count,2,7,5);
  }
  if(weave||boss_pair83(spells,1,&pair))enemy_badge_add181(out,&count,1,21,5);
  if(equipment&ENEMY_RANGED181){
   enemy_badge_add181(out,&count,7,9,rank);
   enemy_badge_add181(out,&count,7,8,rank);
   unsigned steps=boss_tier3_83(rank);
   for(int slot=3;slot<=5;slot++)enemy_badge_add181(out,&count,7,slot,(int)steps);
   if(rank>=5)enemy_badge_add181(out,&count,7,7,5);
   if(rank>=8)enemy_badge_add181(out,&count,7,6,rank);
  }
 }
 return count;
}
static void enemy_clear181(void){
 if(enemyHud181.row&&visible(enemyHud181.row))widget_visible(enemyHud181.row,0);
 if(enemyHud181.crystal&&visible(enemyHud181.crystal))widget_visible(enemyHud181.crystal,0);
 enemyHud181.actorId=-1;enemyHud181.badgeAt=0;enemyHud181.badgeCount=0;enemyHud181.sampleAt=0;
 enemyHud181.red=enemyHud181.blue=-1;
}
static int enemy_bind181(void *hud,void *root,void *bar,ULONGLONG now){
 if(enemyHud181.hud!=hud||enemyHud181.root!=root||enemyHud181.bar!=bar){
  enemyHud181.hud=hud;enemyHud181.root=root;enemyHud181.bar=bar;
  enemyHud181.row=enemyHud181.crystal=0;
  memset(enemyHud181.slots,0,sizeof(enemyHud181.slots));
  memset(enemyHud181.badges,0,sizeof(enemyHud181.badges));
  enemyHud181.retryAt=0;enemyHud181.viewWidth=0;
  enemy_clear181();
 }
 if(sf_hud_widget71(enemyHud181.row)&&sf_hud_widget71(enemyHud181.crystal)&&
    widget_parent(enemyHud181.row)==root&&widget_parent(enemyHud181.crystal)==root)return 1;
 if(now<enemyHud181.retryAt)return 0;
 enemyHud181.retryAt=now+1000;
 void *row=sf_hud_find(hud,"BTWEnemyBadges"),*crystal=sf_hud_find(hud,"BTWEnemyFortify");
 if(!sf_hud_widget71(row)||!sf_hud_widget71(crystal)||widget_parent(row)!=root||widget_parent(crystal)!=root)return 0;
 enemyHud181.row=row;enemyHud181.crystal=crystal;
 return 1;
}
static void enemy_badges181(const SfPtr *actor,int actorId,int vw,ULONGLONG now){
 if(enemyHud181.actorId!=actorId||now>=enemyHud181.badgeAt){
  EnemyBadge181 badges[ENEMY_BADGES181]={0};
  int n=enemy_tier_badges181(actor,badges);
  for(int i=0;i<ENEMY_BADGES181;i++){
   if(i>=n){
    if(enemyHud181.slots[i]&&visible(enemyHud181.slots[i]))widget_visible(enemyHud181.slots[i],0);
    enemyHud181.badges[i]=(EnemyBadge181){0};
    continue;
   }
   if(!enemyHud181.slots[i]){
    char name[32];
    _snprintf(name,sizeof(name),"BTWEnemyTier%u",(unsigned)i);
    void *slot=make(enemyHud181.row,"Widget","MW_Box",name,0,0,22,22);
    if(!slot)continue;
    enemyHud181.slots[i]=slot;enemy_passive181(slot);
    enemyHud181.icons[i]=make(slot,"ImageBox","ImageBox","",2,2,18,18);
    enemy_passive181(enemyHud181.icons[i]);
    void *background=make(slot,"Widget","BlackBG","",9,10,12,11);
    enemy_passive181(background);
    enemyHud181.ranks[i]=background?make(background,"TextBox","SandTextVCenter","",0,0,12,11):0;
    if(enemyHud181.ranks[i]){
     enemy_passive181(enemyHud181.ranks[i]);font_height(enemyHud181.ranks[i],9);text_align(enemyHud181.ranks[i],0);
    }
   }
   EnemyBadge181 prior=enemyHud181.badges[i],b=badges[i];
   if(prior.cls!=b.cls||prior.slot!=b.slot)
    image(enemyHud181.icons[i],b.cls?skillIconPath[b.cls-1][b.slot-1]:commonIconPath110[b.slot-1]);
   if(prior.rank!=b.rank&&enemyHud181.ranks[i]){
    char number[4];_snprintf(number,sizeof(number),"%u",(unsigned)b.rank);
    unsigned char u[256] __attribute__((aligned(16)))={0};
    ustring_ctor(u,number);text_caption(enemyHud181.ranks[i],u);ustring_dtor(u);
   }
   if(!visible(enemyHud181.slots[i]))widget_visible(enemyHud181.slots[i],1);
   enemyHud181.badges[i]=b;
  }
  enemyHud181.badgeCount=n;enemyHud181.badgeAt=now+500;
 }
 int n=enemyHud181.badgeCount;
 if(!n){if(visible(enemyHud181.row))widget_visible(enemyHud181.row,0);return;}
 int size=gui_cfg_clamp170((vw-24)/n-3,10,22),step=size+3;
 int shown=mini(n,(vw-24+3)/step);
 int rowWidth=shown*step-3;
 Rect row={(vw-rowWidth)/2,13,rowWidth,22};
 const Rect *current=get_coord((char*)enemyHud181.row+8);
 if(!current||!gui_cfg_equal170(*current,row)){
  rect_set(enemyHud181.row,row);
  for(int i=0;i<n;i++)if(enemyHud181.slots[i]){
   set_coord(enemyHud181.slots[i],i*step,0,size,22);
   if(enemyHud181.icons[i])set_coord(enemyHud181.icons[i],2,2,size-4,18);
  }
 }
 if(!visible(enemyHud181.row))widget_visible(enemyHud181.row,1);
}
static EnemyPool181 *enemy_pool181(const SfPtr *actor,int id,ULONGLONG now){
 EnemyTarget181 *old=enemyTargets181;
 for(int i=0;i<ENEMY_POOLS181;i++){
  EnemyTarget181 *p=enemyTargets181+i;
  if(p->actorId==id&&p->ref==actor->mRef&&p->cell==actor->mCell){
   p->stamp=now;return &p->health;
  }
  if(p->stamp<old->stamp)old=p;
 }
 *old=(EnemyTarget181){actor->mRef,actor->mCell,id,now,{0}};
 return &old->health;
}
static void enemy_apply181(void *hud,void *bar,int red){
 progress_range(bar,10000);progress_pos(bar,(size_t)red);
 /* Native HUD initializes this setting before calling the stock widget. */
 float fade=*(const float*)(host+0x98898cu),timer=*(const float*)((char*)hud+0x304);
 float alpha=fade>0.f?enemy_clamp181(timer/fade,1.f):1.f;
 if(visible(enemyHud181.crystal))widget_alpha(enemyHud181.crystal,alpha);
 if(visible(enemyHud181.row))widget_alpha(enemyHud181.row,alpha);
}
static int read_creature_health183(void *stats,EnemyHealth181 *out){
 static int verified;
 static const unsigned char getter[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18};
 if(!verified)verified=sig_at(0x369f00u,getter,sizeof(getter))?1:-1;
 if(verified<0||!readable(stats,0x148u))return 0;
 const float *health=(const float*)((char*)stats+0x64);
 float fortify=0.f;
 if(health[2]>0.f){
  struct {float modifier;int base;} effect={0};
  const int key[]={80,-1}; /* ESM::MagicEffect::FortifyHealth */
  ((void*(*)(void*,void*,const int*))(host+0x369f00u))((char*)stats+0x138,&effect,key);
  fortify=enemy_clamp181(effect.modifier+(float)effect.base,1.e8f);
 }
 *out=(EnemyHealth181){health[1],health[3],health[2],fortify};
 return enemy_sample_valid181(*out);
}

static struct{
 void *root,*frame,*bar,*crystal,*actor;
 ULONGLONG sampleAt,bindAt;
 EnemyPool181 pool;
 EnemyHealth181 sample;
 int active;
 Rect crystalRect;
} selfHealth183;

static void self_health_tick183(void){
 void *wm=manager(),*hud=wm?*(void**)((char*)wm+0xe8):0;
 void *root=readable(hud,0x18)&&*(void**)hud==host+0x7a9190u?*(void**)((char*)hud+8):0;
 if(!sf_hud_widget71(root)){memset(&selfHealth183,0,sizeof(selfHealth183));return;}
 if(root!=selfHealth183.root||!sf_hud_widget71(selfHealth183.bar)||!sf_hud_widget71(selfHealth183.crystal)){
  ULONGLONG now=GetTickCount64();
  if(root==selfHealth183.root&&now<selfHealth183.bindAt)return;
  memset(&selfHealth183,0,sizeof(selfHealth183));
  selfHealth183.root=root;selfHealth183.bindAt=now+1000;
  void *frame=sf_hud_find(hud,"HealthFrame"),*bar=sf_hud_find(hud,"Health"),*crystal=sf_hud_find(hud,"BTWPlayerFortify");
  if(!sf_hud_widget71(frame)||!sf_hud_under71(bar,frame)||!sf_hud_under71(crystal,frame))return;
  selfHealth183.frame=frame;selfHealth183.bar=bar;selfHealth183.crystal=crystal;
 }
 void *bar=selfHealth183.bar,*crystal=selfHealth183.crystal;
 if(!skills_logged183()){
  if(visible(crystal))widget_visible(crystal,0);
  selfHealth183.actor=0;selfHealth183.sampleAt=0;selfHealth183.active=0;return;
 }
 ULONGLONG now=GetTickCount64();
 if(now>=selfHealth183.sampleAt){
  selfHealth183.sampleAt=now+32;
  SfPtr actor={0};
  if(!sf_world_player_ptr(&actor))return;
  if(actor.mRef!=selfHealth183.actor){selfHealth183.pool=(EnemyPool181){0};selfHealth183.actor=actor.mRef;}
  if(!read_creature_health183(sf_n44_actor_stats(&actor),&selfHealth183.sample))return;
  enemy_reserve181(&selfHealth183.pool,selfHealth183.sample);
 }
 EnemyHealth181 health=selfHealth183.sample;
 float cap=enemy_capacity181(health);
 if(cap<=0.f){
  if(selfHealth183.active){
   progress_range(bar,(size_t)health.maximum);
   progress_pos(bar,health.current>0.f?(size_t)health.current:0);
  }
  selfHealth183.active=0;selfHealth183.crystalRect=(Rect){0};
  if(visible(crystal))widget_visible(crystal,0);
  return;
 }
 const Rect *r=get_coord((char*)bar+8);
 if(!r||r->w<5||r->h<5)return;
 BtwHealthBar183 fill=btw_health_bar183(health.current,health.maximum,selfHealth183.pool.reserve,cap,r->w-4);
 progress_range(bar,10000);progress_pos(bar,(size_t)fill.position);
 Rect crystalRect={r->x+2+fill.start,r->y+2,fill.width,r->h-4};
 if(fill.width>0&&!gui_cfg_equal170(selfHealth183.crystalRect,crystalRect))rect_set(crystal,crystalRect);
 selfHealth183.active=1;selfHealth183.crystalRect=crystalRect;
 if(visible(crystal)!=(fill.width>0))widget_visible(crystal,fill.width>0);
}

static void enemy_health_update181(void *hud){
 enemyHealthOriginal181(hud);
 if(!enabled||!uiThread||uiThread!=GetCurrentThreadId()||!readable(hud,0x308u)||
    *(void**)hud!=host+0x7a9190u)return;
 void *root=*(void**)((char*)hud+8),*bar=*(void**)((char*)hud+0x178);
 if(!sf_hud_widget71(root)||!sf_hud_widget71(bar)||!visible(bar))return;
 ULONGLONG now=GetTickCount64();
 if(!enemy_bind181(hud,root,bar,now))return;
 void *world=current_world();
 SfPtr player={0},actor={0};
 int id=*(int*)((char*)hud+0x300);
 if(enemyHud181.actorId==id&&enemyHud181.red>=0&&world==enemyHud181.world&&now<enemyHud181.sampleAt){
  enemy_apply181(hud,bar,enemyHud181.red);return;
 }
 enemyHud181.sampleAt=now+32;
 if(!world||id<0||!sf_world_player_ptr(&player)||!player.mCell){enemy_clear181();return;}
 if(world!=enemyHud181.world||player.mRef!=enemyHud181.player||player.mCell!=enemyHud181.playerCell){
  memset(enemyTargets181,0,sizeof(enemyTargets181));enemy_clear181();
  enemyHud181.world=world;enemyHud181.player=player.mRef;enemyHud181.playerCell=player.mCell;
 }
 BTW_N44_NATIVE(BtwN44FindActorFn,BTW_N44_FIND_ACTOR_RVA)(world,&actor,id);
 void *stats=sf_n44_actor_stats(&actor);
 EnemyHealth181 sample;
 if(!read_creature_health183(stats,&sample)){enemy_clear181();return;}
 float reserve=enemy_reserve181(enemy_pool181(&actor,id,now),sample);
 int vw=view_width(gui_instance());
 if(vw<120){enemy_clear181();return;}
 int width=mini(420,vw-24),inner=width-4,left=(vw-width)/2;
 if(vw!=enemyHud181.viewWidth){
  set_coord(bar,left,40,width,16);
  enemyHud181.viewWidth=vw;enemyHud181.red=enemyHud181.blue=-1;
 }
 float total=sample.maximum+enemy_capacity181(sample);
 float base=sample.current<1.f?0.f:enemy_clamp181(sample.current-reserve,sample.maximum);
 int red=(int)(10000.f*enemy_clamp181(base/total,1.f)+.5f);
 int from=(int)(inner*enemy_clamp181(base/total,1.f)+.5f);
 int end=(int)(inner*enemy_clamp181((base+reserve)/total,1.f)+.5f);
 int blue=sample.current<1.f?0:end-from;
 if(blue>0&&(red!=enemyHud181.red||blue!=enemyHud181.blue))
  set_coord(enemyHud181.crystal,left+2+from,42,blue,12);
 if(visible(enemyHud181.crystal)!=(blue>0))widget_visible(enemyHud181.crystal,blue>0);
 enemyHud181.red=red;enemyHud181.blue=blue;
 enemy_badges181(&actor,id,vw,now);
 /* The original method writes a base-only ratio on each update. */
 enemy_apply181(hud,bar,red);
 enemyHud181.actorId=id;
}
void BTWSkills_TargetHUDFrame181(void){
 if(!enabled||!uiThread||uiThread!=GetCurrentThreadId())return;
 self_health_tick183();
 if(!enemyHud181.row)return;
 if(!sf_hud_widget71(enemyHud181.root)||!sf_hud_widget71(enemyHud181.bar)||
    !sf_hud_widget71(enemyHud181.row)||!sf_hud_widget71(enemyHud181.crystal)||
    widget_parent(enemyHud181.row)!=enemyHud181.root||widget_parent(enemyHud181.crystal)!=enemyHud181.root){
  enemyHud181.row=enemyHud181.crystal=0;enemyHud181.hud=0;return;
 }
 if(enemyHud181.actorId>=0&&(!visible(enemyHud181.bar)||!readable(enemyHud181.hud,0x308u)||
    *(int*)((char*)enemyHud181.hud+0x300)<0))enemy_clear181();
}
static void enemy_hud_install181(void){
 static const unsigned char health[]={0x48,0x8d,0x41,0x64,0xc3};
 static const unsigned char effect[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18};
 static const unsigned char update[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x81,0xec,0x90,0,0,0};
 static const unsigned char fade[]={0xf3,0x0f,0x10,0x05,0x56,0x3d,0x84,0x00};
 if(!sig_at(0x367c40u,health,sizeof(health))||!sig_at(0x369f00u,effect,sizeof(effect))||
    !sig_at(0x144b10u,update,sizeof(update))||!sig_at(0x144c2eu,fade,sizeof(fade)))return;
 void *tr=sf_make_trampoline(host+0x144b10u,sizeof(update));
 if(!tr)return;
 enemyHealthOriginal181=tr;
 if(!sf_patch_jump(host+0x144b10u,sizeof(update),(void*)enemy_health_update181)){
  enemyHealthOriginal181=0;VirtualFree(tr,0,0x8000u);
 }
}
#endif
